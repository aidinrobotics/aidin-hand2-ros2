// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#ifndef AIDIN_HAND2_CONTROLLERS__DIAGNOSTICS_BROADCASTER_HPP_
#define AIDIN_HAND2_CONTROLLERS__DIAGNOSTICS_BROADCASTER_HPP_

#include <memory>
#include <string>
#include <vector>

#include <aidin_hand2/types/description.hpp>

#include "aidin_hand2_msgs/msg/diagnostics.hpp"
#include "controller_interface/controller_interface.hpp"
#include "realtime_tools/realtime_publisher.hpp"

namespace aidin_hand2_controllers
{

// Broadcasts hand diagnostics on ~/hand_diagnostics (aidin_hand2_msgs/Diagnostics)
//
// Alert, lifecycle, homing, the loop counters, and actuator and comms health sized by hand_model
// The observation snapshot is not here, HandStateBroadcaster carries that
class DiagnosticsBroadcaster : public controller_interface::ControllerInterface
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
  // Filled in on_configure and read only afterwards
  std::string hand_side_;
  const aidin_hand2::HandDescription * description_{nullptr};
  std::vector<std::string> state_interface_names_;

  std::shared_ptr<realtime_tools::RealtimePublisher<aidin_hand2_msgs::msg::Diagnostics>>
    publisher_;
};

}  // namespace aidin_hand2_controllers

#endif  // AIDIN_HAND2_CONTROLLERS__DIAGNOSTICS_BROADCASTER_HPP_
