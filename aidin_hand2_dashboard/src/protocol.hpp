// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <json/json.h>
#include <aidin_hand2/types/description.hpp>
#include <aidin_hand2_msgs/msg/diagnostics.hpp>
#include <aidin_hand2_msgs/msg/controller_config.hpp>
#include <controller_manager_msgs/msg/controller_state.hpp>
#include <rcl_interfaces/msg/log.hpp>
#include <sensor_msgs/msg/joint_state.hpp>
#include <string>

namespace dashboard {
using Json = Json::Value;
using Description = aidin_hand2::HandDescription;
inline const std::vector<std::string> controllers = {
  "joint_position_controller", "joint_impedance_controller",
  "actuator_position_controller", "actuator_effort_controller"};
std::string encode(const Json &value);
Json decode(const std::string &text);
Json diff(const Json &before, const Json &after);
Json diagnostics(const aidin_hand2_msgs::msg::Diagnostics &msg, const Description &description);
Json config(const aidin_hand2_msgs::msg::ControllerConfig &msg);
Json metadata(const Description &description);
Json controller_state(const std::vector<controller_manager_msgs::msg::ControllerState> &list,
                      const std::string &side);
Json launch_values(const std::string &xml, const std::string &side);
bool belongs_to(const rcl_interfaces::msg::Log &log, const std::string &side);
bool allowed(const Json &hand, const std::string &operation);
sensor_msgs::msg::JointState pose(const Description &description, const std::string &side,
                                const std::string &name);
}  // namespace dashboard
