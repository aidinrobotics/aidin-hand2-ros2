// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_controllers/actuator_position_controller.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

#include <aidin_hand2/types/description.hpp>

#include "rclcpp/qos.hpp"

// ------------------------------ Interface name ------------------------------
//   side       ∈ {left, right}
//   finger     ∈ {thumb, index, middle, ring, baby}
//   n          : thumb = 0..3, otherwise 1..3
//
//   command interface  : {side}_hand_control/command_lock              (claim-only)
//                        {side}_actuator_position_command/
//                          target_position_cnt.{finger}_actuator{n}      (encoder count)
//   reference interface: {side}_actuator_position_controller/
//                          {side}_{finger}_actuator{n}/position_cnt      (encoder count)
//   command topic      : /{side}_actuator_position_controller/cmd
//                        (sensor_msgs/JointState, name matched, position read)
//
//   The input moves to the command interface unchanged, no target is generated and no state
//   is read
//   A cycle with no input writes NaN, and a consumed input is reset to NaN at once
//   A NaN target is an actuator no upper controller owns, and the hardware fills it
//   The claim is command_lock and one target_position_cnt per actuator of hand_model
//   command_lock is claim-only, taken for mode exclusion
//   This is a raw interface, the encoder count is commanded with no kinematics in the way

namespace aidin_hand2_controllers
{

constexpr char kCommandLockInterface[] = "command_lock";
constexpr char kTargetInterface[] = "target_position_cnt";
constexpr char kReferenceInterface[] = "position_cnt";

namespace
{
// Claimed command layout is the lock first, then the targets
// Exported reference layout is the targets alone
constexpr std::size_t kCommandLockCount = 1;

// actuators are the actuator names without the side prefix
std::vector<std::string> hardware_command_interfaces(
  const std::string & side, const std::vector<std::string> & actuators)
{
  std::vector<std::string> names{
    side + "_hand_control/" + kCommandLockInterface};
  const std::string component = side + "_actuator_position_command/";
  for (const std::string & actuator : actuators) {
    names.push_back(component + kTargetInterface + "." + actuator);
  }
  return names;
}
}  // namespace

// --------------------------------- Lifecycle --------------------------------

controller_interface::CallbackReturn ActuatorPositionController::on_init()
{
  auto_declare<std::string>("hand_side", "");
  auto_declare<std::string>("hand_model", "gen2");
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn ActuatorPositionController::on_configure(
  const rclcpp_lifecycle::State &)
{
  hand_side_ = get_node()->get_parameter("hand_side").as_string();
  if (hand_side_ != "left" && hand_side_ != "right") {
    RCLCPP_ERROR(
      get_node()->get_logger(), "hand_side must be 'left' or 'right', got '%s'",
      hand_side_.c_str());
    return controller_interface::CallbackReturn::ERROR;
  }

  const std::string hand_model = get_node()->get_parameter("hand_model").as_string();
  const std::optional<aidin_hand2::HandModel> model = aidin_hand2::parse_hand_model(hand_model);
  if (!model) {
    RCLCPP_ERROR(
      get_node()->get_logger(), "hand_model must be 'gen2' or 'gen2b', got '%s'",
      hand_model.c_str());
    return controller_interface::CallbackReturn::ERROR;
  }

  const aidin_hand2::HandDescription & description = aidin_hand2::get_description(*model);
  actuator_names_.clear();
  for (const std::string & actuator : description.actuator_names) {
    actuator_names_.push_back(hand_side_ + "_" + actuator);
  }
  command_interface_names_ = hardware_command_interfaces(hand_side_, description.actuator_names);

  drop_buffered_command();
  subscribe();
  return controller_interface::CallbackReturn::SUCCESS;
}

// No target at activation, the references are cleared and any earlier message dropped
controller_interface::CallbackReturn ActuatorPositionController::on_activate(
  const rclcpp_lifecycle::State &)
{
  drop_buffered_command();
  if (reference_interfaces_.size() != actuator_names_.size()) {
    return controller_interface::CallbackReturn::ERROR;
  }
  std::fill(
    reference_interfaces_.begin(), reference_interfaces_.end(),
    std::numeric_limits<double>::quiet_NaN());
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn ActuatorPositionController::on_deactivate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

void ActuatorPositionController::subscribe()
{
  if (command_subscriber_) {
    return;
  }
  command_subscriber_ = get_node()->create_subscription<sensor_msgs::msg::JointState>(
    "~/cmd", rclcpp::SystemDefaultsQoS(),
    [this](const std::shared_ptr<sensor_msgs::msg::JointState> message) {
      JointStateCommand command;
      command.values.resize(actuator_names_.size());
      if (!resolve_joint_state_command(
            *message, actuator_names_, JointStateField::kPosition, command.values)) {
        if (command_warning_.allow()) {
          RCLCPP_WARN(
            get_node()->get_logger(),
            "ActuatorPosition command dropped: name and position differ in length, or a name repeats");
        }
        return;
      }
      command.sequence = ++command_sequence_;
      command_buffer_.writeFromNonRT(command);
    });
}

void ActuatorPositionController::unsubscribe()
{
  command_subscriber_.reset();
}

void ActuatorPositionController::drop_buffered_command()
{
  command_buffer_.writeFromNonRT(JointStateCommand{});
  consumed_sequence_ = 0;
}

// -------------------------- Interface configuration -------------------------

controller_interface::InterfaceConfiguration
ActuatorPositionController::command_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::INDIVIDUAL,
          command_interface_names_};
}

controller_interface::InterfaceConfiguration
ActuatorPositionController::state_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::NONE, {}};
}

