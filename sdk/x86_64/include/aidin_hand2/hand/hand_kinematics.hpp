// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <vector>

#include <aidin_hand2/export.hpp>
#include <aidin_hand2/types/description.hpp>

namespace aidin_hand2
{
// Angles in rad, actuators in encoder count
// Joint and actuator lengths follow get_description(hand_model), and out keeps its storage

// ---------------------------- Forward kinematics ----------------------------

// Actuator encoders to joint angles
AIDIN_HAND2_EXPORT void fk_actuator_to_joint(HandModel hand_model, const std::vector<int>& encoder,
                                             std::vector<double>& joint);

// Actuator encoders to fingertip positions (not using)
AIDIN_HAND2_EXPORT void fk_actuator_to_task(HandModel hand_model, const std::vector<int>& encoder,
                                            std::vector<double>& task);

// ---------------------------- Inverse kinematics ----------------------------

// Joint angles to actuator encoders
AIDIN_HAND2_EXPORT void ik_joint_to_actuator(HandModel hand_model, const std::vector<double>& active_joint,
                                             std::vector<int>& encoder);

// Fingertip positions to joint angles (not using)
AIDIN_HAND2_EXPORT void ik_task_to_joint(HandModel hand_model, const std::vector<double>& task,
                                         std::vector<double>& active_joint);

// Oriented task to joint angles (not using)
AIDIN_HAND2_EXPORT void ik_oriented_task_to_joint(HandModel hand_model, const std::vector<double>& oriented_task,
                                                  std::vector<double>& active_joint);

}  // namespace aidin_hand2
