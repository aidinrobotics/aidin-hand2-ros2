// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_hardware/aidin_hand2_mock_system_interface.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>
#include <optional>
#include <set>

#include <aidin_hand2/hand/hand_kinematics.hpp>
#include <aidin_hand2/types/command.hpp>

#include "rclcpp/rclcpp.hpp"

// Write path is target -> clamp -> IK -> encoder count -> FK -> joint position
// A mode is accepted only as its exact complete interface set plus the lock
namespace aidin_hand2_hardware
{
namespace
{
namespace ah2 = aidin_hand2;

constexpr char kPositionInterface[] = "position";
constexpr char kVelocityInterface[] = "velocity";
constexpr char kEffortInterface[] = "effort";
constexpr char kPositionCountInterface[] = "position_count";
constexpr char kVelocityRpmInterface[] = "velocity_rpm";
constexpr char kCurrentMaInterface[] = "current_ma";

std::string command_component(const std::string & side, ah2::CommandMode mode)
{
  switch (mode) {
    case ah2::CommandMode::JointPosition: return side + "_joint_position_command";
    case ah2::CommandMode::JointImpedance: return side + "_joint_impedance_command";
    case ah2::CommandMode::ActuatorPosition: return side + "_actuator_position_command";
    case ah2::CommandMode::ActuatorEffort: return side + "_actuator_effort_command";
    case ah2::CommandMode::Idle: return {};
  }
  return {};
}

// Every command interface one mode needs, the lock included unless include_lock is false
std::vector<std::string> mode_command_interfaces(
  const std::string & side, const std::vector<std::string> & active_joints,
  const std::vector<std::string> & actuators, ah2::CommandMode mode, bool include_lock = true)
{
  std::vector<std::string> names;
  if (mode == ah2::CommandMode::Idle) return names;
  if (include_lock) names.push_back(side + "_hand_control/command_lock");
  const std::string component = command_component(side, mode) + "/";
  if (mode == ah2::CommandMode::JointPosition ||
      mode == ah2::CommandMode::JointImpedance)
  {
    for (const std::string & joint : active_joints) {
      names.push_back(component + "target_position_rad." + joint);
    }
  }
  if (mode == ah2::CommandMode::ActuatorPosition) {
    for (const std::string & actuator : actuators) {
      names.push_back(component + "target_position_cnt." + actuator);
    }
  } else if (mode == ah2::CommandMode::ActuatorEffort) {
    for (const std::string & actuator : actuators) {
      names.push_back(component + "target_effort_pct." + actuator);
    }
  }
  return names;
}

constexpr std::array<ah2::CommandMode, 4> kCommandModes = {
  ah2::CommandMode::JointPosition, ah2::CommandMode::JointImpedance,
  ah2::CommandMode::ActuatorPosition, ah2::CommandMode::ActuatorEffort};

// All NaN means no command this cycle, partial NaN means unowned entries
bool all_nan(const std::vector<double> & values)
{
  for (const double value : values) {
    if (!std::isnan(value)) return false;
  }
  return true;
}

bool any_nan(const std::vector<double> & values)
{
  for (const double value : values) {
    if (std::isnan(value)) return true;
  }
  return false;
}

double fill_gap(double value, double previous)
{
  return std::isnan(value) ? previous : value;
}

}  // namespace

hardware_interface::CallbackReturn AidinHand2MockSystemInterface::on_init(
  const hardware_interface::HardwareComponentInterfaceParams & params)
{
  if (hardware_interface::SystemInterface::on_init(params) !=
      hardware_interface::CallbackReturn::SUCCESS)
  {
    return hardware_interface::CallbackReturn::ERROR;
  }

  const rclcpp::Logger logger = rclcpp::get_logger(info_.name);
  const auto side = info_.hardware_parameters.find("hand_side");
  hand_side_ = side == info_.hardware_parameters.end() ? "left" : side->second;
  if (hand_side_ != "left" && hand_side_ != "right") {
    RCLCPP_FATAL(logger, "hand_side must be 'left' or 'right', got '%s'", hand_side_.c_str());
    return hardware_interface::CallbackReturn::ERROR;
  }
  prefix_ = hand_side_ + "_";

  // Optional, gen2 when missing
  const auto model = info_.hardware_parameters.find("hand_model");
  if (model != info_.hardware_parameters.end() && !model->second.empty()) {
    const std::optional<ah2::HandModel> parsed = ah2::parse_hand_model(model->second);
    if (!parsed) {
      RCLCPP_FATAL(
        logger, "hand_model must be 'gen2' or 'gen2b', got '%s'", model->second.c_str());
      return hardware_interface::CallbackReturn::ERROR;
    }
    hand_model_ = *parsed;
  }

  description_ = &ah2::get_description(hand_model_);
  const ah2::HandDescription & description = *description_;
  active_joint_names_.clear();
  for (const std::size_t joint : description.active_joints) {
    active_joint_names_.push_back(description.joint_names[joint]);
  }

  // Sized once here, the exported interfaces point into these vectors
  const double unset = std::numeric_limits<double>::quiet_NaN();
  const std::size_t actuators = description.actuator_count;
  const std::size_t joints = description.joint_count;
  const std::size_t active_joints = description.active_joint_count;
  joint_position_target_rad_.assign(active_joints, unset);
  joint_impedance_target_rad_.assign(active_joints, unset);
  actuator_position_target_count_.assign(actuators, unset);
  actuator_effort_target_pct_.assign(actuators, unset);
  held_joint_target_rad_.assign(active_joints, unset);
  held_actuator_target_count_.assign(actuators, unset);
  actuator_position_count_.assign(actuators, 0.0);
  actuator_velocity_rpm_.assign(actuators, 0.0);
  actuator_current_ma_.assign(actuators, 0.0);
  joint_position_rad_.assign(joints, 0.0);
  joint_velocity_rad_s_.assign(joints, 0.0);
  joint_effort_nm_.assign(joints, 0.0);
  tactile_.assign(description.taxel_count, 0.0);
  joint_position_command_.emplace(description);
  encoder_.assign(actuators, 0);
  previous_joint_position_rad_.assign(joints, 0.0);

  ah2::fk_actuator_to_joint(hand_model_, encoder_, joint_position_rad_);
  return hardware_interface::CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::StateInterface>
AidinHand2MockSystemInterface::export_state_interfaces()
{
  std::vector<hardware_interface::StateInterface> interfaces;
  const ah2::HandDescription & description = *description_;
  for (std::size_t i = 0; i < description.actuator_names.size(); ++i) {
    const std::string actuator = prefix_ + description.actuator_names[i];
    interfaces.emplace_back(actuator, kPositionCountInterface, &actuator_position_count_[i]);
    interfaces.emplace_back(actuator, kVelocityRpmInterface, &actuator_velocity_rpm_[i]);
    interfaces.emplace_back(actuator, kCurrentMaInterface, &actuator_current_ma_[i]);
  }
  for (std::size_t i = 0; i < description.joint_names.size(); ++i) {
    const std::string joint = prefix_ + description.joint_names[i];
    interfaces.emplace_back(joint, kPositionInterface, &joint_position_rad_[i]);
    interfaces.emplace_back(joint, kVelocityInterface, &joint_velocity_rad_s_[i]);
  }
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(prefix_ + active_joint_names_[i], kEffortInterface,
                            &joint_effort_nm_[description.active_joints[i]]);
  }

  // One sensor per tactile area, named after the area in lower case, taxels from 0
  std::size_t taxel = 0;
  for (std::size_t area = 0; area < description.tactile_areas.size(); ++area) {
    std::string sensor = ah2::to_string(description.tactile_areas[area]);
    std::transform(sensor.begin(), sensor.end(), sensor.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    sensor = prefix_ + sensor + "_sensor";
    for (std::size_t i = 0; i < description.tactile_area_sizes[area]; ++i) {
      interfaces.emplace_back(sensor, "tactile_" + std::to_string(i), &tactile_[taxel++]);
    }
  }
  return interfaces;
}

std::vector<hardware_interface::CommandInterface>
AidinHand2MockSystemInterface::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> interfaces;
  interfaces.emplace_back(
    hand_side_ + "_hand_control", "command_lock", &command_lock_);

  const std::vector<std::string> & actuator_names = description_->actuator_names;
  const std::string joint_position_component =
    command_component(hand_side_, ah2::CommandMode::JointPosition);
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(
      joint_position_component, "target_position_rad." + active_joint_names_[i],
      &joint_position_target_rad_[i]);
  }