std::vector<hardware_interface::CommandInterface>
ActuatorPositionController::on_export_reference_interfaces()
{
  reference_interfaces_.assign(
    actuator_names_.size(), std::numeric_limits<double>::quiet_NaN());
  std::vector<hardware_interface::CommandInterface> references;
  references.reserve(actuator_names_.size());
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    references.emplace_back(
      get_node()->get_name(),
      actuator_names_[i] + "/" + kReferenceInterface,
      &reference_interfaces_[i]);
  }
  return references;
}

// Chained mode drops the topic input, the reference is the only path in
bool ActuatorPositionController::on_set_chained_mode(bool chained_mode)
{
  if (chained_mode) {
    unsubscribe();
  } else {
    subscribe();
  }
  drop_buffered_command();
  return true;
}

// ---------------------------------- Update ----------------------------------

// Only a message not yet consumed moves to the references
controller_interface::return_type
ActuatorPositionController::update_reference_from_subscribers(
  const rclcpp::Time &, const rclcpp::Duration &)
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

controller_interface::return_type ActuatorPositionController::update_and_write_commands(
  const rclcpp::Time &, const rclcpp::Duration &)
{
  const double nan = std::numeric_limits<double>::quiet_NaN();
  bool has_target = false;
  bool invalid = false;

  // NaN is an actuator not owned, which the hardware fills, and Inf is dropped
  for (const double value : reference_interfaces_) {
    if (std::isfinite(value)) {
      has_target = true;
    } else if (!std::isnan(value)) {
      invalid = true;
    }
  }

  if (invalid && reference_warning_.allow()) {
    RCLCPP_WARN(get_node()->get_logger(), "ActuatorPosition reference ignored: it has an Inf value");
  }

  for (std::size_t i = 0; i < reference_interfaces_.size(); ++i) {
    const double value = reference_interfaces_[i];
    (void)command_interfaces_[kCommandLockCount + i].set_value(
      has_target && std::isfinite(value) ? value : nan);
  }

  // Marks the input consumed
  std::fill(reference_interfaces_.begin(), reference_interfaces_.end(), nan);
  return controller_interface::return_type::OK;
}

}  // namespace aidin_hand2_controllers

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_controllers::ActuatorPositionController,
  controller_interface::ChainableControllerInterface)
