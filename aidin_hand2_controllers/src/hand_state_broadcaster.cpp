// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_controllers/hand_state_broadcaster.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

// --------------------------- State interface name ---------------------------
//   side       ∈ {left, right}
//   area       ∈ the hand model's tactile areas in lower case, such as thumb or palm
//
//   state interface : {side}_{joint}/position                          (rad)
//                     {side}_{joint}/velocity                          (rad/s)
//                     {side}_{active_joint}/effort                     (N·m)
//                     {side}_{actuator}/position_count                 (encoder count)
//                     {side}_{actuator}/velocity_rpm                   (rpm)
//                     {side}_{actuator}/current_ma                     (mA)
//                     {side}_{area}_sensor/tactile_0..
//                     {side}_commanded/...                             (command echo)
//                     {side}_timestamp/sec, nanosec                    (observation clock)
//   published topic : ~/hand_state
//                     (aidin_hand2_msgs/HandState)
//
//   Claim order, shared by state_interface_configuration and update
//     joint position, joint velocity           per joint
//     active joint effort                      per active joint
//     actuator position, velocity, current     per actuator
//     tactile                                  per taxel, in tactile area order
//     command_mode, setpoint_mode, source      3
//     command target in rad                    per active joint
//     command per actuator, 4 interleaved      per actuator x 4
//     timestamp sec, nanosec                   2
//
//   on_configure builds the names in that order and records where each group starts in layout_

