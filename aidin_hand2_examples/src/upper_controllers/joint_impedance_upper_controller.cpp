// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <aidin_hand2/types/description.hpp>

#include "controller_interface/chainable_controller_interface.hpp"
#include "pluginlib/class_list_macros.hpp"
#include "rclcpp/qos.hpp"
#include "realtime_tools/realtime_buffer.hpp"
#include "sensor_msgs/msg/joint_state.hpp"

// Chain interface
//   claims and exports <side>_<active_joint>/position on the JointImpedanceController,
//   one per active joint of hand_model
// Command input
//   subscribes ~/cmd as sensor_msgs/JointState matched by name, the command controller contract
//   resolve_joint_state_command below is the same rule the command controllers apply
// State input
//   claims the hand's state interfaces and copies them into the members below every update
// Template behavior
//   scales the input by zero and forwards it, replace the WRITE block with the algorithm
namespace aidin_hand2_examples
{
namespace ah2 = aidin_hand2;

namespace
{

// The hardware's sensor name for a tactile area, such as palm_sensor
std::string tactile_sensor(ah2::TactileArea area)
{
  std::string name = ah2::to_string(area);
  std::transform(name.begin(), name.end(), name.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return name + "_sensor";
}

// A JointState resolved by name into the controller's own order, NaN for a name not sent
// sequence 0 is no message yet, with values empty
struct JointStateCommand
{
  std::uint64_t sequence{0};
  std::vector<double> values{};
};

enum class JointStateField { kPosition, kEffort };

// out sized to names, which it fills in the controller's own order
// An empty name takes out.size() values in that order
// Otherwise false when name differs in length from the field read or repeats a name
// A name the controller does not own is skipped
bool resolve_joint_state_command(
  const sensor_msgs::msg::JointState & msg, const std::vector<std::string> & names,
  JointStateField field, std::vector<double> & out)
{
  const auto & values = field == JointStateField::kPosition ? msg.position : msg.effort;
  if (msg.name.empty()) {
    if (values.size() != out.size()) {
      return false;
    }
    std::copy(values.begin(), values.end(), out.begin());
    return true;
  }
  if (msg.name.size() != values.size()) {
    return false;
  }
  std::fill(out.begin(), out.end(), std::numeric_limits<double>::quiet_NaN());
  std::vector<bool> seen(out.size(), false);
  for (std::size_t k = 0; k < msg.name.size(); ++k) {
    for (std::size_t i = 0; i < out.size() && i < names.size(); ++i) {
      if (msg.name[k] != names[i]) {
        continue;
      }
      if (seen[i]) {
        return false;
      }
      seen[i] = true;
      out[i] = values[k];
      break;
    }
  }
  return true;
}

// Lets one warning through at most once per period, per object
// RCLCPP_*_THROTTLE keeps its time per call site, which both hands in one process would share
// Not thread safe, each one belongs to the subscriber callback or to update
class WarnThrottle
{
public:
  explicit WarnThrottle(std::chrono::milliseconds period) : period_(period) {}

  // True when the period has passed since the last true, and on the first call
  bool allow()
  {
    const auto now = std::chrono::steady_clock::now();
    if (armed_ && now - last_ < period_) {
      return false;
    }
    armed_ = true;
    last_ = now;
    return true;
  }

private:
  std::chrono::steady_clock::duration period_;
  std::chrono::steady_clock::time_point last_{};
  bool armed_{false};
};

}  // namespace

class JointImpedanceUpperController : public controller_interface::ChainableControllerInterface
{
public:
  controller_interface::CallbackReturn on_init() override
  {
    auto_declare<std::string>("hand_side", "");
    auto_declare<std::string>("hand_model", "gen2");
    auto_declare<std::string>("target_controller", "");
    return controller_interface::CallbackReturn::SUCCESS;
  }

