// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#include "aidin_hand2_hardware/aidin_hand2_system_interface.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <utility>

#include "rclcpp/rclcpp.hpp"

// Command interface contract, one hand
//   <side>_hand_control/command_lock                                   x1
//   <side>_joint_position_command/target_position_rad.<active_joint>   per active joint
//   <side>_joint_impedance_command/target_position_rad.<active_joint>  per active joint
//   <side>_actuator_position_command/target_position_cnt.<actuator>    per actuator
//   <side>_actuator_effort_command/target_effort_pct.<actuator>        per actuator
//
// command_lock is claim-only, and a mode switch takes either an empty set or exactly
// one complete mode set with the lock
// Tuning is not a command, it reaches the SDK from this component's own node parameters
namespace aidin_hand2_hardware
{

namespace
{

// Custom state interfaces carry the unit in the name, the standard joint position does not
constexpr char kPositionCountInterface[] = "position_count";
constexpr char kVelocityRpmInterface[] = "velocity_rpm";
constexpr char kCurrentMilliampInterface[] = "current_ma";

constexpr char kPositionInterface[] = "position";
constexpr char kVelocityInterface[] = "velocity";
constexpr char kEffortInterface[] = "effort";

// Hand-wide components, grouped the way diagnostics is
constexpr char kCommandedComponent[] = "commanded";
constexpr char kTimestampComponent[] = "timestamp";

// Command echo, on the <prefix>commanded component
constexpr char kCommandModeInterface[] = "command_mode";
constexpr char kSetpointModeInterface[] = "setpoint_mode";
constexpr char kSourceInterface[] = "source";
constexpr char kTargetPositionRadInterface[] = "target_position_rad";
constexpr char kTargetPositionCountInterface[] = "target_position_cnt";
constexpr char kTargetEffortInterface[] = "target_effort_pct";
constexpr char kSetpointPositionCountInterface[] = "setpoint_position_cnt";
constexpr char kSetpointEffortInterface[] = "setpoint_effort_pct";

// Upper bound of max_effort, 0.1% of rated current, which the SDK clamps to
constexpr double kMaxEffortLimit = 2000.0;

// Observation wall-clock for header.stamp, on the <prefix>timestamp component
constexpr char kStampSecInterface[] = "sec";
constexpr char kStampNanosecInterface[] = "nanosec";

// Settings the SDK holds, on the <prefix>controller_config component, named after the parameters
// max_effort.<actuator> and joint_impedance.stiffness.<joint> are built per index
constexpr char kControllerConfigComponent[] = "controller_config";
constexpr std::array<const char *, 3> kJointPositionConfigInterfaceNames = {
  "joint_position.filter_enabled",
  "joint_position.cutoff_freq",
  "joint_position.deadband",
};
constexpr std::array<const char *, 2> kJointImpedanceConfigInterfaceNames = {
  "joint_impedance.filter_enabled",
  "joint_impedance.cutoff_freq",
};

// Interface order of the hand-wide diagnostics, matching the hand_diagnostics_ array
// Enums go out as their ordinal and the broadcaster names them
constexpr std::array<const char *, 9> kHandDiagnosticsInterfaceNames = {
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

// Tuning parameters on the service node
constexpr char kMaxEffortParameter[] = "max_effort";
constexpr char kPositionFilterParameter[] = "joint_position.filter_enabled";
constexpr char kPositionCutoffParameter[] = "joint_position.cutoff_freq";
constexpr char kPositionDeadbandParameter[] = "joint_position.deadband";
constexpr char kStiffnessParameter[] = "joint_impedance.stiffness";
constexpr char kImpedanceFilterParameter[] = "joint_impedance.filter_enabled";
constexpr char kImpedanceCutoffParameter[] = "joint_impedance.cutoff_freq";
constexpr char kWorkspaceClampParameter[] = "workspace_clamp";
constexpr std::array<ah2::WorkspaceClamp, 2> kWorkspaceClamps{
  ah2::WorkspaceClamp::PreserveFlexion, ah2::WorkspaceClamp::Nearest};

// The SDK enum whose to_string() matches text, nullopt for anything else
template <typename Enum, std::size_t N>
std::optional<Enum> parse_enum(const std::string & text, const std::array<Enum, N> & values);

// Every to_string() of values, for a refusal message
template <typename Enum, std::size_t N>
std::string enum_names(const std::array<Enum, N> & values);

// Component name a mode writes its targets to
std::string command_component(const std::string & side, ah2::CommandMode mode);

// Whether a command interface array is entirely NaN, which means no command this cycle
bool all_nan(const std::vector<double> & values);

// Sends SDK lines of the hand on side to logger_name
void register_sdk_logger(const std::string & side, const std::string & logger_name);

// The registered hand logger for an SDK logger name, aidin_hand2 for any other
rclcpp::Logger sdk_logger_for(const std::string & sdk_logger);

}  // namespace

// ------------------------------- Construction -------------------------------

AidinHand2SystemInterface::~AidinHand2SystemInterface()
{
  stop_service_node();
}

// -------------------------------- Lifecycle ---------------------------------

CallbackReturn AidinHand2SystemInterface::on_init(const hardware_interface::HardwareInfo & info)
{
  if (SystemInterface::on_init(info) != CallbackReturn::SUCCESS) {
    return CallbackReturn::ERROR;
  }

  // Relay SDK logs to ROS logging, once per process
  // The SDK logger is global, and record.logger picks the hand's logger
  static std::once_flag sdk_log_callback_registered;
  std::call_once(sdk_log_callback_registered, [] {
    ah2::set_log_callback([](const ah2::LogRecord & record) {
      const rclcpp::Logger sdk_logger = sdk_logger_for(record.logger);
      const char * text = record.message.c_str();
      const unsigned code = record.code;
      switch (record.level) {
        case ah2::LogLevel::Trace:
        case ah2::LogLevel::Debug:
          if (code != 0) RCLCPP_DEBUG(sdk_logger, "[E%u] %s", code, text);
          else RCLCPP_DEBUG(sdk_logger, "%s", text);
          break;
        case ah2::LogLevel::Info:
          if (code != 0) RCLCPP_INFO(sdk_logger, "[E%u] %s", code, text);
          else RCLCPP_INFO(sdk_logger, "%s", text);
          break;
        case ah2::LogLevel::Warn:
          if (code != 0) RCLCPP_WARN(sdk_logger, "[E%u] %s", code, text);
          else RCLCPP_WARN(sdk_logger, "%s", text);
          break;
        case ah2::LogLevel::Error:
          if (code != 0) RCLCPP_ERROR(sdk_logger, "[E%u] %s", code, text);
          else RCLCPP_ERROR(sdk_logger, "%s", text);
          break;
        default:
          if (code != 0) RCLCPP_FATAL(sdk_logger, "[E%u] %s", code, text);
          else RCLCPP_FATAL(sdk_logger, "%s", text);
          break;
      }
    });

    // Silence the SDK console sink, leaving the ROS path as the only output
    ah2::set_log_to_console(false);
  });

  // hardware_parameters are all strings
  // An empty value keeps the fallback, a malformed one throws into the catch below
  const auto parameter = [this](const std::string & key) -> std::string {
    const auto found = info_.hardware_parameters.find(key);
    return found == info_.hardware_parameters.end() ? std::string{} : found->second;
  };
  const auto as_int = [&](const std::string & key, int fallback) {
    const std::string value = parameter(key);
    return value.empty() ? fallback : std::stoi(value);
  };

  can_interface_ = parameter("can_interface");
  if (can_interface_.empty()) {
    RCLCPP_FATAL(logger(), "missing hardware parameter: can_interface");
    return CallbackReturn::ERROR;
  }

  const std::string hand_side_text = parameter("hand_side");
  if (hand_side_text == "left") {
    hand_side_ = ah2::HandSide::Left;
  } else if (hand_side_text == "right") {
    hand_side_ = ah2::HandSide::Right;
  } else {
    RCLCPP_FATAL(logger(), "hand_side must be 'left' or 'right', got '%s'", hand_side_text.c_str());
    return CallbackReturn::ERROR;
  }
  hand_side_name_ = hand_side_text;
  prefix_ = hand_side_name_ + "_";
  register_sdk_logger(hand_side_name_, info_.name);

  // Optional, gen2 when missing
  const std::string hand_model_text = parameter("hand_model");
  const std::optional<ah2::HandModel> hand_model = hand_model_text.empty() ?
    std::optional<ah2::HandModel>{ah2::HandModel::Gen2} : ah2::parse_hand_model(hand_model_text);
  if (!hand_model) {
    RCLCPP_FATAL(logger(), "hand_model must be 'gen2' or 'gen2b', got '%s'", hand_model_text.c_str());
    return CallbackReturn::ERROR;
  }
  hand_model_ = *hand_model;

  // xacro emits a bool as "True" or "False"
  const std::string auto_home_text = parameter("auto_home");
  if (auto_home_text != "True" && auto_home_text != "False") {
    RCLCPP_FATAL(logger(), "auto_home must be True/False, got '%s'", auto_home_text.c_str());
    return CallbackReturn::ERROR;
  }
  auto_home_ = auto_home_text == "True";

  // Optional, an SDK to_string() value and the HandConfig default when missing
  const auto parse = [&](const std::string & key, auto & target, const auto & values) {
    const std::string text = parameter(key);
    if (text.empty()) return true;
    const auto parsed = parse_enum(text, values);
    if (!parsed) {
      RCLCPP_FATAL(logger(), "%s must be one of %s, got '%s'", key.c_str(),
                   enum_names(values).c_str(), text.c_str());
      return false;
    }
    target = *parsed;
    return true;
  };
  const std::array<ah2::ConnectionMode, 3> connection_modes{
    ah2::ConnectionMode::TactileIncluded, ah2::ConnectionMode::TactileExcluded,
    ah2::ConnectionMode::TactileOnly};
  const std::array<ah2::SafetyPolicy, 3> safety_policies{
    ah2::SafetyPolicy::LooseSafe, ah2::SafetyPolicy::Safe, ah2::SafetyPolicy::StrictSafe};
  if (!parse("connection_mode", connection_mode_, connection_modes) ||
      !parse("actuator_safety_policy", actuator_safety_policy_, safety_policies) ||
      !parse("tactile_safety_policy", tactile_safety_policy_, safety_policies))
  {
    return CallbackReturn::ERROR;
  }

  try {
    rt_cpu_affinity_ = as_int("rt_cpu_affinity", rt_cpu_affinity_);

    // Comma separated index list such as "0,1,2,3", spaces allowed and the range checked by the SDK
    disabled_actuators_.clear();
    const std::string disabled_text = parameter("disabled_actuators");
    std::string token;
    for (std::size_t i = 0; i <= disabled_text.size(); ++i) {
      const char character = (i < disabled_text.size()) ? disabled_text[i] : ',';
      if (character == ',') {
        if (!token.empty()) disabled_actuators_.push_back(std::stoi(token));
        token.clear();
      } else if (character != ' ') {
        token += character;
      }
    }
  } catch (const std::exception & exception) {
    RCLCPP_FATAL(logger(), "invalid numeric hardware parameter: %s", exception.what());
    return CallbackReturn::ERROR;
  }

  // Every name and size below comes from the model
  description_ = &ah2::get_description(hand_model_);
  const ah2::HandDescription & description = *description_;
  actuator_names_ = description.actuator_names;
  joint_names_ = description.joint_names;
  active_joint_names_.clear();
  for (const std::size_t joint : description.active_joints) {
    active_joint_names_.push_back(description.joint_names[joint]);
  }

  // Sized once here, the exported interfaces point into these vectors
  const double unset = std::numeric_limits<double>::quiet_NaN();
  const std::size_t actuators = description.actuator_count;
  const std::size_t joints = description.joint_count;
  const std::size_t active_joints = description.active_joint_count;
  const std::size_t receives = description.receive_names.size();
  const std::size_t transmits = description.transmit_names.size();

  state_ = ah2::HandState(description);
  diagnostics_ = ah2::Diagnostics(description);
  joint_position_rad_.assign(joints, 0.0);
  joint_velocity_rad_s_.assign(joints, 0.0);
  joint_effort_nm_.assign(joints, 0.0);
  actuator_position_count_.assign(actuators, 0.0);
  actuator_velocity_rpm_.assign(actuators, 0.0);
  actuator_current_ma_.assign(actuators, 0.0);
  tactile_.assign(description.taxel_count, 0.0);

  actuator_enabled_.assign(actuators, 0.0);
  actuator_issue_.assign(actuators, 0.0);
  actuator_error_code_.assign(actuators, 0.0);
  receive_status_.assign(receives, 0.0);
  receive_interval_ms_.assign(receives, unset);
  transmit_status_.assign(transmits, 0.0);
  transmit_interval_ms_.assign(transmits, unset);

  commanded_target_rad_.assign(active_joints, unset);
  commanded_target_position_count_.assign(actuators, unset);
  commanded_target_effort_pct_.assign(actuators, unset);
  commanded_setpoint_position_count_.assign(actuators, unset);
  commanded_setpoint_effort_pct_.assign(actuators, unset);

  config_max_effort_.assign(actuators, 0.0);
  config_stiffness_.assign(active_joints, 0.0);

  joint_position_target_rad_.assign(active_joints, unset);
  joint_impedance_target_rad_.assign(active_joints, unset);
  actuator_position_target_count_.assign(actuators, unset);
  actuator_effort_target_pct_.assign(actuators, unset);

  joint_position_command_.emplace(description);
  joint_impedance_command_.emplace(description);
  actuator_position_command_.emplace(description);
  actuator_effort_command_.emplace(description);

  return CallbackReturn::SUCCESS;
}

CallbackReturn AidinHand2SystemInterface::on_configure(const rclcpp_lifecycle::State &)
{
  try {
    ah2::HandConfig config{can_interface_, hand_side_, hand_model_};
    config.rt_cpu_affinity = rt_cpu_affinity_;
    config.disabled_actuators = disabled_actuators_;
    config.connection_mode = connection_mode_;
    config.actuator_safety_policy = actuator_safety_policy_;
    config.tactile_safety_policy = tactile_safety_policy_;

    // run() homes first while the hand is unhomed
    config.auto_home = auto_home_;

    hand_ = manager_.create(config);

    // Ahead of connect(), so a wrong value in controllers.yaml stops the hand before it connects
    if (declare_tuning_parameters()) {
      hand_->connect();
      hand_->get_state(state_);
      hand_->get_diagnostics(diagnostics_);
      read_controller_config();
      start_service_node();
      return CallbackReturn::SUCCESS;
    }
  } catch (const ah2::Exception & exception) {
    RCLCPP_ERROR(logger(), "%s", exception.what());
  }

  if (hand_) {
    try {
      manager_.destroy(*hand_);
    } catch (const ah2::Exception & exception) {
      RCLCPP_WARN(logger(), "%s", exception.what());
    }
    hand_.reset();
  }
  return CallbackReturn::ERROR;
}

CallbackReturn AidinHand2SystemInterface::on_activate(const rclcpp_lifecycle::State &)
{
  std::string failure_message;
  if (!exec_run(failure_message)) {
    RCLCPP_ERROR(logger(), "%s", failure_message.c_str());
    return CallbackReturn::ERROR;
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn AidinHand2SystemInterface::on_deactivate(const rclcpp_lifecycle::State &)
{
  // stop() interrupts a homing in progress and blocks until the actuators confirm
  std::string failure_message;
  if (!exec_stop(failure_message)) {
    RCLCPP_ERROR(logger(), "%s", failure_message.c_str());
    return CallbackReturn::ERROR;
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn AidinHand2SystemInterface::on_cleanup(const rclcpp_lifecycle::State &)
{
  stop_service_node();
  if (hand_) {
    // destroy() tears down a live connection on its own
    try {
      hand_->disconnect();
    } catch (const ah2::Exception & exception) {
      RCLCPP_WARN(logger(), "%s", exception.what());
    }
    try {
      manager_.destroy(*hand_);
    } catch (const ah2::Exception & exception) {
      RCLCPP_WARN(logger(), "%s", exception.what());
    }
    hand_.reset();
  }
  return CallbackReturn::SUCCESS;
}

CallbackReturn AidinHand2SystemInterface::on_shutdown(const rclcpp_lifecycle::State & previous_state)
{
  return on_cleanup(previous_state);
}

// ----------------------------- Interface export -----------------------------

std::vector<hardware_interface::StateInterface>
AidinHand2SystemInterface::export_state_interfaces()
{
  std::vector<hardware_interface::StateInterface> interfaces;

  const ah2::HandDescription & description = *description_;

  // Actuator motion and sensing, while health goes to the diagnostics gpio
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    const std::string joint = prefix_ + actuator_names_[i];
    interfaces.emplace_back(joint, kPositionCountInterface, &actuator_position_count_[i]);
    interfaces.emplace_back(joint, kVelocityRpmInterface, &actuator_velocity_rpm_[i]);
    interfaces.emplace_back(joint, kCurrentMilliampInterface, &actuator_current_ma_[i]);
  }

  for (std::size_t i = 0; i < joint_names_.size(); ++i) {
    const std::string joint = prefix_ + joint_names_[i];
    interfaces.emplace_back(joint, kPositionInterface, &joint_position_rad_[i]);
    interfaces.emplace_back(joint, kVelocityInterface, &joint_velocity_rad_s_[i]);
  }
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(prefix_ + active_joint_names_[i], kEffortInterface,
                            &joint_effort_nm_[description.active_joints[i]]);
  }

  // One sensor per tactile area, named after the area in lower case, taxels from 0
  std::size_t taxel = 0;
  for (std::size_t area = 0; area < description.tactile_areas.size(); ++area) {
    std::string sensor = ah2::to_string(description.tactile_areas[area]);
    std::transform(sensor.begin(), sensor.end(), sensor.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    sensor = prefix_ + sensor + "_sensor";
    for (std::size_t i = 0; i < description.tactile_area_sizes[area]; ++i) {
      interfaces.emplace_back(sensor, "tactile_" + std::to_string(i), &tactile_[taxel++]);
    }
  }

  const std::string diagnostics = prefix_ + "diagnostics";
  for (std::size_t i = 0; i < kHandDiagnosticsInterfaceNames.size(); ++i) {
    interfaces.emplace_back(diagnostics, kHandDiagnosticsInterfaceNames[i], &hand_diagnostics_[i]);
  }
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    interfaces.emplace_back(diagnostics, "enabled_" + actuator_names_[i], &actuator_enabled_[i]);
    interfaces.emplace_back(diagnostics, "issue_" + actuator_names_[i], &actuator_issue_[i]);
    interfaces.emplace_back(
      diagnostics, "actuator_error_code_" + actuator_names_[i], &actuator_error_code_[i]);
  }
  for (std::size_t i = 0; i < description.receive_names.size(); ++i) {
    const std::string & frame = description.receive_names[i];
    interfaces.emplace_back(diagnostics, "receive_status_" + frame, &receive_status_[i]);
    interfaces.emplace_back(diagnostics, "receive_interval_ms_" + frame, &receive_interval_ms_[i]);
  }
  for (std::size_t i = 0; i < description.transmit_names.size(); ++i) {
    const std::string & frame = description.transmit_names[i];
    interfaces.emplace_back(diagnostics, "transmit_status_" + frame, &transmit_status_[i]);
    interfaces.emplace_back(diagnostics, "transmit_interval_ms_" + frame, &transmit_interval_ms_[i]);
  }

  // Command echo, CommandedState split by unit over the flat double boundary
  // command_mode and setpoint_mode say which field is valid, and the broadcaster rebuilds the message
  const std::string commanded = prefix_ + kCommandedComponent;
  interfaces.emplace_back(commanded, kCommandModeInterface, &commanded_mode_);
  interfaces.emplace_back(commanded, kSetpointModeInterface, &commanded_setpoint_mode_);
  interfaces.emplace_back(commanded, kSourceInterface, &commanded_source_);
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(
      commanded, std::string(kTargetPositionRadInterface) + "." + active_joint_names_[i],
      &commanded_target_rad_[i]);
  }
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    const std::string suffix = "." + actuator_names_[i];
    interfaces.emplace_back(commanded, kTargetPositionCountInterface + suffix,
                            &commanded_target_position_count_[i]);
    interfaces.emplace_back(commanded, kTargetEffortInterface + suffix,
                            &commanded_target_effort_pct_[i]);
    interfaces.emplace_back(commanded, kSetpointPositionCountInterface + suffix,
                            &commanded_setpoint_position_count_[i]);
    interfaces.emplace_back(commanded, kSetpointEffortInterface + suffix,
                            &commanded_setpoint_effort_pct_[i]);
  }

  // Settings the SDK holds, in the field order of aidin_hand2_msgs/ControllerConfig
  const std::string controller_config = prefix_ + kControllerConfigComponent;
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    interfaces.emplace_back(controller_config, "max_effort." + actuator_names_[i],
                            &config_max_effort_[i]);
  }
  for (std::size_t i = 0; i < kJointPositionConfigInterfaceNames.size(); ++i) {
    interfaces.emplace_back(controller_config, kJointPositionConfigInterfaceNames[i],
                            &config_joint_position_[i]);
  }
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(
      controller_config, "joint_impedance.stiffness." + active_joint_names_[i],
      &config_stiffness_[i]);
  }
  for (std::size_t i = 0; i < kJointImpedanceConfigInterfaceNames.size(); ++i) {
    interfaces.emplace_back(controller_config, kJointImpedanceConfigInterfaceNames[i],
                            &config_joint_impedance_[i]);
  }
  interfaces.emplace_back(controller_config, kWorkspaceClampParameter, &config_workspace_clamp_);