namespace aidin_hand2_controllers
{

namespace ah2 = aidin_hand2;
using CommandedState = aidin_hand2_msgs::msg::CommandedState;

constexpr char kPositionInterface[] = "position";
constexpr char kVelocityInterface[] = "velocity";
constexpr char kEffortInterface[] = "effort";
constexpr char kPositionCountInterface[] = "position_count";
constexpr char kVelocityRpmInterface[] = "velocity_rpm";
constexpr char kCurrentMaInterface[] = "current_ma";

constexpr char kSensorSuffix[] = "_sensor";
constexpr char kTactilePrefix[] = "tactile_";

constexpr char kCommandedComponent[] = "commanded";
constexpr char kCommandModeInterface[] = "command_mode";
constexpr char kSetpointModeInterface[] = "setpoint_mode";
constexpr char kSourceInterface[] = "source";
constexpr char kTargetPositionRadInterface[] = "target_position_rad";
constexpr char kTargetPositionCountInterface[] = "target_position_cnt";
constexpr char kTargetEffortInterface[] = "target_effort_pct";
constexpr char kSetpointPositionCountInterface[] = "setpoint_position_cnt";
constexpr char kSetpointEffortInterface[] = "setpoint_effort_pct";

constexpr char kTimestampComponent[] = "timestamp";
constexpr char kStampSecInterface[] = "sec";
constexpr char kStampNanosecInterface[] = "nanosec";

namespace
{
// The per-actuator command echo, interleaved in this order
constexpr std::size_t kTargetPositionField = 0;
constexpr std::size_t kTargetEffortField = 1;
constexpr std::size_t kSetpointPositionField = 2;
constexpr std::size_t kSetpointEffortField = 3;
constexpr std::size_t kCommandedActuatorStride = 4;

// The message field of one tactile area
std::vector<std::int32_t> & tactile_field(
  aidin_hand2_msgs::msg::HandState & message, ah2::TactileArea area)
{
  switch (area) {
    case ah2::TactileArea::Thumb: return message.tactile_thumb;
    case ah2::TactileArea::Index: return message.tactile_index;
    case ah2::TactileArea::Middle: return message.tactile_middle;
    case ah2::TactileArea::Ring: return message.tactile_ring;
    case ah2::TactileArea::Baby: return message.tactile_baby;
    case ah2::TactileArea::Palm: return message.tactile_palm;
  }
  return message.tactile_palm;
}

// "Thumb" -> "thumb_sensor"
std::string tactile_sensor(ah2::TactileArea area)
{
  std::string name = ah2::to_string(area);
  std::transform(name.begin(), name.end(), name.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return name + kSensorSuffix;
}
}  // namespace

// --------------------------------- Lifecycle --------------------------------

controller_interface::CallbackReturn HandStateBroadcaster::on_init()
{
  auto_declare<std::string>("hand_side", "");
  auto_declare<std::string>("hand_model", "gen2");
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn HandStateBroadcaster::on_configure(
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
  description_ = &ah2::get_description(*model);
  const ah2::HandDescription & description = *description_;
  const std::string prefix = hand_side_ + "_";
  const std::vector<std::string> & actuators = description.actuator_names;
  std::vector<std::string> active_joints;
  for (const std::size_t joint : description.active_joints) {
    active_joints.push_back(description.joint_names[joint]);
  }

  // The claim order, each group's start recorded for update()
  std::vector<std::string> & names = state_interface_names_;
  names.clear();
  layout_.joint_position = names.size();
  for (const std::string & joint : description.joint_names) {
    names.push_back(prefix + joint + "/" + kPositionInterface);
  }
  layout_.joint_velocity = names.size();
  for (const std::string & joint : description.joint_names) {
    names.push_back(prefix + joint + "/" + kVelocityInterface);
  }
  layout_.joint_effort = names.size();
  for (const std::string & joint : active_joints) {
    names.push_back(prefix + joint + "/" + kEffortInterface);
  }
  layout_.actuator_position = names.size();
  for (const std::string & actuator : actuators) {
    names.push_back(prefix + actuator + "/" + kPositionCountInterface);
  }
  layout_.actuator_velocity = names.size();
  for (const std::string & actuator : actuators) {
    names.push_back(prefix + actuator + "/" + kVelocityRpmInterface);
  }
  layout_.actuator_current = names.size();
  for (const std::string & actuator : actuators) {
    names.push_back(prefix + actuator + "/" + kCurrentMaInterface);
  }
  layout_.tactile = names.size();
  for (std::size_t area = 0; area < description.tactile_areas.size(); ++area) {
    const std::string sensor = prefix + tactile_sensor(description.tactile_areas[area]);
    for (std::size_t i = 0; i < description.tactile_area_sizes[area]; ++i) {
      names.push_back(sensor + "/" + kTactilePrefix + std::to_string(i));
    }
  }
  const std::string commanded = prefix + kCommandedComponent + "/";
  layout_.command_mode = names.size();
  names.push_back(commanded + kCommandModeInterface);
  layout_.setpoint_mode = names.size();
  names.push_back(commanded + kSetpointModeInterface);
  layout_.source = names.size();
  names.push_back(commanded + kSourceInterface);
  layout_.target_rad = names.size();
  for (const std::string & joint : active_joints) {
    names.push_back(commanded + kTargetPositionRadInterface + "." + joint);
  }
  layout_.commanded_actuator = names.size();
  for (const std::string & actuator : actuators) {
    names.push_back(commanded + kTargetPositionCountInterface + "." + actuator);
    names.push_back(commanded + kTargetEffortInterface + "." + actuator);
    names.push_back(commanded + kSetpointPositionCountInterface + "." + actuator);
    names.push_back(commanded + kSetpointEffortInterface + "." + actuator);
  }
  const std::string timestamp = prefix + kTimestampComponent + "/";
  layout_.stamp_sec = names.size();
  names.push_back(timestamp + kStampSecInterface);
  layout_.stamp_nanosec = names.size();
  names.push_back(timestamp + kStampNanosecInterface);

  auto publisher = get_node()->create_publisher<aidin_hand2_msgs::msg::HandState>(
    "~/hand_state", rclcpp::SystemDefaultsQoS());
  publisher_ =
    std::make_shared<realtime_tools::RealtimePublisher<aidin_hand2_msgs::msg::HandState>>(
      publisher);

  // Every array at the model's size here, so update() only writes values
  // An area the model does not have stays empty
  const double nan = std::numeric_limits<double>::quiet_NaN();
  auto & message = publisher_->msg_;
  message.joints.position_rad.assign(description.joint_count, 0.0);
  message.joints.velocity_rad_s.assign(description.joint_count, 0.0);
  message.joints.effort_nm.assign(description.joint_count, nan);
  message.actuators.position_count.assign(description.actuator_count, 0);
  message.actuators.velocity_rpm.assign(description.actuator_count, 0);
  message.actuators.current_ma.assign(description.actuator_count, 0);
  for (std::size_t area = 0; area < description.tactile_areas.size(); ++area) {
    tactile_field(message, description.tactile_areas[area])
      .assign(description.tactile_area_sizes[area], 0);
  }
  message.commanded.target.reserve(
    std::max(description.active_joint_count, description.actuator_count));
  message.commanded.setpoint.assign(description.actuator_count, nan);
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn HandStateBroadcaster::on_activate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn HandStateBroadcaster::on_deactivate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

// -------------------------- Interface configuration -------------------------

controller_interface::InterfaceConfiguration
HandStateBroadcaster::command_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::NONE, {}};
}

controller_interface::InterfaceConfiguration
HandStateBroadcaster::state_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::INDIVIDUAL, state_interface_names_};
}

// ---------------------------------- Update ----------------------------------

