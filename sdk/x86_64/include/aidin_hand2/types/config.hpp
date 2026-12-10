// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <string>
#include <utility>
#include <vector>

#include <aidin_hand2/types/description.hpp>
#include <aidin_hand2/types/error.hpp>
#include <aidin_hand2/types/error_codes.hpp>

namespace aidin_hand2
{

// ------------------------------ Connection mode -----------------------------

// The frames the SDK uses
enum class ConnectionMode {
  TactileIncluded = 0,

  // Tactile frames are ignored, for a hand without tactile sensors
  TactileExcluded = 1,

  // Tactile frames only, run() and home() refused (E104)
  TactileOnly = 2,
};

// ConnectionMode name for launch arguments and settings
[[nodiscard]] constexpr const char* to_string(ConnectionMode mode) noexcept
{
  switch (mode) {
    case ConnectionMode::TactileIncluded: return "tactile_included";
    case ConnectionMode::TactileExcluded: return "tactile_excluded";
    case ConnectionMode::TactileOnly: return "tactile_only";
  }
  return "unknown";
}

// ------------------------------- Safety policy ------------------------------

// How strictly the SDK treats actuator errors and lost tactile frames
enum class SafetyPolicy {
  // Never stops on either, for development and hardware checks
  LooseSafe = 0,

  // Stops at the 3rd actuator error of a run, UnderVoltage not counted
  Safe = 1,

  // As Safe with UnderVoltage counted, and a tactile frame lost in Running stops
  StrictSafe = 2,
};

// SafetyPolicy name for launch arguments and settings
[[nodiscard]] constexpr const char* to_string(SafetyPolicy policy) noexcept
{
  switch (policy) {
    case SafetyPolicy::LooseSafe: return "loose_safe";
    case SafetyPolicy::Safe: return "safe";
    case SafetyPolicy::StrictSafe: return "strict_safe";
  }
  return "unknown";
}

// ------------------------------ Workspace clamp -----------------------------

// How a joint target outside a finger's workspace is pulled in
enum class WorkspaceClamp {
  // Keeps the commanded flexion and lowers the abduction to the boundary
  PreserveFlexion = 0,

  // Moves the pair to the nearest boundary point
  Nearest = 1,
};

// WorkspaceClamp name for launch arguments and settings
[[nodiscard]] constexpr const char* to_string(WorkspaceClamp mode) noexcept
{
  switch (mode) {
    case WorkspaceClamp::PreserveFlexion: return "preserve_flexion";
    case WorkspaceClamp::Nearest: return "nearest";
  }
  return "unknown";
}

// ------------------------------- Hand config --------------------------------

struct HandConfig {
  // Throws E101, E102 or E103
  HandConfig(std::string interface_name, HandSide hand_side, HandModel hand_model)
  : interface_name(std::move(interface_name)), hand_side(hand_side), hand_model(hand_model)
  {
    if (this->interface_name.empty()) {
      throw Exception(error_code::kInterfaceNameEmpty,
                      "cannot create HandConfig: interface_name must not be empty");
    }
    if (hand_side != HandSide::Left && hand_side != HandSide::Right) {
      throw Exception(error_code::kHandSideInvalid,
                      "cannot create HandConfig: hand_side must be HandSide::Left or HandSide::Right");
    }
    if (hand_model != HandModel::Gen2 && hand_model != HandModel::Gen2B) {
      throw Exception(error_code::kHandModelInvalid,
                      "cannot create HandConfig: hand_model must be HandModel::Gen2 or HandModel::Gen2B");
    }
  }

  // "can0", or "auto" to scan for this hand's channel
  std::string interface_name;
  HandSide    hand_side;
  HandModel   hand_model;

  bool auto_home{true};

  // -1 = unset
  int rt_cpu_affinity{-1};

  std::vector<int> disabled_actuators{};

  ConnectionMode connection_mode{ConnectionMode::TactileIncluded};
  SafetyPolicy   actuator_safety_policy{SafetyPolicy::Safe};

  // LooseSafe by default, so connect() and run() do not wait for tactile frames
  SafetyPolicy   tactile_safety_policy{SafetyPolicy::LooseSafe};
};

// ---------------------------- Controller config -----------------------------

// Set with set_controller_config(), in effect from the next cycle on

struct JointPositionConfig {
  bool filter_enabled{true};

  // Hz
  double cutoff_freq{10.0};

  // rad
  double deadband{0.000873};
};

struct JointImpedanceConfig {
  // Sized by the hand: JointImpedanceConfig config(hand.get_description())
  JointImpedanceConfig() = delete;

  // The model default, the same stiffness on every active joint
  AIDIN_HAND2_EXPORT explicit JointImpedanceConfig(const HandDescription& description);

  // Per active joint, in the order of JointImpedanceCommand::target
  // 0..1, 1 = the joint's hard stiffness
  std::vector<double> stiffness{};

  // Target low-pass, the joint position controller's without the deadband
  bool filter_enabled{true};

  // Hz
  double cutoff_freq{10.0};
};

}  // namespace aidin_hand2