  controller_interface::CallbackReturn on_configure(
    const rclcpp_lifecycle::State &) override
  {
    const std::string side = get_node()->get_parameter("hand_side").as_string();
    target_controller_ = get_node()->get_parameter("target_controller").as_string();
    if ((side != "left" && side != "right") || target_controller_.empty()) {
      return controller_interface::CallbackReturn::ERROR;
    }
    const std::string hand_model = get_node()->get_parameter("hand_model").as_string();
    const std::optional<ah2::HandModel> model = ah2::parse_hand_model(hand_model);
    if (!model) {
      RCLCPP_ERROR(
        get_node()->get_logger(), "hand_model must be 'gen2' or 'gen2b', got '%s'",
        hand_model.c_str());
      return controller_interface::CallbackReturn::ERROR;
    }
    const ah2::HandDescription & description = ah2::get_description(*model);

    command_names_.clear();
    reference_suffixes_.clear();
    for (const std::size_t joint : description.active_joints) {
      const std::string & name = description.joint_names[joint];
      command_names_.push_back(side + "_" + name);
      reference_suffixes_.push_back(side + "_" + name + "/position");
    }
    lower_reference_names_.clear();
    for (const auto & suffix : reference_suffixes_) {
      lower_reference_names_.push_back(target_controller_ + "/" + suffix);
    }

    // The claim order is the order read_state() copies in
    state_interface_names_.clear();
    for (const std::string & joint : description.joint_names) {
      state_interface_names_.push_back(side + "_" + joint + "/position");
    }
    for (const char * interface : {"position_count", "velocity_rpm", "current_ma"}) {
      for (const std::string & actuator : description.actuator_names) {
        state_interface_names_.push_back(side + "_" + actuator + "/" + interface);
      }
    }
    for (std::size_t area = 0; area < description.tactile_areas.size(); ++area) {
      const std::string sensor = side + "_" + tactile_sensor(description.tactile_areas[area]);
      for (std::size_t k = 0; k < description.tactile_area_sizes[area]; ++k) {
        state_interface_names_.push_back(sensor + "/tactile_" + std::to_string(k));
      }
    }

    // Every member at the model's size here, so update only writes values
    target_.assign(command_names_.size(), 0.0);
    joint_position_rad_.assign(description.joint_count, 0.0);
    actuator_position_cnt_.assign(description.actuator_count, 0.0);
    actuator_velocity_rpm_.assign(description.actuator_count, 0.0);
    actuator_current_ma_.assign(description.actuator_count, 0.0);
    tactile_.clear();
    for (const std::size_t size : description.tactile_area_sizes) {
      tactile_.emplace_back(size, 0.0);
    }

    command_buffer_.writeFromNonRT(JointStateCommand{});
    command_subscriber_ = get_node()->create_subscription<sensor_msgs::msg::JointState>(
      "~/cmd", rclcpp::SystemDefaultsQoS(),
      [this](const std::shared_ptr<sensor_msgs::msg::JointState> message) {
        JointStateCommand command;
        command.values.resize(command_names_.size());
        if (!resolve_joint_state_command(
              *message, command_names_, JointStateField::kPosition, command.values)) {
          if (command_warning_.allow()) {
            RCLCPP_WARN(
              get_node()->get_logger(),
              "JointImpedance upper command dropped: name and position differ in length, or a name repeats");
          }
          return;
        }
        command.sequence = ++command_sequence_;
        command_buffer_.writeFromNonRT(command);
      });
    return controller_interface::CallbackReturn::SUCCESS;
  }

  controller_interface::CallbackReturn on_activate(
    const rclcpp_lifecycle::State &) override
  {
    if (state_interfaces_.size() != state_interface_names_.size()) {
      return controller_interface::CallbackReturn::ERROR;
    }
    command_buffer_.writeFromNonRT(JointStateCommand{});
    consumed_sequence_ = 0;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::fill(reference_interfaces_.begin(), reference_interfaces_.end(), nan);
    std::fill(joint_position_rad_.begin(), joint_position_rad_.end(), nan);
    std::fill(actuator_position_cnt_.begin(), actuator_position_cnt_.end(), nan);
    std::fill(actuator_velocity_rpm_.begin(), actuator_velocity_rpm_.end(), nan);
    std::fill(actuator_current_ma_.begin(), actuator_current_ma_.end(), nan);
    for (auto & area : tactile_) {
      std::fill(area.begin(), area.end(), nan);
    }
    return controller_interface::CallbackReturn::SUCCESS;
  }

  controller_interface::CallbackReturn on_deactivate(
    const rclcpp_lifecycle::State &) override
  {
    return controller_interface::CallbackReturn::SUCCESS;
  }

  controller_interface::InterfaceConfiguration command_interface_configuration() const override
  {
    return {
      controller_interface::interface_configuration_type::INDIVIDUAL,
      lower_reference_names_};
  }

  controller_interface::InterfaceConfiguration state_interface_configuration() const override
  {
    return {
      controller_interface::interface_configuration_type::INDIVIDUAL,
      state_interface_names_};
  }

protected:
  std::vector<hardware_interface::CommandInterface>
  on_export_reference_interfaces() override
  {
    reference_interfaces_.assign(
      reference_suffixes_.size(), std::numeric_limits<double>::quiet_NaN());
    std::vector<hardware_interface::CommandInterface> interfaces;
    interfaces.reserve(reference_suffixes_.size());
    for (std::size_t i = 0; i < reference_suffixes_.size(); ++i) {
      interfaces.emplace_back(
        get_node()->get_name(), reference_suffixes_[i], &reference_interfaces_[i]);
    }
    return interfaces;
  }