// Publishes on every call, a cycle that cannot take the publisher lock is skipped
// The rate is the standard per-controller update_rate parameter
controller_interface::return_type HandStateBroadcaster::update(
  const rclcpp::Time & time, const rclcpp::Duration &)
{
  if (!publisher_ || !publisher_->trylock()) {
    return controller_interface::return_type::OK;
  }

  auto & message = publisher_->msg_;
  const ah2::HandDescription & description = *description_;
  // A value the handle could not lock reads NaN
  const auto value = [this](std::size_t index) {
    return state_interfaces_[index].get_optional().value_or(
      std::numeric_limits<double>::quiet_NaN());
  };

  // header.stamp is the wall-clock of the observation, not of this publish
  // sec = 0 is a stamp the hardware has not filled yet, and the publish time stands in
  const auto stamp_sec = static_cast<std::int32_t>(value(layout_.stamp_sec));
  const auto stamp_nanosec = static_cast<std::uint32_t>(value(layout_.stamp_nanosec));
  if (stamp_sec > 0) {
    message.header.stamp.sec = stamp_sec;
    message.header.stamp.nanosec = stamp_nanosec;
  } else {
    message.header.stamp = time;
  }

  auto & joints = message.joints;
  for (std::size_t i = 0; i < joints.position_rad.size(); ++i) {
    joints.position_rad[i] = value(layout_.joint_position + i);
    joints.velocity_rad_s[i] = value(layout_.joint_velocity + i);
  }

  // A passive joint has no effort interface and stays NaN
  std::fill(joints.effort_nm.begin(), joints.effort_nm.end(), std::numeric_limits<double>::quiet_NaN());
  for (std::size_t i = 0; i < description.active_joints.size(); ++i) {
    joints.effort_nm[description.active_joints[i]] = value(layout_.joint_effort + i);
  }

  // A state interface is always a double, so each reading returns to its wire width here
  auto & actuators = message.actuators;
  for (std::size_t i = 0; i < actuators.position_count.size(); ++i) {
    actuators.position_count[i] = static_cast<std::int32_t>(value(layout_.actuator_position + i));
    actuators.velocity_rpm[i] = static_cast<std::int32_t>(value(layout_.actuator_velocity + i));
    actuators.current_ma[i] = static_cast<std::int16_t>(value(layout_.actuator_current + i));
  }

  // Taxels follow each other in tactile area order
  std::size_t taxel = layout_.tactile;
  for (const ah2::TactileArea area : description.tactile_areas) {
    for (std::int32_t & reading : tactile_field(message, area)) {
      reading = static_cast<std::int32_t>(value(taxel++));
    }
  }

  auto & commanded = message.commanded;
  commanded.command_mode = static_cast<std::uint8_t>(value(layout_.command_mode));
  commanded.setpoint_mode = static_cast<std::uint8_t>(value(layout_.setpoint_mode));
  commanded.source = static_cast<std::uint8_t>(value(layout_.source));

  // The hardware exports one array per unit, and the message keeps the one the mode names
  const auto per_actuator = [&](std::size_t field, std::vector<double> & target) {
    for (std::size_t i = 0; i < target.size(); ++i) {
      target[i] = value(layout_.commanded_actuator + i * kCommandedActuatorStride + field);
    }
  };

  // target takes the size of the mode within the capacity reserved in on_configure
  switch (commanded.command_mode) {
    case CommandedState::COMMAND_MODE_JOINT_POSITION:
    case CommandedState::COMMAND_MODE_JOINT_IMPEDANCE:
      commanded.target.resize(description.active_joint_count);
      for (std::size_t i = 0; i < commanded.target.size(); ++i) {
        commanded.target[i] = value(layout_.target_rad + i);
      }
      break;
    case CommandedState::COMMAND_MODE_ACTUATOR_POSITION:
      commanded.target.resize(description.actuator_count);
      per_actuator(kTargetPositionField, commanded.target);
      break;
    case CommandedState::COMMAND_MODE_ACTUATOR_EFFORT:
      commanded.target.resize(description.actuator_count);
      per_actuator(kTargetEffortField, commanded.target);
      break;
    default:
      commanded.target.clear();
      break;
  }

  switch (commanded.setpoint_mode) {
    case CommandedState::SETPOINT_MODE_ACTUATOR_POSITION:
      per_actuator(kSetpointPositionField, commanded.setpoint);
      break;
    case CommandedState::SETPOINT_MODE_ACTUATOR_EFFORT:
      per_actuator(kSetpointEffortField, commanded.setpoint);
      break;
    default:
      std::fill(commanded.setpoint.begin(), commanded.setpoint.end(),
                std::numeric_limits<double>::quiet_NaN());
      break;
  }

  publisher_->unlockAndPublish();
  return controller_interface::return_type::OK;
}

}  // namespace aidin_hand2_controllers

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_controllers::HandStateBroadcaster, controller_interface::ControllerInterface)
