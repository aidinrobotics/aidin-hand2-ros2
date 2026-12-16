// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#ifndef AIDIN_HAND2_HARDWARE__AIDIN_HAND2_MOCK_SYSTEM_INTERFACE_HPP_
#define AIDIN_HAND2_HARDWARE__AIDIN_HAND2_MOCK_SYSTEM_INTERFACE_HPP_

#include <optional>
#include <set>
#include <string>
#include <vector>

#include <aidin_hand2/types/description.hpp>
#include <aidin_hand2/types/command.hpp>

#include "hardware_interface/system_interface.hpp"

namespace aidin_hand2_hardware
{

// Kinematic mock, same command interface contract as the real hardware
class AidinHand2MockSystemInterface : public hardware_interface::SystemInterface
{
public:
  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareComponentInterfaceParams & params) override;

  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

  hardware_interface::return_type prepare_command_mode_switch(
    const std::vector<std::string> & start_interfaces,
    const std::vector<std::string> & stop_interfaces) override;
  hardware_interface::return_type perform_command_mode_switch(
    const std::vector<std::string> & start_interfaces,
    const std::vector<std::string> & stop_interfaces) override;

  hardware_interface::return_type read(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;
  hardware_interface::return_type write(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  std::string hand_side_;
  std::string prefix_;
  aidin_hand2::HandModel hand_model_{aidin_hand2::HandModel::Gen2};

  // The model's names and sizes, which size every vector below in on_init
  const aidin_hand2::HandDescription * description_{nullptr};
  std::vector<std::string> active_joint_names_;

  double command_lock_{};
  std::vector<double> joint_position_target_rad_;
  std::vector<double> joint_impedance_target_rad_;
  std::vector<double> actuator_position_target_count_;
  std::vector<double> actuator_effort_target_pct_;

  // Previous target, filling NaN command entries
  std::vector<double> held_joint_target_rad_;
  std::vector<double> held_actuator_target_count_;

  std::vector<double> actuator_position_count_;
  std::vector<double> actuator_velocity_rpm_;
  std::vector<double> actuator_current_ma_;
  std::vector<double> joint_position_rad_;

  // The position change over the last write(), 0 while the pose holds
  std::vector<double> joint_velocity_rad_s_;

  // Always 0, the mock has no load, and exported for the active joints only
  std::vector<double> joint_effort_nm_;

  // Always 0, the mock has no contact, every taxel in tactile_areas order
  std::vector<double> tactile_;

  // write()'s working storage, made in on_init so write() does not allocate
  std::optional<aidin_hand2::JointPositionCommand> joint_position_command_;
  std::vector<int> encoder_;
  std::vector<double> previous_joint_position_rad_;

  // Rated current %, the SDK default
  double max_effort_pct_{1000.0};

  aidin_hand2::CommandMode command_mode_{aidin_hand2::CommandMode::Idle};
  aidin_hand2::CommandMode pending_mode_{aidin_hand2::CommandMode::Idle};
  std::set<std::string> active_command_interfaces_;
  std::set<std::string> pending_command_interfaces_;
  bool pending_mode_switch_valid_{false};
};

}  // namespace aidin_hand2_hardware

#endif  // AIDIN_HAND2_HARDWARE__AIDIN_HAND2_MOCK_SYSTEM_INTERFACE_HPP_