  bool on_set_chained_mode(bool) override {return true;}

  // Standalone only, a message not yet consumed moves to the references
  controller_interface::return_type update_reference_from_subscribers(
    const rclcpp::Time &, const rclcpp::Duration &) override
  {
    const auto & command = *command_buffer_.readFromRT();
    if (command.sequence == 0 || command.sequence == consumed_sequence_) {
      return controller_interface::return_type::OK;
    }
    consumed_sequence_ = command.sequence;
    const std::size_t count = std::min(reference_interfaces_.size(), command.values.size());
    for (std::size_t i = 0; i < count; ++i) {
      reference_interfaces_[i] = command.values[i];
    }
    return controller_interface::return_type::OK;
  }

  controller_interface::return_type update_and_write_commands(
    const rclcpp::Time &, const rclcpp::Duration &) override
  {
    // ------------------------------------ READ ------------------------------------
    // state interfaces -> the hand state members at the end of this file
    read_state();

    // ------------------------------------ WRITE -----------------------------------
    // Write the algorithm here, the input is in reference_interfaces_ (target_position_rad),
    // one per active joint
    // The template scales it by zero, so any command sends zero
    std::vector<double> & target = target_;
    for (std::size_t i = 0; i < target.size(); ++i) {
      target[i] = 0.0 * reference_interfaces_[i];
    }

    // ----------------------------------- FORWARD ----------------------------------
    // A complete finite target goes to the command controller below, else nothing this cycle
    const bool has_any_target = std::any_of(
      target.begin(), target.end(), [](double value) {return std::isfinite(value);});
    if (!has_any_target) {
      return controller_interface::return_type::OK;
    }
    const bool has_complete_target = std::all_of(
      target.begin(), target.end(), [](double value) {return std::isfinite(value);});
    if (!has_complete_target) {
      if (target_warning_.allow()) {
        RCLCPP_WARN(
          get_node()->get_logger(), "JointImpedance upper target dropped: not every value is finite");
      }
      std::fill(
        reference_interfaces_.begin(), reference_interfaces_.end(),
        std::numeric_limits<double>::quiet_NaN());
      return controller_interface::return_type::OK;
    }
    for (std::size_t i = 0; i < target.size(); ++i) {
      (void)command_interfaces_[i].set_value(target[i]);
    }
    std::fill(
      reference_interfaces_.begin(), reference_interfaces_.end(),
      std::numeric_limits<double>::quiet_NaN());
    return controller_interface::return_type::OK;
  }

private:
  // Copies in the claim order on_configure built
  void read_state()
  {
    std::size_t index = 0;
    // A value the handle could not lock reads NaN
    const auto copy = [this, &index](std::vector<double> & values) {
        for (double & value : values) {
          value = state_interfaces_[index++].get_optional().value_or(
            std::numeric_limits<double>::quiet_NaN());
        }
      };
    copy(joint_position_rad_);
    copy(actuator_position_cnt_);
    copy(actuator_velocity_rpm_);
    copy(actuator_current_ma_);
    for (auto & area : tactile_) {
      copy(area);
    }
  }

  std::string target_controller_;
  std::vector<std::string> command_names_;
  std::vector<std::string> reference_suffixes_;
  std::vector<std::string> lower_reference_names_;
  std::vector<std::string> state_interface_names_;

  std::uint64_t command_sequence_{0};
  std::uint64_t consumed_sequence_{0};
  realtime_tools::RealtimeBuffer<JointStateCommand> command_buffer_;
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr command_subscriber_;

  // A malformed command and an incomplete target, each warned at most once a second
  WarnThrottle command_warning_{std::chrono::seconds(1)};
  WarnThrottle target_warning_{std::chrono::seconds(1)};

  // The algorithm's output, one per active joint
  std::vector<double> target_;

  // ======================= Hand state, refreshed by read_state() every update =======================
  // Index order is the hand_model description's order
  std::vector<double> joint_position_rad_;      // rad, one per joint, coupled joints included
  std::vector<double> actuator_position_cnt_;   // encoder count
  std::vector<double> actuator_velocity_rpm_;   // rpm
  std::vector<double> actuator_current_ma_;     // mA
  // Tactile sensor counts, tactile_[area] in the description's tactile_areas order
  std::vector<std::vector<double>> tactile_;
  // =================================================================================================
};

}  // namespace aidin_hand2_examples

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_examples::JointImpedanceUpperController,
  controller_interface::ChainableControllerInterface)
