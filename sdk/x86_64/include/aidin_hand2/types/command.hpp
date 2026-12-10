// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <vector>

#include <aidin_hand2/export.hpp>
#include <aidin_hand2/types/config.hpp>
#include <aidin_hand2/types/description.hpp>

namespace aidin_hand2
{

// ------------------------------- Command mode -------------------------------

// Fixed values, a new mode takes the next number
enum class CommandMode {
  Idle             = 0,
  JointPosition    = 1,
  JointImpedance   = 2,
  ActuatorPosition = 3,
  ActuatorEffort   = 4,
};

// CommandMode name for logs
[[nodiscard]] constexpr const char* to_string(CommandMode mode) noexcept
{
  switch (mode) {
    case CommandMode::Idle: return "Idle";
    case CommandMode::JointPosition: return "JointPosition";
    case CommandMode::JointImpedance: return "JointImpedance";
    case CommandMode::ActuatorPosition: return "ActuatorPosition";
    case CommandMode::ActuatorEffort: return "ActuatorEffort";
  }
  return "Unknown";
}

// --------------------------------- Commands ---------------------------------

struct Idle {};

// Target in rad per active joint, clamp() pulls it into the workspace
struct JointPositionCommand {
  // Sized by the hand: JointPositionCommand command(hand.get_description())
  JointPositionCommand() = delete;

  // active_joint_count zeros
  explicit JointPositionCommand(const HandDescription& description) : target(description.active_joint_count) {}

  std::vector<double> target{};

  // The same result set_command() gives after set_workspace_clamp(mode)
  AIDIN_HAND2_EXPORT void clamp(const HandDescription& description,
                                WorkspaceClamp mode = WorkspaceClamp::Nearest);
};

// Target in rad per active joint, clamp() pulls it into the workspace
// Gains live in JointImpedanceConfig
struct JointImpedanceCommand {
  // Sized by the hand: JointImpedanceCommand command(hand.get_description())
  JointImpedanceCommand() = delete;

  // active_joint_count zeros
  explicit JointImpedanceCommand(const HandDescription& description) : target(description.active_joint_count) {}

  std::vector<double> target{};

  // The same result set_command() gives after set_workspace_clamp(mode)
  AIDIN_HAND2_EXPORT void clamp(const HandDescription& description,
                                WorkspaceClamp mode = WorkspaceClamp::Nearest);
};

// Target in encoder count per actuator
struct ActuatorPositionCommand {
  // Sized by the hand: ActuatorPositionCommand command(hand.get_description())
  ActuatorPositionCommand() = delete;

  // actuator_count zeros
  explicit ActuatorPositionCommand(const HandDescription& description) : target(description.actuator_count) {}

  std::vector<double> target{};
};

// Target in 0.1% of rated current per actuator, 2000 = 200%
struct ActuatorEffortCommand {
  // Sized by the hand: ActuatorEffortCommand command(hand.get_description())
  ActuatorEffortCommand() = delete;

  // actuator_count zeros
  explicit ActuatorEffortCommand(const HandDescription& description) : target(description.actuator_count) {}

  std::vector<double> target{};
};

}  // namespace aidin_hand2