  const std::string timestamp = prefix_ + kTimestampComponent;
  interfaces.emplace_back(timestamp, kStampSecInterface, &observed_stamp_sec_);
  interfaces.emplace_back(timestamp, kStampNanosecInterface, &observed_stamp_nanosec_);

  return interfaces;
}

std::vector<hardware_interface::CommandInterface>
AidinHand2SystemInterface::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> interfaces;

  interfaces.emplace_back(
    hand_side_name_ + "_hand_control", "command_lock", &command_lock_);

  const std::string joint_position_component =
    command_component(hand_side_name_, ah2::CommandMode::JointPosition);
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(
      joint_position_component, "target_position_rad." + active_joint_names_[i],
      &joint_position_target_rad_[i]);
  }

  const std::string joint_impedance_component =
    command_component(hand_side_name_, ah2::CommandMode::JointImpedance);
  for (std::size_t i = 0; i < active_joint_names_.size(); ++i) {
    interfaces.emplace_back(
      joint_impedance_component, "target_position_rad." + active_joint_names_[i],
      &joint_impedance_target_rad_[i]);
  }

  const std::string actuator_position_component =
    command_component(hand_side_name_, ah2::CommandMode::ActuatorPosition);
  const std::string actuator_effort_component =
    command_component(hand_side_name_, ah2::CommandMode::ActuatorEffort);
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    interfaces.emplace_back(
      actuator_position_component, "target_position_cnt." + actuator_names_[i],
      &actuator_position_target_count_[i]);
  }
  for (std::size_t i = 0; i < actuator_names_.size(); ++i) {
    interfaces.emplace_back(
      actuator_effort_component, "target_effort_pct." + actuator_names_[i],
      &actuator_effort_target_pct_[i]);
  }

  return interfaces;
}

