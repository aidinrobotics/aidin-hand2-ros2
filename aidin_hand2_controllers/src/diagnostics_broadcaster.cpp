// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_controllers/diagnostics_broadcaster.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

// --------------------------- State interface name ---------------------------
//   side       ∈ {left, right}
//   frame      ∈ the hand model's receive and transmit frame names
//
//   state interface : {side}_diagnostics/{field}                        (9 hand-wide fields)
//                     {side}_diagnostics/enabled_{actuator}             (0 or 1)
//                     {side}_diagnostics/issue_{actuator}               (ActuatorHealth ISSUE_*)
//                     {side}_diagnostics/actuator_error_code_{actuator} (what the actuator reports)
//                     {side}_diagnostics/receive_status_{frame}         (CommsHealth COMMS_*)
//                     {side}_diagnostics/receive_interval_ms_{frame}    (ms)
//                     {side}_diagnostics/transmit_status_{frame}        (CommsHealth COMMS_*)
//                     {side}_diagnostics/transmit_interval_ms_{frame}   (ms)
//   published topic : ~/hand_diagnostics
//                     (aidin_hand2_msgs/Diagnostics)
//
//   Claim order is the hand-wide fields, then the 3 actuator fields interleaved per actuator,
//   then the 2 receive fields per receive frame, then the 2 transmit fields per transmit frame
//   Enums arrive as an ordinal and go out as the same uint8

