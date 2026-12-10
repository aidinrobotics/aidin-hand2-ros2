// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <limits>
#include <vector>

#include <aidin_hand2/types/description.hpp>
#include <aidin_hand2/types/state.hpp>

namespace aidin_hand2
{

// ---------------------------------- Alert -----------------------------------

// One value to show, computed by the SDK from the rest of Diagnostics
enum class Alert : std::uint8_t {
  None = 0,

  // An actuator error code alone, a lost tactile frame or a slow loop
  Warn = 1,

  // Faulted, an actuator issue, a lost hand frame or transmit, or an actuator off in Running
  Error = 2,
};

// Alert name for logs
[[nodiscard]] constexpr const char* to_string(Alert alert) noexcept
{
  switch (alert) {
    case Alert::None: return "None";
    case Alert::Warn: return "Warn";
    case Alert::Error: return "Error";
  }
  return "Unknown";
}

// ---------------------------- Actuator error code ---------------------------

// What the actuator itself reports
enum class ActuatorErrorCode : std::uint16_t {
  None = 0x0000,
  OverCurrentError = 0x2310,
  OverVoltageError = 0x3210,
  UnderVoltageError = 0x3220,
  OverTemperatureError = 0x4210,
  CurrentDetectionError = 0x5210,
  SpeedError = 0x7310,
  CommunicationError = 0x7500,
  FollowingError = 0x8611,
  HallSensorError = 0xFF01,
  OverLoadError = 0xFF02,
  PositiveLimitSwitchError = 0xFF03,
  NegativeLimitSwitchError = 0xFF04,
  EmergencySwitchError = 0xFF05,
  Sto1Error = 0xFF06,
  Sto2Error = 0xFF07,
  SerialEncoderChannelAError = 0xFF24,
  SerialEncoderChannelADisconnectedError = 0xFF25,
  SerialEncoderChannelBError = 0xFF26,
  SerialEncoderChannelBDisconnectedError = 0xFF27,
};

// ActuatorErrorCode name for logs
[[nodiscard]] constexpr const char* to_string(ActuatorErrorCode code) noexcept
{
  switch (code) {
    case ActuatorErrorCode::None: return "None";
    case ActuatorErrorCode::OverCurrentError: return "OverCurrentError";
    case ActuatorErrorCode::OverVoltageError: return "OverVoltageError";
    case ActuatorErrorCode::UnderVoltageError: return "UnderVoltageError";
    case ActuatorErrorCode::OverTemperatureError: return "OverTemperatureError";
    case ActuatorErrorCode::CurrentDetectionError: return "CurrentDetectionError";
    case ActuatorErrorCode::SpeedError: return "SpeedError";
    case ActuatorErrorCode::CommunicationError: return "CommunicationError";
    case ActuatorErrorCode::FollowingError: return "FollowingError";
    case ActuatorErrorCode::HallSensorError: return "HallSensorError";
    case ActuatorErrorCode::OverLoadError: return "OverLoadError";
    case ActuatorErrorCode::PositiveLimitSwitchError: return "PositiveLimitSwitchError";
    case ActuatorErrorCode::NegativeLimitSwitchError: return "NegativeLimitSwitchError";
    case ActuatorErrorCode::EmergencySwitchError: return "EmergencySwitchError";
    case ActuatorErrorCode::Sto1Error: return "Sto1Error";
    case ActuatorErrorCode::Sto2Error: return "Sto2Error";
    case ActuatorErrorCode::SerialEncoderChannelAError: return "SerialEncoderChannelAError";
    case ActuatorErrorCode::SerialEncoderChannelADisconnectedError: return "SerialEncoderChannelADisconnectedError";
    case ActuatorErrorCode::SerialEncoderChannelBError: return "SerialEncoderChannelBError";
    case ActuatorErrorCode::SerialEncoderChannelBDisconnectedError: return "SerialEncoderChannelBDisconnectedError";
  }
  return "Unknown";
}

// ------------------------------ Actuator issue ------------------------------

// What the SDK holds against one actuator
enum class ActuatorIssue : std::uint8_t {
  None = 0,

  // No data from it after connect
  NoResponse = 1,

  // run() did not enable it in time (E503)
  EnableTimeout = 2,

  // Its error or enable loss reached the safety policy limit (E507)
  ErrorLimitReached = 3,

  // Did not confirm the stop (E402, E505)
  StopUnconfirmed = 4,

  // Homing step 1, 2 or 3 did not finish in time
  HomingEnableTimeout = 5,
  HomingDisableTimeout = 6,
  HomingReEnableTimeout = 7,