// ------------------------------- Command mode -------------------------------

hardware_interface::return_type AidinHand2SystemInterface::prepare_command_mode_switch(
  const std::vector<std::string> & start_interfaces,
  const std::vector<std::string> & stop_interfaces)
{
  // Apply the start and stop delta to the claim set, then demand one complete mode
  // Neither a suffix guess nor a partial claim is accepted
  const auto all_names = all_command_interfaces();
  const std::set<std::string> owned(all_names.begin(), all_names.end());
  pending_command_interfaces_ = active_command_interfaces_;

  for (const std::string & name : stop_interfaces) {
    if (owned.count(name) != 0) pending_command_interfaces_.erase(name);
  }
  for (const std::string & name : start_interfaces) {
    if (owned.count(name) != 0) pending_command_interfaces_.insert(name);
  }

  const auto decoded = exact_mode_for_interfaces(pending_command_interfaces_);
  if (!decoded) {
    pending_mode_switch_valid_ = false;
    RCLCPP_ERROR(
      logger(),
      "cannot switch mode: command interfaces must be one complete mode port plus command_lock");
    return hardware_interface::return_type::ERROR;
  }

  pending_mode_ = *decoded;
  pending_mode_switch_valid_ = true;
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type AidinHand2SystemInterface::perform_command_mode_switch(
  const std::vector<std::string> & /*start_interfaces*/,
  const std::vector<std::string> & /*stop_interfaces*/)
{
  if (!pending_mode_switch_valid_) return hardware_interface::return_type::ERROR;
  active_command_interfaces_ = pending_command_interfaces_;
  command_mode_ = pending_mode_;
  pending_mode_switch_valid_ = false;

  // No command until a controller writes
  clear_mode_command();

  // Until then a position mode holds the pose, where the SDK would keep the previous mode's
  // command, Idle or an effort
  hold_on_entry_ = command_mode_ == ah2::CommandMode::JointPosition ||
                   command_mode_ == ah2::CommandMode::JointImpedance ||
                   command_mode_ == ah2::CommandMode::ActuatorPosition;
  return hardware_interface::return_type::OK;
}

// ------------------------------- Control loop -------------------------------

hardware_interface::return_type AidinHand2SystemInterface::read(
  const rclcpp::Time &, const rclcpp::Duration &)
{
  if (!hand_) {
    return hardware_interface::return_type::ERROR;
  }
  const std::string previous_failure = std::exchange(read_failure_, {});
  // Copies into storage sized in on_init, never resizing it
  const auto copy = [](const auto & source, std::vector<double> & target) {
    std::copy_n(source.begin(), std::min<std::size_t>(source.size(), target.size()), target.begin());
  };
  try {
    hand_->get_state(state_);
    hand_->get_diagnostics(diagnostics_);

    copy(state_.joints.position_rad, joint_position_rad_);
    copy(state_.joints.velocity_rad_s, joint_velocity_rad_s_);
    copy(state_.joints.effort_Nm, joint_effort_nm_);
    copy(state_.actuators.position_count, actuator_position_count_);
    copy(state_.actuators.velocity_rpm, actuator_velocity_rpm_);
    copy(state_.actuators.current_mA, actuator_current_ma_);
    copy(state_.tactile, tactile_);

    // NaN marks a field the active command or setpoint mode does not carry
    const double unused = std::numeric_limits<double>::quiet_NaN();
    std::fill(commanded_target_rad_.begin(), commanded_target_rad_.end(), unused);
    std::fill(commanded_target_position_count_.begin(), commanded_target_position_count_.end(), unused);
    std::fill(commanded_target_effort_pct_.begin(), commanded_target_effort_pct_.end(), unused);
    std::fill(commanded_setpoint_position_count_.begin(), commanded_setpoint_position_count_.end(), unused);
    std::fill(commanded_setpoint_effort_pct_.begin(), commanded_setpoint_effort_pct_.end(), unused);

    const ah2::CommandedState & commanded = state_.commanded;
    commanded_mode_ = static_cast<double>(static_cast<int>(commanded.command_mode));
    switch (commanded.command_mode) {
      case ah2::CommandMode::JointPosition:
      case ah2::CommandMode::JointImpedance:
        copy(commanded.target, commanded_target_rad_);
        break;
      case ah2::CommandMode::ActuatorPosition:
        copy(commanded.target, commanded_target_position_count_);
        break;
      case ah2::CommandMode::ActuatorEffort:
        copy(commanded.target, commanded_target_effort_pct_);
        break;
      case ah2::CommandMode::Idle:
        break;
    }

    commanded_setpoint_mode_ = static_cast<double>(static_cast<int>(commanded.setpoint_mode));
    switch (commanded.setpoint_mode) {
      case ah2::SetpointMode::ActuatorPosition:
        copy(commanded.setpoint, commanded_setpoint_position_count_);
        break;
      case ah2::SetpointMode::ActuatorEffort:
        copy(commanded.setpoint, commanded_setpoint_effort_pct_);
        break;
      case ah2::SetpointMode::None:
        break;
    }
    commanded_source_ = static_cast<double>(static_cast<int>(commanded.source));

    // Integer split, a double cannot hold the whole ns count
    observed_stamp_sec_ = static_cast<double>(state_.timestamp / 1000000000LL);
    observed_stamp_nanosec_ = static_cast<double>(state_.timestamp % 1000000000LL);

    // Diagnostics in the gpio interface order
    const ah2::Diagnostics & diagnostics = diagnostics_;
    hand_diagnostics_ = {
      static_cast<double>(static_cast<int>(diagnostics.alert)),
      static_cast<double>(static_cast<int>(diagnostics.lifecycle)),
      static_cast<double>(static_cast<int>(diagnostics.homing_state)),
      static_cast<double>(diagnostics.error_code),
      static_cast<double>(diagnostics.rejected_command_count),
      static_cast<double>(diagnostics.loop_health.cycles),
      static_cast<double>(diagnostics.loop_health.deadline_misses),
      diagnostics.loop_health.period_ms,
      diagnostics.loop_health.compute_ms};

    const std::size_t actuators =
      std::min(diagnostics.actuator_health.size(), actuator_enabled_.size());
    for (std::size_t i = 0; i < actuators; ++i) {
      const ah2::ActuatorHealth & health = diagnostics.actuator_health[i];
      actuator_enabled_[i] = health.enabled ? 1.0 : 0.0;
      actuator_issue_[i] = static_cast<double>(static_cast<int>(health.issue));
      actuator_error_code_[i] =
        static_cast<double>(static_cast<std::uint16_t>(health.actuator_error_code));
    }

    const ah2::CommsHealth & comms = diagnostics.comms_health;
    const std::size_t receives = std::min(comms.receive_status.size(), receive_status_.size());
    for (std::size_t i = 0; i < receives; ++i) {
      receive_status_[i] = static_cast<double>(static_cast<int>(comms.receive_status[i]));
    }
    copy(comms.receive_interval_ms, receive_interval_ms_);
    const std::size_t transmits = std::min(comms.transmit_status.size(), transmit_status_.size());
    for (std::size_t i = 0; i < transmits; ++i) {
      transmit_status_[i] = static_cast<double>(static_cast<int>(comms.transmit_status[i]));
    }
    copy(comms.transmit_interval_ms, transmit_interval_ms_);
  } catch (const ah2::Exception & exception) {
    // get_state and get_diagnostics read a lock-free buffer and never throw on a lost link
    read_failure_ = exception.what();
    if (read_failure_ != previous_failure) {
      RCLCPP_ERROR(logger(), "%s", read_failure_.c_str());
    }
    return hardware_interface::return_type::ERROR;
  }
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type AidinHand2SystemInterface::write(
  const rclcpp::Time &, const rclcpp::Duration &)
{
  if (!hand_) {
    return hardware_interface::return_type::ERROR;
  }

  // Ahead of the gates below, tuning lands while the hand is stopped
  apply_tuning_parameters();

  // The diagnostics read() took this cycle, which keeps set_command() quiet while homing or stopped
  // A call refused past these gates returns false and the SDK logs why
  if (!started_.load() || diagnostics_.lifecycle != ah2::HandLifecycle::Running ||
      diagnostics_.homing_state != ah2::HomingState::Succeeded)
  {
    return hardware_interface::return_type::OK;
  }

  // Taken past the gates, so a switch made while homing holds once homing ends
  const bool hold = std::exchange(hold_on_entry_, false);
  const std::vector<std::size_t> & active_joints = description_->active_joints;
  bool sent = true;

  switch (command_mode_) {
    case ah2::CommandMode::Idle:
      sent = hand_->set_command(ah2::Idle{});
      break;

    case ah2::CommandMode::ActuatorPosition: {
      ah2::ActuatorPositionCommand & command = *actuator_position_command_;
      if (all_nan(actuator_position_target_count_)) {
        if (hold) {
          std::copy(actuator_position_count_.begin(), actuator_position_count_.end(),
                    command.target.begin());
          sent = hand_->set_command(command);
        }
        break;
      }
      if (!fill_command(actuator_position_target_count_, commanded_target_position_count_,
                        command.target))
      {
        warn_incomplete_command();
        break;
      }
      sent = hand_->set_command(command);
      break;
    }
    case ah2::CommandMode::ActuatorEffort: {
      ah2::ActuatorEffortCommand & command = *actuator_effort_command_;
      if (all_nan(actuator_effort_target_pct_)) break;
      if (!fill_command(actuator_effort_target_pct_, commanded_target_effort_pct_, command.target)) {
        warn_incomplete_command();
        break;
      }
      sent = hand_->set_command(command);
      break;
    }
    case ah2::CommandMode::JointPosition: {
      ah2::JointPositionCommand & command = *joint_position_command_;
      if (all_nan(joint_position_target_rad_)) {
        if (hold) {
          for (std::size_t i = 0; i < active_joints.size(); ++i) {
            command.target[i] = joint_position_rad_[active_joints[i]];
          }
          sent = hand_->set_command(command);
        }
        break;
      }
      if (!fill_command(joint_position_target_rad_, commanded_target_rad_, command.target)) {
        warn_incomplete_command();
        break;
      }
      sent = hand_->set_command(command);
      break;
    }
    case ah2::CommandMode::JointImpedance: {
      ah2::JointImpedanceCommand & command = *joint_impedance_command_;
      if (all_nan(joint_impedance_target_rad_)) {
        if (hold) {
          for (std::size_t i = 0; i < active_joints.size(); ++i) {
            command.target[i] = joint_position_rad_[active_joints[i]];
          }
          sent = hand_->set_command(command);
        }
        break;
      }
      if (!fill_command(joint_impedance_target_rad_, commanded_target_rad_, command.target)) {
        warn_incomplete_command();
        break;
      }
      sent = hand_->set_command(command);
      break;
    }
  }

  // A refused hold is tried again next cycle
  if (!sent && hold) hold_on_entry_ = true;
  return hardware_interface::return_type::OK;
}

// ------------------------------- Service node -------------------------------

void AidinHand2SystemInterface::start_service_node()
{
  if (service_executor_) {
    return;
  }

  using Trigger = std_srvs::srv::Trigger;
  using GetTactileBias = aidin_hand2_msgs::srv::GetTactileBias;
  // false leaves these groups for service_executor_, the node itself is spun by the controller manager
  stop_group_ = get_node()->create_callback_group(
    rclcpp::CallbackGroupType::MutuallyExclusive, false);
  control_group_ = get_node()->create_callback_group(
    rclcpp::CallbackGroupType::MutuallyExclusive, false);
  const rclcpp::QoS service_qos = rclcpp::ServicesQoS();

  run_service_ = get_node()->create_service<Trigger>(
    "~/run",
    [this](const std::shared_ptr<Trigger::Request> &,
           const std::shared_ptr<Trigger::Response> & response) {
      std::string failure_message;
      response->success = exec_run(failure_message);
      response->message = response->success ? "running" : failure_message;
    },
    service_qos.get_rmw_qos_profile(), control_group_);
  stop_service_ = get_node()->create_service<Trigger>(
    "~/stop",
    [this](const std::shared_ptr<Trigger::Request> &,
           const std::shared_ptr<Trigger::Response> & response) {
      std::string failure_message;
      response->success = exec_stop(failure_message);
      response->message = response->success ? "stopped" : failure_message;
    },
    service_qos.get_rmw_qos_profile(), stop_group_);
  clear_fault_service_ = get_node()->create_service<Trigger>(
    "~/clear_fault",
    [this](const std::shared_ptr<Trigger::Request> &,
           const std::shared_ptr<Trigger::Response> & response) {
      std::string failure_message;
      response->success = exec_clear_fault(failure_message);
      if (!response->success) {
        response->message = failure_message;
      } else if (auto_home_) {
        response->message = "fault cleared, call ~/run to home and resume control";
      } else {
        response->message = "fault cleared, call ~/home and ~/run to resume control";
      }
    },
    service_qos.get_rmw_qos_profile(), control_group_);
  set_tactile_bias_service_ = get_node()->create_service<Trigger>(
    "~/set_tactile_bias",
    [this](const std::shared_ptr<Trigger::Request> &,
           const std::shared_ptr<Trigger::Response> & response) {
      // Requests only, the SDK applies it from its next cycle
      response->success = hand_->set_tactile_bias();
      response->message = response->success ?
        "tactile bias set, current tactile values read as zero" :
        "tactile bias not set, the log has the reason";
    },
    service_qos.get_rmw_qos_profile(), control_group_);
  reset_tactile_bias_service_ = get_node()->create_service<Trigger>(
    "~/reset_tactile_bias",
    [this](const std::shared_ptr<Trigger::Request> &,
           const std::shared_ptr<Trigger::Response> & response) {
      response->success = hand_->reset_tactile_bias();
      response->message = response->success ?
        "tactile bias reset, tactile values are raw again" :
        "tactile bias not reset, the log has the reason";
    },
    service_qos.get_rmw_qos_profile(), control_group_);
  get_tactile_bias_service_ = get_node()->create_service<GetTactileBias>(
    "~/get_tactile_bias",
    [this](const std::shared_ptr<GetTactileBias::Request> &,
           const std::shared_ptr<GetTactileBias::Response> & response) {
      ah2::TactileState bias;
      std::string failure_message;
      response->success = exec_get_tactile_bias(bias, failure_message);
      response->message = response->success ? "tactile bias read" : failure_message;
      if (!response->success) return;

      // One field per area, empty for an area the model does not have
      const auto area = [&bias](ah2::TactileArea which, std::vector<std::int32_t> & field) {
        const ah2::Taxels taxels = bias[which];
        field.assign(taxels.begin(), taxels.end());
      };
      area(ah2::TactileArea::Thumb, response->tactile_thumb);
      area(ah2::TactileArea::Index, response->tactile_index);
      area(ah2::TactileArea::Middle, response->tactile_middle);
      area(ah2::TactileArea::Ring, response->tactile_ring);
      area(ah2::TactileArea::Baby, response->tactile_baby);
      area(ah2::TactileArea::Palm, response->tactile_palm);
    },
    service_qos.get_rmw_qos_profile(), control_group_);

  home_server_ = rclcpp_action::create_server<HomeAction>(
    get_node(), "~/home",
    [this](const rclcpp_action::GoalUUID &, const std::shared_ptr<const HomeAction::Goal> &) {
      if (homing_active_.exchange(true)) {
        RCLCPP_WARN(logger(), "home goal rejected: homing is already in progress");
        return rclcpp_action::GoalResponse::REJECT;
      }
      return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
    },
    [this](const std::shared_ptr<HomeGoalHandle> &) {
      RCLCPP_WARN(logger(), "home cancel rejected: call ~/stop to interrupt homing");
      return rclcpp_action::CancelResponse::REJECT;
    },
    [this](const std::shared_ptr<HomeGoalHandle> & goal_handle) {
      // The previous homing thread has ended, homing_active_ was false until this goal
      if (home_thread_.joinable()) home_thread_.join();
      home_thread_ = std::thread([this, goal_handle] { execute_home(goal_handle); });
    },
    rcl_action_server_get_default_options(), control_group_);

  // Two threads, so ~/stop is served while another call blocks in the SDK
  service_executor_ = std::make_unique<rclcpp::executors::MultiThreadedExecutor>(
    rclcpp::ExecutorOptions(), 2);
  service_executor_->add_callback_group(stop_group_, get_node()->get_node_base_interface());
  service_executor_->add_callback_group(control_group_, get_node()->get_node_base_interface());
  service_spin_thread_ = std::thread([this] { service_executor_->spin(); });
}

void AidinHand2SystemInterface::stop_service_node()
{
  // join() waits out a service callback still in flight
  if (service_executor_) {
    service_executor_->cancel();
  }
  if (service_spin_thread_.joinable()) {
    service_spin_thread_.join();
  }

  // A homing in progress is interrupted, its goal then aborts
  if (home_thread_.joinable()) {
    if (homing_active_.load() && hand_) {
      stop_requests_.fetch_add(1);
      try {
        hand_->stop();
      } catch (const ah2::Exception & exception) {
        RCLCPP_WARN(logger(), "%s", exception.what());
      }
    }
    home_thread_.join();
  }

  run_service_.reset();
  stop_service_.reset();
  clear_fault_service_.reset();
  set_tactile_bias_service_.reset();
  reset_tactile_bias_service_.reset();
  get_tactile_bias_service_.reset();
  home_server_.reset();
  if (service_executor_) {
    service_executor_->remove_callback_group(stop_group_);
    service_executor_->remove_callback_group(control_group_);
  }
  service_executor_.reset();
  stop_group_.reset();
  control_group_.reset();
}

// ----------------------- Hand action [service thread] -----------------------

std::string AidinHand2SystemInterface::interrupted_message(const std::string & action) const
{
  return "[" + hand_side_name_ + "] cannot " + action + ": interrupted by a stop request";
}

bool AidinHand2SystemInterface::exec_run(std::string & failure_message)
{
  // With auto_home, an unhomed hand homes first and this blocks until homing ends
  const std::uint64_t stops = stop_requests_.load();
  try {
    hand_->run();
    if (stop_requests_.load() != stops) {
      failure_message = interrupted_message("run hand");
      return false;
    }
    started_.store(true);

    // Blank the storage, the SDK holds the current pose until the first command arrives
    clear_mode_command();
    return true;
  } catch (const ah2::Exception & exception) {
    failure_message = exception.what();
    return false;
  }
}

bool AidinHand2SystemInterface::exec_stop(std::string & failure_message)
{
  // Counted ahead of the SDK call, so a call it cuts short sees the count changed when it returns
  stop_requests_.fetch_add(1);
  try {
    hand_->stop();
    started_.store(false);
    return true;
  } catch (const ah2::Exception & exception) {
    failure_message = exception.what();
    return false;
  }
}

bool AidinHand2SystemInterface::exec_clear_fault(std::string & failure_message)
{
  // Back to Connected, unhomed when it was Faulted, and write() sends nothing until the next run
  const std::uint64_t stops = stop_requests_.load();
  try {
    hand_->clear_fault();
    if (stop_requests_.load() != stops) {
      failure_message = interrupted_message("clear fault");
      return false;
    }
    started_.store(false);
    return true;
  } catch (const ah2::Exception & exception) {
    failure_message = exception.what();
    return false;
  }
}

bool AidinHand2SystemInterface::exec_get_tactile_bias(
  ah2::TactileState & bias, std::string & failure_message)
{
  try {
    bias = hand_->get_tactile_bias();
    return true;
  } catch (const ah2::Exception & exception) {
    failure_message = exception.what();
    return false;
  }
}

// ------------------------ Home action [home thread] -------------------------

void AidinHand2SystemInterface::execute_home(const std::shared_ptr<HomeGoalHandle> & goal_handle)
{
  // home() blocks, so a second thread reports homing_state every 100 ms meanwhile
  std::atomic<bool> done{false};
  std::thread reporter([this, &goal_handle, &done] {
    ah2::Diagnostics diagnostics(*description_);
    auto feedback = std::make_shared<HomeAction::Feedback>();
    while (!done.load()) {
      try {
        hand_->get_diagnostics(diagnostics);
        feedback->homing_state = static_cast<std::uint8_t>(diagnostics.homing_state);
        goal_handle->publish_feedback(feedback);
      } catch (const std::exception &) {
        // The result carries the failure
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  });

  auto result = std::make_shared<HomeAction::Result>();
  const std::uint64_t stops = stop_requests_.load();
  try {
    hand_->home();
    if (stop_requests_.load() != stops) {
      result->success = false;
      result->message = interrupted_message("home hand");
    } else {
      // Homing leaves the SDK Running, so the hand starts here as it does after run
      clear_mode_command();
      started_.store(true);
      result->success = true;
      result->message = "homed";
    }
  } catch (const ah2::Exception & exception) {
    result->success = false;
    result->message = exception.what();
    result->error_code = exception.code();
  }
  done.store(true);
  reporter.join();

  if (result->success) {
    goal_handle->succeed(result);
  } else {
    goal_handle->abort(result);
  }
  homing_active_.store(false);
}

// ----------------------------- Tuning parameter -----------------------------

bool AidinHand2SystemInterface::declare_tuning_parameters()
{
  // Defaults are read from the SDK, and launch overrides them through a block named after this
  // node in controllers.yaml
  const std::vector<double> max_effort = hand_->get_max_effort();
  const ah2::JointPositionConfig position = hand_->get_joint_position_config();
  const ah2::JointImpedanceConfig impedance = hand_->get_joint_impedance_config();
  const ah2::WorkspaceClamp workspace_clamp = hand_->get_workspace_clamp();
  {
    std::lock_guard<std::mutex> lock(tuning_mutex_);
    staged_max_effort_ = max_effort;
    staged_joint_position_ = position;
    staged_joint_impedance_ = impedance;
    staged_workspace_clamp_ = workspace_clamp;

    // apply_tuning_parameters() copies into these, sized here so it does not allocate
    applied_max_effort_ = max_effort;
    applied_joint_position_ = position;
    applied_joint_impedance_ = impedance;
    applied_workspace_clamp_ = workspace_clamp;

    // The first write() pushes the declared values
    tuning_dirty_ = true;
  }

  // A configure after cleanup finds them on this node already and keeps their values
  const auto declare = [this](const std::string & name, const rclcpp::ParameterValue & value) {
    if (!get_node()->has_parameter(name)) get_node()->declare_parameter(name, value);
  };
  const std::vector<std::string> tuning_names{
    kMaxEffortParameter,
    kPositionFilterParameter,
    kPositionCutoffParameter,
    kPositionDeadbandParameter,
    kStiffnessParameter,
    kImpedanceFilterParameter,
    kImpedanceCutoffParameter,
    kWorkspaceClampParameter,
  };
  rcl_interfaces::msg::SetParametersResult result;
  try {
    declare(tuning_names[0], rclcpp::ParameterValue(max_effort));
    declare(tuning_names[1], rclcpp::ParameterValue(position.filter_enabled));
    declare(tuning_names[2], rclcpp::ParameterValue(position.cutoff_freq));
    declare(tuning_names[3], rclcpp::ParameterValue(position.deadband));
    declare(tuning_names[4], rclcpp::ParameterValue(impedance.stiffness));
    declare(tuning_names[5], rclcpp::ParameterValue(impedance.filter_enabled));
    declare(tuning_names[6], rclcpp::ParameterValue(impedance.cutoff_freq));
    declare(tuning_names[7], rclcpp::ParameterValue(std::string(ah2::to_string(workspace_clamp))));

    // Stage what declare() picked up before attaching the callback, which sees only later changes
    result = on_set_tuning_parameters(get_node()->get_parameters(tuning_names));
  } catch (const rclcpp::exceptions::InvalidParameterTypeException & exception) {
    // A value of another type in controllers.yaml, such as 1000 for [1000.0]
    RCLCPP_ERROR(logger(), "cannot configure hand: %s", exception.what());
    return false;
  }
  if (!result.successful) {
    RCLCPP_ERROR(logger(), "cannot configure hand: %s", result.reason.c_str());
    return false;
  }

  // Attached once, the node and its parameters outlive a cleanup
  if (!tuning_callback_) {
    tuning_callback_ = get_node()->add_on_set_parameters_callback(
      [this](const std::vector<rclcpp::Parameter> & parameters) {
        return on_set_tuning_parameters(parameters);
      });
  }
  return true;
}

rcl_interfaces::msg::SetParametersResult AidinHand2SystemInterface::on_set_tuning_parameters(
  const std::vector<rclcpp::Parameter> & parameters)
{
  // An array parameter takes 1 value shared by every entry or one value per entry, per actuator
  // for max_effort and per active joint for stiffness
  // A rejection stops ROS from applying the value, so a parameter always holds the value in effect
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;

  // The node answers in every lifecycle state, a value set outside the configured one has no hand
  if (!hand_) {
    result.successful = false;
    result.reason = "hand is not configured";
    return result;
  }

  // Validate on a copy, one rejected parameter leaves the staging untouched
  std::vector<double> max_effort;
  ah2::JointPositionConfig position;
  std::optional<ah2::JointImpedanceConfig> impedance;
  ah2::WorkspaceClamp workspace_clamp;
  {
    std::lock_guard<std::mutex> lock(tuning_mutex_);
    max_effort = staged_max_effort_;
    position = staged_joint_position_;
    impedance = staged_joint_impedance_;
    workspace_clamp = staged_workspace_clamp_;
  }
  if (!impedance) {
    result.successful = false;
    result.reason = "tuning parameters are not declared yet";
    return result;
  }

  // upper bounds each value, and range names it in the rejection
  const auto expand = [&result](
    const rclcpp::Parameter & parameter, std::vector<double> & target, double upper,
    const char * range) {
    const std::vector<double> values = parameter.as_double_array();
    if (values.size() != 1 && values.size() != target.size()) {
      result.successful = false;
      result.reason =
        parameter.get_name() + " must have 1 or " + std::to_string(target.size()) + " values";
      return;
    }
    for (const double value : values) {
      if (!std::isfinite(value) || value < 0.0 || value > upper) {
        result.successful = false;
        result.reason = parameter.get_name() + " must be finite and " + range;
        return;
      }
    }
    for (std::size_t i = 0; i < target.size(); ++i) {
      target[i] = values.size() == 1 ? values[0] : values[i];
    }
  };
  const auto scalar = [&result](const rclcpp::Parameter & parameter, double & target) {
    const double value = parameter.as_double();
    if (!std::isfinite(value) || value < 0.0) {
      result.successful = false;
      result.reason = parameter.get_name() + " must be finite and >= 0";
      return;
    }
    target = value;
  };

  for (const rclcpp::Parameter & parameter : parameters) {
    const std::string & name = parameter.get_name();
    if (name == kMaxEffortParameter) {
      expand(parameter, max_effort, kMaxEffortLimit, "in [0, 2000]");
    } else if (name == kPositionFilterParameter) {
      position.filter_enabled = parameter.as_bool();
    } else if (name == kPositionCutoffParameter) {
      scalar(parameter, position.cutoff_freq);
    } else if (name == kPositionDeadbandParameter) {
      scalar(parameter, position.deadband);
    } else if (name == kStiffnessParameter) {
      expand(parameter, impedance->stiffness, 1.0, "in [0, 1]");
    } else if (name == kImpedanceFilterParameter) {
      impedance->filter_enabled = parameter.as_bool();
    } else if (name == kImpedanceCutoffParameter) {
      scalar(parameter, impedance->cutoff_freq);
    } else if (name == kWorkspaceClampParameter) {
      const auto parsed = parse_enum(parameter.as_string(), kWorkspaceClamps);
      if (!parsed) {
        result.successful = false;
        result.reason = name + " must be one of " + enum_names(kWorkspaceClamps);
      } else {
        workspace_clamp = *parsed;
      }
    }
    if (!result.successful) return result;
  }

  // Sizes never change, so write()'s copy of the staging keeps its storage
  std::lock_guard<std::mutex> lock(tuning_mutex_);
  staged_max_effort_ = max_effort;
  staged_joint_position_ = position;
  staged_joint_impedance_ = impedance;
  staged_workspace_clamp_ = workspace_clamp;
  tuning_dirty_ = true;
  return result;
}

void AidinHand2SystemInterface::apply_tuning_parameters()
{
  {
    std::lock_guard<std::mutex> lock(tuning_mutex_);
    if (!tuning_dirty_ || !staged_joint_impedance_ || !applied_joint_impedance_) return;
    std::copy(staged_max_effort_.begin(), staged_max_effort_.end(), applied_max_effort_.begin());
    applied_joint_position_ = staged_joint_position_;
    std::copy(staged_joint_impedance_->stiffness.begin(), staged_joint_impedance_->stiffness.end(),
              applied_joint_impedance_->stiffness.begin());
    applied_joint_impedance_->filter_enabled = staged_joint_impedance_->filter_enabled;
    applied_joint_impedance_->cutoff_freq = staged_joint_impedance_->cutoff_freq;
    applied_workspace_clamp_ = staged_workspace_clamp_;
    tuning_dirty_ = false;
  }

  // A refused value, which the SDK logs, is tried again next cycle
  const bool applied = hand_->set_max_effort(applied_max_effort_) &&
                       hand_->set_controller_config(applied_joint_position_) &&
                       hand_->set_controller_config(*applied_joint_impedance_) &&
                       hand_->set_workspace_clamp(applied_workspace_clamp_);
  if (!applied) {
    std::lock_guard<std::mutex> lock(tuning_mutex_);
    tuning_dirty_ = true;
    return;
  }
  read_controller_config();
}

void AidinHand2SystemInterface::read_controller_config()
{
  // Called only when the settings change, the getters allocate
  try {
    const std::vector<double> max_effort = hand_->get_max_effort();
    const ah2::JointPositionConfig position = hand_->get_joint_position_config();
    const ah2::JointImpedanceConfig impedance = hand_->get_joint_impedance_config();
    std::copy_n(max_effort.begin(), std::min(max_effort.size(), config_max_effort_.size()),
                config_max_effort_.begin());
    config_joint_position_ = {position.filter_enabled ? 1.0 : 0.0, position.cutoff_freq,
                              position.deadband};
    std::copy_n(impedance.stiffness.begin(),
                std::min(impedance.stiffness.size(), config_stiffness_.size()),
                config_stiffness_.begin());
    config_joint_impedance_ = {impedance.filter_enabled ? 1.0 : 0.0, impedance.cutoff_freq};
    config_workspace_clamp_ = static_cast<double>(hand_->get_workspace_clamp());
  } catch (const ah2::Exception & exception) {
    RCLCPP_WARN(logger(), "%s", exception.what());
  }
}

// ------------------------- Command write [CM thread] ------------------------

void AidinHand2SystemInterface::clear_mode_command()
{
  const double unset = std::numeric_limits<double>::quiet_NaN();
  const auto blank = [unset](std::vector<double> & storage) {
    std::fill(storage.begin(), storage.end(), unset);
  };
  switch (command_mode_) {
    case ah2::CommandMode::ActuatorPosition:
      blank(actuator_position_target_count_);
      break;
    case ah2::CommandMode::ActuatorEffort:
      blank(actuator_effort_target_pct_);
      break;
    case ah2::CommandMode::JointPosition:
      blank(joint_position_target_rad_);
      break;
    case ah2::CommandMode::JointImpedance:
      blank(joint_impedance_target_rad_);
      break;
    case ah2::CommandMode::Idle:
      break;
  }
}

bool AidinHand2SystemInterface::fill_command(
  const std::vector<double> & storage, const std::vector<double> & previous,
  std::vector<double> & target)
{
  bool complete = true;
  for (std::size_t i = 0; i < target.size(); ++i) {
    const double value = i < storage.size() ? storage[i] : std::numeric_limits<double>::quiet_NaN();
    target[i] = (std::isnan(value) && i < previous.size()) ? previous[i] : value;
    if (std::isnan(target[i])) complete = false;
  }
  return complete;
}

void AidinHand2SystemInterface::warn_incomplete_command()
{
  // An axis is NaN with no previous command to fill it, never once claimed
  // At most once a second
  const auto now = std::chrono::steady_clock::now();
  if (incomplete_command_warned_ && now - *incomplete_command_warned_ < std::chrono::seconds(1)) {
    return;
  }
  incomplete_command_warned_ = now;
  RCLCPP_WARN(logger(), "command skipped: some axes have never been commanded");
}

// --------------------------------- Helpers ----------------------------------

rclcpp::Logger AidinHand2SystemInterface::logger() const
{
  return rclcpp::get_logger(info_.name.empty() ? "aidin_hand2_hardware" : info_.name);
}

std::vector<std::string> AidinHand2SystemInterface::mode_command_interfaces(
  ah2::CommandMode mode, bool include_lock) const
{
  std::vector<std::string> names;
  if (mode == ah2::CommandMode::Idle) return names;
  if (include_lock) names.push_back(hand_side_name_ + "_hand_control/command_lock");
  const std::string component = command_component(hand_side_name_, mode) + "/";
  if (mode == ah2::CommandMode::JointPosition ||
      mode == ah2::CommandMode::JointImpedance)
  {
    for (const std::string & joint : active_joint_names_) {
      names.push_back(component + "target_position_rad." + joint);
    }
  }
  if (mode == ah2::CommandMode::ActuatorPosition) {
    for (const std::string & actuator : actuator_names_) {
      names.push_back(component + "target_position_cnt." + actuator);
    }
  } else if (mode == ah2::CommandMode::ActuatorEffort) {
    for (const std::string & actuator : actuator_names_) {
      names.push_back(component + "target_effort_pct." + actuator);
    }
  }
  return names;
}

std::vector<std::string> AidinHand2SystemInterface::all_command_interfaces() const
{
  std::vector<std::string> names{hand_side_name_ + "_hand_control/command_lock"};
  for (const auto mode : {
      ah2::CommandMode::JointPosition, ah2::CommandMode::JointImpedance,
      ah2::CommandMode::ActuatorPosition, ah2::CommandMode::ActuatorEffort})
  {
    const auto mode_names = mode_command_interfaces(mode, false);
    names.insert(names.end(), mode_names.begin(), mode_names.end());
  }
  return names;
}

std::optional<ah2::CommandMode> AidinHand2SystemInterface::exact_mode_for_interfaces(
  const std::set<std::string> & claimed) const
{
  if (claimed.empty()) return ah2::CommandMode::Idle;
  for (const auto mode : {
      ah2::CommandMode::JointPosition, ah2::CommandMode::JointImpedance,
      ah2::CommandMode::ActuatorPosition, ah2::CommandMode::ActuatorEffort})
  {
    const auto names = mode_command_interfaces(mode);
    if (claimed == std::set<std::string>(names.begin(), names.end())) return mode;
  }
  return std::nullopt;
}

namespace
{

template <typename Enum, std::size_t N>
std::optional<Enum> parse_enum(const std::string & text, const std::array<Enum, N> & values)
{
  for (const Enum value : values) {
    if (text == ah2::to_string(value)) return value;
  }
  return std::nullopt;
}

template <typename Enum, std::size_t N>
std::string enum_names(const std::array<Enum, N> & values)
{
  std::string names;
  for (const Enum value : values) {
    if (!names.empty()) names += ", ";
    names += ah2::to_string(value);
  }
  return names;
}

std::string command_component(const std::string & side, ah2::CommandMode mode)
{
  switch (mode) {
    case ah2::CommandMode::JointPosition: return side + "_joint_position_command";
    case ah2::CommandMode::JointImpedance: return side + "_joint_impedance_command";
    case ah2::CommandMode::ActuatorPosition: return side + "_actuator_position_command";
    case ah2::CommandMode::ActuatorEffort: return side + "_actuator_effort_command";
    case ah2::CommandMode::Idle: return {};
  }
  return {};
}

bool all_nan(const std::vector<double> & values)
{
  for (const double value : values) {
    if (!std::isnan(value)) return false;
  }
  return true;
}

// "aidin_hand2.left" -> left_hand_control, shared by every hand in the process like the SDK logger
std::mutex g_sdk_logger_mutex;
std::map<std::string, std::string> g_sdk_logger_names;

void register_sdk_logger(const std::string & side, const std::string & logger_name)
{
  std::lock_guard<std::mutex> lock(g_sdk_logger_mutex);
  g_sdk_logger_names["aidin_hand2." + side] = logger_name;
}

rclcpp::Logger sdk_logger_for(const std::string & sdk_logger)
{
  std::lock_guard<std::mutex> lock(g_sdk_logger_mutex);
  const auto found = g_sdk_logger_names.find(sdk_logger);
  return rclcpp::get_logger(found == g_sdk_logger_names.end() ? "aidin_hand2" : found->second);
}

}  // namespace

}  // namespace aidin_hand2_hardware

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  aidin_hand2_hardware::AidinHand2SystemInterface, hardware_interface::SystemInterface)
