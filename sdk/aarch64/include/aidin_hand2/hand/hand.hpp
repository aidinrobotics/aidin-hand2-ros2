// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <memory>
#include <vector>

#include <aidin_hand2/export.hpp>
#include <aidin_hand2/types/command.hpp>
#include <aidin_hand2/types/config.hpp>
#include <aidin_hand2/types/diagnostics.hpp>
#include <aidin_hand2/types/description.hpp>
#include <aidin_hand2/types/state.hpp>

namespace aidin_hand2
{

class HandCore;

// Non-owning handle to one hand, HandManager owns the resources
class AIDIN_HAND2_EXPORT Hand {
 public:
  Hand(const Hand&) = delete;
  Hand& operator=(const Hand&) = delete;
  Hand(Hand&&) noexcept = default;
  Hand& operator=(Hand&&) noexcept = default;
  ~Hand() = default;

  // ------------------------------- Connection -------------------------------

  // Connect to the hand without enabling the actuators (blocking, 10 s timeout)
  void connect();

  // Stop the actuators if needed and disconnect (blocking, 1 s timeout)
  void disconnect();

  // Clear the fault and the actuator errors, back to Connected (blocking)
  void clear_fault();

  // -------------------------------- Operation -------------------------------

  // Enable the actuators and hold their position (blocking, 4 s timeout)
  void run();

  // Stop the actuators and return to Connected (blocking, 1 s timeout)
  void stop();

  // Hard stop homing (blocking)
  void home();

  // -------------------------------- Command ---------------------------------

  // The set_*() calls and reset_tactile_bias() never throw
  // They return false for a refused call, log why and keep what was set before

  // Latch a new target and switch to that controller
  bool set_command(const Idle& command) noexcept;
  bool set_command(const JointPositionCommand& command) noexcept;
  bool set_command(const JointImpedanceCommand& command) noexcept;
  bool set_command(const ActuatorPositionCommand& command) noexcept;
  bool set_command(const ActuatorEffortCommand& command) noexcept;

  // The mode of the command last latched, by set_command() or by the SDK
  [[nodiscard]] CommandMode get_command_mode() const;

  // --------------------------------- Config ---------------------------------

  // Cap the actuator current, 0.1% of rated, 0-2000
  bool set_max_effort(double limit) noexcept;
  bool set_max_effort(const std::vector<double>& limit) noexcept;

  // The max effort in effect from the next cycle on, after the clamp
  [[nodiscard]] std::vector<double> get_max_effort() const;

  // Set the joint position filter or the joint impedance gains
  bool set_controller_config(const JointPositionConfig& config) noexcept;
  bool set_controller_config(const JointImpedanceConfig& config) noexcept;

  // The config in effect from the next cycle on
  [[nodiscard]] JointPositionConfig get_joint_position_config() const;
  [[nodiscard]] JointImpedanceConfig get_joint_impedance_config() const;

  // How set_command() pulls a joint target into the workspace, Nearest by default
  // Applies from the next set_command(), a target already latched stays as it was
  bool set_workspace_clamp(WorkspaceClamp mode) noexcept;
  [[nodiscard]] WorkspaceClamp get_workspace_clamp() const;

  // -------------------------------- Tactile ---------------------------------

  // Make the current tactile values zero from the next cycle on (non-blocking)
  bool set_tactile_bias() noexcept;

  // Report the raw tactile values again from the next cycle on (non-blocking)
  bool reset_tactile_bias() noexcept;

  // The reading set_tactile_bias() took, all zero when none is set
  [[nodiscard]] TactileState get_tactile_bias() const;

  // ------------------------------ Observation -------------------------------

  // Observed lifecycle, the same as Diagnostics::lifecycle
  [[nodiscard]] HandLifecycle get_lifecycle() const;

  // Last observed actuator, joint, tactile and commanded state
  // Written into out, reusing its storage
  void get_state(HandState& out) const;

  // Alert, lifecycle, homing, and comms, loop and actuator health
  // Written into out, reusing its storage
  void get_diagnostics(Diagnostics& out) const;

  // What the hand reported about itself on connect()
  [[nodiscard]] HandInfo get_hand_info() const;

  // The layout of this hand's model, also after destroy()
  [[nodiscard]] const HandDescription& get_description() const;

 private:
  Hand(std::weak_ptr<HandCore> core, HandSide side, const HandDescription* description);

  std::weak_ptr<HandCore> core_;

  // For the "[left] " of a failure, which may come after the core is gone
  HandSide side_;

  // From get_description(HandModel), which lives as long as the program
  const HandDescription* description_;

  friend class HandManager;
};

}  // namespace aidin_hand2