  // Homing step 6 SetHome reported a homing error
  HomingSetHomeError = 8,

  // Homing step 6 SetHome did not finish in time
  HomingSetHomeTimeout = 9,

  // Its error or enable loss did not clear in time (E506)
  ErrorClearFailed = 10,
};

// ActuatorIssue name for logs
[[nodiscard]] constexpr const char* to_string(ActuatorIssue issue) noexcept
{
  switch (issue) {
    case ActuatorIssue::None: return "None";
    case ActuatorIssue::NoResponse: return "NoResponse";
    case ActuatorIssue::EnableTimeout: return "EnableTimeout";
    case ActuatorIssue::ErrorLimitReached: return "ErrorLimitReached";
    case ActuatorIssue::StopUnconfirmed: return "StopUnconfirmed";
    case ActuatorIssue::HomingEnableTimeout: return "HomingEnableTimeout";
    case ActuatorIssue::HomingDisableTimeout: return "HomingDisableTimeout";
    case ActuatorIssue::HomingReEnableTimeout: return "HomingReEnableTimeout";
    case ActuatorIssue::HomingSetHomeError: return "HomingSetHomeError";
    case ActuatorIssue::HomingSetHomeTimeout: return "HomingSetHomeTimeout";
    case ActuatorIssue::ErrorClearFailed: return "ErrorClearFailed";
  }
  return "Unknown";
}

// ---------------------------------- Health ----------------------------------

// One actuator, all empty when it is in disabled_actuators
struct ActuatorHealth {
  // Operation enabled, normal to be false while not running
  bool enabled{};

  // What the SDK holds against it
  ActuatorIssue issue{};

  // What it reports itself now
  ActuatorErrorCode actuator_error_code{};
};

struct LoopHealth {
  std::uint64_t cycles{};

  // Cycles that overran the control period
  std::uint64_t deadline_misses{};

  // Mean period over the last second, and the last cycle's compute time
  double period_ms{};
  double compute_ms{};
};

// Whether one frame still arrives, or the command still goes out
enum class CommsStatus : std::uint8_t {
  // Not arrived since connect(), or not sending outside Running
  Inactive = 0,

  Ok = 1,

  // Received frames only: nothing for more than 100 ms after they had started
  Lost = 2,

  // The command only: a send failed and faulted the hand with E404
  Failed = 3,
};

// CommsStatus name for logs
[[nodiscard]] constexpr const char* to_string(CommsStatus status) noexcept
{
  switch (status) {
    case CommsStatus::Inactive: return "Inactive";
    case CommsStatus::Ok: return "Ok";
    case CommsStatus::Lost: return "Lost";
    case CommsStatus::Failed: return "Failed";
  }
  return "Unknown";
}

struct CommsHealth {
  // In receive_names order
  std::vector<CommsStatus> receive_status{};

  // ms between the last two arrivals, by the kernel's receive time, NaN unless receive_status is Ok
  std::vector<float> receive_interval_ms{};

  // In transmit_names order
  std::vector<CommsStatus> transmit_status{};

  // ms between the last two accepted sends, NaN unless transmit_status is Ok
  std::vector<float> transmit_interval_ms{};
};

// --------------------------------- Diagnostics ------------------------------

// Comms, loop and actuator health, frozen in Faulted and Disconnected
struct Diagnostics {
  Diagnostics() = default;

  // Every array at this model's size
  explicit Diagnostics(const HandDescription& description)
  : actuator_health(description.actuator_count),
    comms_health{std::vector<CommsStatus>(description.receive_names.size()),
                 std::vector<float>(description.receive_names.size(), std::numeric_limits<float>::quiet_NaN()),
                 std::vector<CommsStatus>(description.transmit_names.size()),
                 std::vector<float>(description.transmit_names.size(), std::numeric_limits<float>::quiet_NaN())}
  {
  }

  Alert alert{};

  // What the hand was observed to reach, not what was asked for
  HandLifecycle lifecycle{HandLifecycle::Disconnected};

  HomingState homing_state{HomingState::NotRun};

  // The cause that put the hand in Faulted, 0 while not Faulted
  std::uint16_t error_code{};

  // Sized actuator_count
  std::vector<ActuatorHealth> actuator_health{};

  CommsHealth comms_health{};

  LoopHealth loop_health{};

  // set_command() calls dropped for a NaN, Inf or out-of-range target
  std::uint64_t rejected_command_count{};
};

}  // namespace aidin_hand2