namespace aidin_hand2_controllers
{

namespace ah2 = aidin_hand2;

// Hand-wide fields, in the interface order the hardware exports
constexpr std::array<const char *, 9> kHandFields = {
  "alert",
  "lifecycle",
  "homing_state",
  "error_code",
  "rejected_command_count",
  "cycles",
  "deadline_misses",
  "period_ms",
  "compute_ms",
};

constexpr char kDiagnosticsComponent[] = "diagnostics";

namespace
{
// Index into kHandFields, and into the claimed state interfaces
constexpr std::size_t kAlertIndex = 0;
constexpr std::size_t kLifecycleIndex = 1;
constexpr std::size_t kHomingStateIndex = 2;
constexpr std::size_t kErrorCodeIndex = 3;
constexpr std::size_t kRejectedCommandCountIndex = 4;
constexpr std::size_t kCyclesIndex = 5;
constexpr std::size_t kDeadlineMissesIndex = 6;
constexpr std::size_t kPeriodMsIndex = 7;
constexpr std::size_t kComputeMsIndex = 8;

// The per-actuator and per-frame blocks follow the hand-wide fields
constexpr std::size_t kActuatorOffset = kHandFields.size();
constexpr std::size_t kActuatorStride = 3;
constexpr std::size_t kFrameStride = 2;
}  // namespace

// --------------------------------- Lifecycle --------------------------------

controller_interface::CallbackReturn DiagnosticsBroadcaster::on_init()
{
  auto_declare<std::string>("hand_side", "");
  auto_declare<std::string>("hand_model", "gen2");
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn DiagnosticsBroadcaster::on_configure(
  const rclcpp_lifecycle::State &)
{
  hand_side_ = get_node()->get_parameter("hand_side").as_string();
  if (hand_side_ != "left" && hand_side_ != "right") {
    RCLCPP_ERROR(
      get_node()->get_logger(), "hand_side must be 'left' or 'right', got '%s'",
      hand_side_.c_str());
    return controller_interface::CallbackReturn::ERROR;
  }
  const std::string hand_model = get_node()->get_parameter("hand_model").as_string();
  const std::optional<ah2::HandModel> model = ah2::parse_hand_model(hand_model);
  if (!model) {
    RCLCPP_ERROR(
      get_node()->get_logger(), "hand_model must be 'gen2' or 'gen2b', got '%s'",
      hand_model.c_str());
    return controller_interface::CallbackReturn::ERROR;
  }
  description_ = &ah2::get_description(*model);
  const ah2::HandDescription & description = *description_;

  const std::string diagnostics = hand_side_ + "_" + kDiagnosticsComponent + "/";
  std::vector<std::string> & names = state_interface_names_;
  names.clear();
  for (const char * field : kHandFields) {
    names.push_back(diagnostics + field);
  }
  for (const std::string & actuator : description.actuator_names) {
    names.push_back(diagnostics + "enabled_" + actuator);
    names.push_back(diagnostics + "issue_" + actuator);
    names.push_back(diagnostics + "actuator_error_code_" + actuator);
  }
  for (const std::string & frame : description.receive_names) {
    names.push_back(diagnostics + "receive_status_" + frame);
    names.push_back(diagnostics + "receive_interval_ms_" + frame);
  }
  for (const std::string & frame : description.transmit_names) {
    names.push_back(diagnostics + "transmit_status_" + frame);
    names.push_back(diagnostics + "transmit_interval_ms_" + frame);
  }

  auto publisher = get_node()->create_publisher<aidin_hand2_msgs::msg::Diagnostics>(
    "~/hand_diagnostics", rclcpp::SystemDefaultsQoS());
  publisher_ =
    std::make_shared<realtime_tools::RealtimePublisher<aidin_hand2_msgs::msg::Diagnostics>>(
      publisher);

  // Every array at the model's size here, so update() only writes values
  auto & message = publisher_->msg_;
  message.actuator_health.resize(description.actuator_count);
  message.comms_health.receive_status.assign(description.receive_names.size(), 0);
  message.comms_health.receive_interval_ms.assign(description.receive_names.size(), 0.0F);
  message.comms_health.transmit_status.assign(description.transmit_names.size(), 0);
  message.comms_health.transmit_interval_ms.assign(description.transmit_names.size(), 0.0F);
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn DiagnosticsBroadcaster::on_activate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

controller_interface::CallbackReturn DiagnosticsBroadcaster::on_deactivate(
  const rclcpp_lifecycle::State &)
{
  return controller_interface::CallbackReturn::SUCCESS;
}

// -------------------------- Interface configuration -------------------------

controller_interface::InterfaceConfiguration
DiagnosticsBroadcaster::command_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::NONE, {}};
}

controller_interface::InterfaceConfiguration
DiagnosticsBroadcaster::state_interface_configuration() const
{
  return {controller_interface::interface_configuration_type::INDIVIDUAL, state_interface_names_};
}

// ---------------------------------- Update ----------------------------------

// Publishes on every call, a cycle that cannot take the publisher lock is skipped
// The rate is the standard per-controller update_rate parameter
controller_interface::return_type DiagnosticsBroadcaster::update(
  const rclcpp::Time & time, const rclcpp::Duration &)
{
  if (!publisher_ || !publisher_->trylock()) {
    return controller_interface::return_type::OK;
  }

  auto & message = publisher_->msg_;
  // A value the handle could not lock reads NaN
  const auto value = [this](std::size_t index) {
    return state_interfaces_[index].get_optional().value_or(
      std::numeric_limits<double>::quiet_NaN());
  };
  message.header.stamp = time;
  message.alert = static_cast<std::uint8_t>(value(kAlertIndex));
  message.lifecycle = static_cast<std::uint8_t>(value(kLifecycleIndex));
  message.homing_state = static_cast<std::uint8_t>(value(kHomingStateIndex));
  message.error_code = static_cast<std::uint16_t>(value(kErrorCodeIndex));
  message.rejected_command_count = static_cast<std::uint64_t>(value(kRejectedCommandCountIndex));
  message.loop_health.cycles = static_cast<std::uint64_t>(value(kCyclesIndex));
  message.loop_health.deadline_misses = static_cast<std::uint64_t>(value(kDeadlineMissesIndex));
  message.loop_health.period_ms = value(kPeriodMsIndex);
  message.loop_health.compute_ms = value(kComputeMsIndex);

  for (std::size_t i = 0; i < message.actuator_health.size(); ++i) {
    const std::size_t index = kActuatorOffset + i * kActuatorStride;
    auto & health = message.actuator_health[i];
    health.enabled = value(index) != 0.0;
    health.issue = static_cast<std::uint8_t>(value(index + 1));
    health.actuator_error_code = static_cast<std::uint16_t>(value(index + 2));
  }

  auto & comms = message.comms_health;
  const std::size_t receive_offset = kActuatorOffset + message.actuator_health.size() * kActuatorStride;
  for (std::size_t i = 0; i < comms.receive_status.size(); ++i) {
    const std::size_t index = receive_offset + i * kFrameStride;
    comms.receive_status[i] = static_cast<std::uint8_t>(value(index));
    comms.receive_interval_ms[i] = static_cast<float>(value(index + 1));
  }
  const std::size_t transmit_offset = receive_offset + comms.receive_status.size() * kFrameStride;
  for (std::size_t i = 0; i < comms.transmit_status.size(); ++i) {
    const std::size_t index = transmit_offset + i * kFrameStride;
    comms.transmit_status[i] = static_cast<std::uint8_t>(value(index));
    comms.transmit_interval_ms[i] = static_cast<float>(value(index + 1));
  }

  publisher_->unlockAndPublish();
  return controller_interface::return_type::OK;
}

}  // namespace aidin_hand2_controllers

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_controllers::DiagnosticsBroadcaster, controller_interface::ControllerInterface)