  const std::string joint_impedance_component =
    command_component(hand_side_, ah2::CommandMode::JointImpedance);
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(
      joint_impedance_component, "target_position_rad." + active_joint_names_[i],
      &joint_impedance_target_rad_[i]);
  }

  const std::string actuator_position_component =
    command_component(hand_side_, ah2::CommandMode::ActuatorPosition);
  for (std::size_t i = 0; i < actuator_names.size(); ++i) {
    interfaces.emplace_back(
      actuator_position_component, "target_position_cnt." + actuator_names[i],
      &actuator_position_target_count_[i]);
  }
  const std::string actuator_effort_component =
    command_component(hand_side_, ah2::CommandMode::ActuatorEffort);
  for (std::size_t i = 0; i < actuator_names.size(); ++i) {
    interfaces.emplace_back(
      actuator_effort_component, "target_effort_pct." + actuator_names[i],
      &actuator_effort_target_pct_[i]);
  }
  return interfaces;
}

hardware_interface::return_type AidinHand2MockSystemInterface::prepare_command_mode_switch(
  const std::vector<std::string> & start_interfaces,
  const std::vector<std::string> & stop_interfaces)
{
  const std::vector<std::string> & actuators = description_->actuator_names;
  std::set<std::string> owned{hand_side_ + "_hand_control/command_lock"};
  for (const ah2::CommandMode mode : kCommandModes) {
    const auto names = mode_command_interfaces(hand_side_, active_joint_names_, actuators, mode, false);
    owned.insert(names.begin(), names.end());
  }
  pending_command_interfaces_ = active_command_interfaces_;
  for (const std::string & name : stop_interfaces) {
    if (owned.count(name) != 0) pending_command_interfaces_.erase(name);
  }
  for (const std::string & name : start_interfaces) {
    if (owned.count(name) != 0) pending_command_interfaces_.insert(name);
  }

  // The mode whose complete set the claim matches, Idle when empty
  std::optional<ah2::CommandMode> decoded;
  if (pending_command_interfaces_.empty()) decoded = ah2::CommandMode::Idle;
  for (const ah2::CommandMode mode : kCommandModes) {
    const auto names = mode_command_interfaces(hand_side_, active_joint_names_, actuators, mode);
    if (pending_command_interfaces_ == std::set<std::string>(names.begin(), names.end())) {
      decoded = mode;
    }
  }
  if (!decoded) {
    pending_mode_switch_valid_ = false;
    RCLCPP_ERROR(
      rclcpp::get_logger(info_.name),
      "cannot switch mode: command interfaces must be one complete mode port plus command_lock");
    return hardware_interface::return_type::ERROR;
  }
  pending_mode_ = *decoded;
  pending_mode_switch_valid_ = true;
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type AidinHand2MockSystemInterface::perform_command_mode_switch(
  const std::vector<std::string> &, const std::vector<std::string> &)
{
  if (!pending_mode_switch_valid_) return hardware_interface::return_type::ERROR;
  active_command_interfaces_ = pending_command_interfaces_;
  command_mode_ = pending_mode_;
  pending_mode_switch_valid_ = false;

  // No command until a controller writes
  const double unset = std::numeric_limits<double>::quiet_NaN();
  const auto blank = [unset](std::vector<double> & storage) {
    std::fill(storage.begin(), storage.end(), unset);
  };
  blank(held_joint_target_rad_);
  blank(held_actuator_target_count_);
  switch (command_mode_) {
    case ah2::CommandMode::JointPosition:
      blank(joint_position_target_rad_);
      break;
    case ah2::CommandMode::JointImpedance:
      blank(joint_impedance_target_rad_);
      break;
    case ah2::CommandMode::ActuatorPosition:
      blank(actuator_position_target_count_);
      break;
    case ah2::CommandMode::ActuatorEffort:
      blank(actuator_effort_target_pct_);
      break;
    case ah2::CommandMode::Idle:
      break;
  }
  return hardware_interface::return_type::OK;
}

// Nothing to read, write() advances the state
hardware_interface::return_type AidinHand2MockSystemInterface::read(
  const rclcpp::Time &, const rclcpp::Duration &)
{
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type AidinHand2MockSystemInterface::write(
  const rclcpp::Time &, const rclcpp::Duration & period)
{
  // Every early return below holds the pose
  std::fill(joint_velocity_rad_s_.begin(), joint_velocity_rad_s_.end(), 0.0);

  if (command_mode_ == ah2::CommandMode::JointPosition ||
      command_mode_ == ah2::CommandMode::JointImpedance)
  {
    // Both modes clamp alike, and the mock moves straight to the target
    const std::vector<double> & storage = command_mode_ == ah2::CommandMode::JointPosition ?
      joint_position_target_rad_ : joint_impedance_target_rad_;
    if (!all_nan(storage)) {
      for (std::size_t i = 0; i < held_joint_target_rad_.size(); ++i) {
        held_joint_target_rad_[i] = fill_gap(storage[i], held_joint_target_rad_[i]);
      }
    }
    if (any_nan(held_joint_target_rad_)) {
      return hardware_interface::return_type::OK;  // Target incomplete, hold the pose
    }
    ah2::JointPositionCommand & command = *joint_position_command_;
    std::copy(held_joint_target_rad_.begin(), held_joint_target_rad_.end(), command.target.begin());
    command.clamp(*description_);
    ah2::ik_joint_to_actuator(hand_model_, command.target, encoder_);
  } else if (command_mode_ == ah2::CommandMode::ActuatorPosition) {
    if (!all_nan(actuator_position_target_count_)) {
      for (std::size_t i = 0; i < held_actuator_target_count_.size(); ++i) {
        held_actuator_target_count_[i] = fill_gap(
          actuator_position_target_count_[i], held_actuator_target_count_[i]);
      }
    }
    if (any_nan(held_actuator_target_count_)) {
      return hardware_interface::return_type::OK;
    }
    for (std::size_t i = 0; i < encoder_.size(); ++i) {
      encoder_[i] = static_cast<int>(std::lround(held_actuator_target_count_[i]));
    }
  } else {
    // Idle and ActuatorEffort hold the pose, the mock has no torque model
    if (command_mode_ == ah2::CommandMode::ActuatorEffort) {
      for (double & effort : actuator_effort_target_pct_) {
        if (std::isnan(effort)) continue;  // Unowned or no command
        effort = std::clamp(effort, -max_effort_pct_, max_effort_pct_);
      }
    }
    return hardware_interface::return_type::OK;
  }

  for (std::size_t i = 0; i < encoder_.size(); ++i) {
    actuator_position_count_[i] = static_cast<double>(encoder_[i]);
  }
  std::copy(joint_position_rad_.begin(), joint_position_rad_.end(),
            previous_joint_position_rad_.begin());
  ah2::fk_actuator_to_joint(hand_model_, encoder_, joint_position_rad_);
  const double seconds = period.seconds();
  if (seconds > 0.0) {
    for (std::size_t i = 0; i < joint_position_rad_.size(); ++i) {
      joint_velocity_rad_s_[i] = (joint_position_rad_[i] - previous_joint_position_rad_[i]) / seconds;
    }
  }
  return hardware_interface::return_type::OK;
}

}  // namespace aidin_hand2_hardware

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_hardware::AidinHand2MockSystemInterface,
  hardware_interface::SystemInterface)
