// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_controllers/controller_config_broadcaster.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include <aidin_hand2/types/description.hpp>

// --------------------------- State interface name ---------------------------
//   side       ∈ {left, right}
//   actuator   ∈ the hand model's actuator names
//   joint      ∈ the hand model's active joint names
//
//   state interface : {side}_controller_config/max_effort.{actuator}
//                     {side}_controller_config/joint_position.{field}
//                     {side}_controller_config/joint_impedance.stiffness.{joint}
//                     {side}_controller_config/joint_impedance.{field}
//                     {side}_controller_config/workspace_clamp
//   published topic : ~/controller_config
//                     (aidin_hand2_msgs/ControllerConfig)
//
//   The claim is max_effort per actuator, 3 joint position fields, stiffness per active joint,
//   2 joint impedance fields and workspace_clamp, in the interface order the hardware exports
//   filter_enabled arrives as 0 or 1, workspace_clamp as the WorkspaceClamp ordinal

namespace aidin_hand2_controllers
{

namespace ah2 = aidin_hand2;

// Fields in the interface order the hardware exports
constexpr std::array<const char *, 3> kJointPositionFields = {
  "joint_position.filter_enabled",
  "joint_position.cutoff_freq",
  "joint_position.deadband",
};
constexpr std::array<const char *, 2> kJointImpedanceFields = {
  "joint_impedance.filter_enabled",
  "joint_impedance.cutoff_freq",
};
constexpr char kWorkspaceClampField[] = "workspace_clamp";

constexpr char kControllerConfigComponent[] = "controller_config";

namespace
{
// Unchanged settings are published again after this long
constexpr std::chrono::seconds kRepublishPeriod{1};
}  // namespace

// --------------------------------- Lifecycle --------------------------------

controller_interface::CallbackReturn ControllerConfigBroadcaster::on_init()
{
  auto_declare<std::string>("hand_side", "");
  auto_declare<std::string>("hand_model", "gen2");
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn ControllerConfigBroadcaster::on_configure(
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
  const std::optional<ah2::HandModel> model = ah2::parse_hand_model(hand_model);
  if (!model) {
    RCLCPP_ERROR(
      get_node()->get_logger(), "hand_model must be 'gen2' or 'gen2b', got '%s'",
      hand_model.c_str());
    return controller_interface::CallbackReturn::ERROR;
  }
  const ah2::HandDescription & description = ah2::get_description(*model);

  // The claim order, each group's start recorded for update()
  const std::string config = hand_side_ + "_" + kControllerConfigComponent + "/";
  std::vector<std::string> & names = state_interface_names_;
  names.clear();
  for (const std::string & actuator : description.actuator_names) {
    names.push_back(config + "max_effort." + actuator);
  }
  joint_position_offset_ = names.size();
  for (const char * field : kJointPositionFields) {
    names.push_back(config + field);
  }
  stiffness_offset_ = names.size();
  for (const std::size_t joint : description.active_joints) {
    names.push_back(config + "joint_impedance.stiffness." + description.joint_names[joint]);
  }
  joint_impedance_offset_ = names.size();
  for (const char * field : kJointImpedanceFields) {
    names.push_back(config + field);
  }
  names.push_back(config + kWorkspaceClampField);

  // transient_local hands the last settings to a subscriber that joins later, such as rosbag
  auto publisher = get_node()->create_publisher<aidin_hand2_msgs::msg::ControllerConfig>(
    "~/controller_config", rclcpp::QoS(1).reliable().transient_local());
  publisher_ =
    std::make_shared<realtime_tools::RealtimePublisher<aidin_hand2_msgs::msg::ControllerConfig>>(
      publisher);

  // Every array at the model's size here, so update() only writes values
  publisher_->msg_.max_effort.assign(description.actuator_count, 0.0);
  publisher_->msg_.joint_impedance.stiffness.assign(description.active_joint_count, 0.0);
  published_values_.assign(names.size(), std::numeric_limits<double>::quiet_NaN());
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn ControllerConfigBroadcaster::on_activate(
  const rclcpp_lifecycle::State &)
{
  std::fill(
    published_values_.begin(), published_values_.end(), std::numeric_limits<double>::quiet_NaN());
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn ControllerConfigBroadcaster::on_deactivate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

// -------------------------- Interface configuration -------------------------

controller_interface::InterfaceConfiguration
ControllerConfigBroadcaster::command_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::NONE, {}};
}

controller_interface::InterfaceConfiguration
ControllerConfigBroadcaster::state_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::INDIVIDUAL, state_interface_names_};
}

// ---------------------------------- Update ----------------------------------

// Publishes when a claimed value differs from the last published one, and once a second otherwise
// Values match only after a publish, so last_publish_time_ is read only once it is set
// A cycle that cannot take the publisher lock leaves the publish for the next cycle
controller_interface::return_type ControllerConfigBroadcaster::update(
  const rclcpp::Time & time, const rclcpp::Duration &)
{
  // A value the handle could not lock reads NaN
  const auto value = [this](std::size_t index) {
    return state_interfaces_[index].get_optional().value_or(
      std::numeric_limits<double>::quiet_NaN());
  };

  bool changed = false;
  for (std::size_t i = 0; i < published_values_.size(); ++i) {
    if (value(i) != published_values_[i]) {
      changed = true;
      break;
    }
  }
  const bool due = changed || time - last_publish_time_ >= rclcpp::Duration(kRepublishPeriod);
  if (!due || !publisher_ || !publisher_->trylock()) {
    return controller_interface::return_type::OK;
  }

  auto & message = publisher_->msg_;
  message.header.stamp = time;
  for (std::size_t i = 0; i < message.max_effort.size(); ++i) {
    message.max_effort[i] = value(i);
  }
  auto & position = message.joint_position;
  position.filter_enabled = value(joint_position_offset_) != 0.0;
  position.cutoff_freq = value(joint_position_offset_ + 1);
  position.deadband = value(joint_position_offset_ + 2);
  auto & impedance = message.joint_impedance;
  for (std::size_t i = 0; i < impedance.stiffness.size(); ++i) {
    impedance.stiffness[i] = value(stiffness_offset_ + i);
  }
  impedance.filter_enabled = value(joint_impedance_offset_) != 0.0;
  impedance.cutoff_freq = value(joint_impedance_offset_ + 1);
  message.workspace_clamp = static_cast<uint8_t>(value(published_values_.size() - 1));
  publisher_->unlockAndPublish();

  for (std::size_t i = 0; i < published_values_.size(); ++i) {
    published_values_[i] = value(i);
  }
  last_publish_time_ = time;
  return controller_interface::return_type::OK;
}

}  // namespace aidin_hand2_controllers

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_controllers::ControllerConfigBroadcaster, controller_interface::ControllerInterface)
