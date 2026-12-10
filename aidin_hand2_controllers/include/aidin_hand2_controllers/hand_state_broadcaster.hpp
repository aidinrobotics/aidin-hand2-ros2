// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#ifndef AIDIN_HAND2_CONTROLLERS__HAND_STATE_BROADCASTER_HPP_
#define AIDIN_HAND2_CONTROLLERS__HAND_STATE_BROADCASTER_HPP_

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <aidin_hand2/types/description.hpp>

#include "aidin_hand2_msgs/msg/hand_state.hpp"
#include "controller_interface/controller_interface.hpp"
#include "realtime_tools/realtime_publisher.hpp"

namespace aidin_hand2_controllers
{

// Broadcasts the observation snapshot on ~/hand_state (aidin_hand2_msgs/HandState)
//
// Joints, actuators, tactile by area, the command echo and the observation timestamp,
// each sized by hand_model
// Actuator health is not here, DiagnosticsBroadcaster carries it
class HandStateBroadcaster : public controller_interface::ControllerInterface
{
public:
  controller_interface::CallbackReturn on_init() override;
  controller_interface::CallbackReturn on_configure(const rclcpp_lifecycle::State &) override;
  controller_interface::CallbackReturn on_activate(const rclcpp_lifecycle::State &) override;
  controller_interface::CallbackReturn on_deactivate(const rclcpp_lifecycle::State &) override;
  controller_interface::InterfaceConfiguration command_interface_configuration() const override;
  controller_interface::InterfaceConfiguration state_interface_configuration() const override;
  controller_interface::return_type update(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  // Where each group starts in the claimed state interfaces
  struct Layout
  {
    std::size_t joint_position{};
    std::size_t joint_velocity{};
    std::size_t joint_effort{};
    std::size_t actuator_position{};
    std::size_t actuator_velocity{};
    std::size_t actuator_current{};
    std::size_t tactile{};
    std::size_t command_mode{};
    std::size_t setpoint_mode{};
    std::size_t source{};
    std::size_t target_rad{};
    std::size_t commanded_actuator{};
    std::size_t stamp_sec{};
    std::size_t stamp_nanosec{};
  };

  // Filled in on_configure and read only afterwards
  std::string hand_side_;
  const aidin_hand2::HandDescription * description_{nullptr};
  std::vector<std::string> state_interface_names_;
  Layout layout_;

  std::shared_ptr<realtime_tools::RealtimePublisher<aidin_hand2_msgs::msg::HandState>> publisher_;
};

}  // namespace aidin_hand2_controllers

#endif  // AIDIN_HAND2_CONTROLLERS__HAND_STATE_BROADCASTER_HPP_
