// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_controllers/joint_impedance_controller.hpp"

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
//                        {side}_joint_impedance_command/
//                          target_position_rad.{finger}_joint{n}         (rad)
//   reference interface: {side}_joint_impedance_controller/
//                          {side}_{finger}_joint{n}/position             (rad)
//   command topic      : /{side}_joint_impedance_controller/cmd
//                        (sensor_msgs/JointState, name matched, position read)
//
//   The input moves to the command interface unchanged, no target is generated and no state
//   is read
//   A cycle with no input writes NaN, and a consumed input is reset to NaN at once
//   A NaN target is a joint no upper controller owns, and the hardware fills it
//   The claim is command_lock and one target_position_rad per active joint of hand_model
//   command_lock is claim-only, taken for mode exclusion
//   The equilibrium target carries the same position name as JointPositionController
//   The impedance gains are tuned on the hardware node, not in this controller

namespace aidin_hand2_controllers
{

constexpr char kCommandLockInterface[] = "command_lock";
constexpr char kTargetInterface[] = "target_position_rad";
constexpr char kReferenceInterface[] = "position";

namespace
{
// Claimed command layout is the lock first, then the targets
// Exported reference layout is the targets alone
constexpr std::size_t kCommandLockCount = 1;

// joints are the active joint names without the side prefix
std::vector<std::string> hardware_command_interfaces(
  const std::string & side, const std::vector<std::string> & joints)
{
  std::vector<std::string> names{
    side + "_hand_control/" + kCommandLockInterface};
  const std::string component = side + "_joint_impedance_command/";
  for (const std::string & joint : joints) {
    names.push_back(component + kTargetInterface + "." + joint);
  }
  return names;
}
}  // namespace

// --------------------------------- Lifecycle --------------------------------

controller_interface::CallbackReturn JointImpedanceController::on_init()
{
  auto_declare<std::string>("hand_side", "");
  auto_declare<std::string>("hand_model", "gen2");
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn JointImpedanceController::on_configure(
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

  // The model's active joints, in the order of joint commands
  const aidin_hand2::HandDescription & description = aidin_hand2::get_description(*model);
  std::vector<std::string> joints;
  for (const std::size_t joint : description.active_joints) {
    joints.push_back(description.joint_names[joint]);
  }
  active_joint_names_.clear();
  for (const std::string & joint : joints) {
    active_joint_names_.push_back(hand_side_ + "_" + joint);
  }
  command_interface_names_ = hardware_command_interfaces(hand_side_, joints);

  drop_buffered_command();
  subscribe();
  return controller_interface::CallbackReturn::SUCCESS;
}

// No target at activation, the references are cleared and any earlier message dropped
controller_interface::CallbackReturn JointImpedanceController::on_activate(
  const rclcpp_lifecycle::State &)
{
  drop_buffered_command();
  if (reference_interfaces_.size() != active_joint_names_.size()) {
    return controller_interface::CallbackReturn::ERROR;
  }
  std::fill(
    reference_interfaces_.begin(), reference_interfaces_.end(),
    std::numeric_limits<double>::quiet_NaN());
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn JointImpedanceController::on_deactivate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

void JointImpedanceController::subscribe()
{
  if (command_subscriber_) {
    return;
  }
  command_subscriber_ = get_node()->create_subscription<sensor_msgs::msg::JointState>(
    "~/cmd", rclcpp::SystemDefaultsQoS(),
    [this](const std::shared_ptr<sensor_msgs::msg::JointState> message) {
      JointStateCommand command;
      command.values.resize(active_joint_names_.size());
      if (!resolve_joint_state_command(
            *message, active_joint_names_, JointStateField::kPosition, command.values)) {
        if (command_warning_.allow()) {
          RCLCPP_WARN(
            get_node()->get_logger(),
            "JointImpedance command dropped: name and position differ in length, or a name repeats");
        }
        return;
      }
      command.sequence = ++command_sequence_;
      command_buffer_.writeFromNonRT(command);
    });
}

void JointImpedanceController::unsubscribe()
{
  command_subscriber_.reset();
}

void JointImpedanceController::drop_buffered_command()
{
  command_buffer_.writeFromNonRT(JointStateCommand{});
  consumed_sequence_ = 0;
}

// -------------------------- Interface configuration -------------------------

controller_interface::InterfaceConfiguration
JointImpedanceController::command_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::INDIVIDUAL,
          command_interface_names_};
}

controller_interface::InterfaceConfiguration
JointImpedanceController::state_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::NONE, {}};
}

std::vector<hardware_interface::CommandInterface>
JointImpedanceController::on_export_reference_interfaces()
{
  reference_interfaces_.assign(
    active_joint_names_.size(), std::numeric_limits<double>::quiet_NaN());
  std::vector<hardware_interface::CommandInterface> references;
  references.reserve(active_joint_names_.size());
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    references.emplace_back(
      get_node()->get_name(),
      active_joint_names_[i] + "/" + kReferenceInterface,
      &reference_interfaces_[i]);
  }
  return references;
}

// Chained mode drops the topic input, the reference is the only path in
bool JointImpedanceController::on_set_chained_mode(bool chained_mode)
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
JointImpedanceController::update_reference_from_subscribers(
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

controller_interface::return_type JointImpedanceController::update_and_write_commands(
  const rclcpp::Time &, const rclcpp::Duration &)
{
  const double nan = std::numeric_limits<double>::quiet_NaN();
  bool has_target = false;
  bool invalid = false;

  // NaN is a joint not owned, which the hardware fills, and Inf is dropped
  for (const double value : reference_interfaces_) {
    if (std::isfinite(value)) {
      has_target = true;
    } else if (!std::isnan(value)) {
      invalid = true;
    }
  }

  if (invalid && reference_warning_.allow()) {
    RCLCPP_WARN(get_node()->get_logger(), "JointImpedance reference ignored: it has an Inf value");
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
  aidin_hand2_controllers::JointImpedanceController,
  controller_interface::ChainableControllerInterface)
