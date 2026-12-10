// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "hardware_interface/handle.hpp"
#include "hardware_interface/hardware_info.hpp"
#include "hardware_interface/system_interface.hpp"
#include "hardware_interface/types/hardware_interface_return_values.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "rclcpp_lifecycle/state.hpp"
#include "rclcpp_lifecycle/node_interfaces/lifecycle_node_interface.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"
#include "std_srvs/srv/trigger.hpp"
#include "aidin_hand2_msgs/action/home.hpp"
#include "aidin_hand2_msgs/srv/get_tactile_bias.hpp"

#include <aidin_hand2/aidin_hand2.hpp>

namespace aidin_hand2_hardware
{

namespace ah2 = aidin_hand2;

using CallbackReturn =
  rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

// ros2_control SystemInterface over the AIDIN Hand Gen2 SDK
// The SDK owns the protocol, the kinematics and the RT loop, this copies snapshots
// and assembles commands
//
// Lifecycle
//   on_configure   create + connect
//   on_activate    run
//   on_deactivate  stop
//   on_cleanup     disconnect + destroy
//
// run, stop and clear_fault are also services on this component's own node, and home an action
// Interface names and sizes come from the hand model's description with the side prefix,
// the URDF is never parsed
class AidinHand2SystemInterface : public hardware_interface::SystemInterface
{
public:
  // ------------------------------ Construction ------------------------------

  ~AidinHand2SystemInterface() override;

  // ------------------------------- Lifecycle --------------------------------

  CallbackReturn on_init(const hardware_interface::HardwareInfo & info) override;
  CallbackReturn on_configure(const rclcpp_lifecycle::State & previous_state) override;
  CallbackReturn on_activate(const rclcpp_lifecycle::State & previous_state) override;
  CallbackReturn on_deactivate(const rclcpp_lifecycle::State & previous_state) override;
  CallbackReturn on_cleanup(const rclcpp_lifecycle::State & previous_state) override;
  CallbackReturn on_shutdown(const rclcpp_lifecycle::State & previous_state) override;

  // ---------------------------- Interface export ----------------------------

  std::vector<hardware_interface::StateInterface> export_state_interfaces() override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;

  // ------------------------------ Command mode ------------------------------

  // The claimed command interface set decides the mode
  hardware_interface::return_type prepare_command_mode_switch(
    const std::vector<std::string> & start_interfaces,
    const std::vector<std::string> & stop_interfaces) override;
  hardware_interface::return_type perform_command_mode_switch(
    const std::vector<std::string> & start_interfaces,
    const std::vector<std::string> & stop_interfaces) override;

  // ------------------------------ Control loop ------------------------------

  // Copy the SDK snapshot into the state storage
  hardware_interface::return_type read(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

  // Apply staged tuning, then hand the active mode command to the SDK
  hardware_interface::return_type write(
    const rclcpp::Time & time, const rclcpp::Duration & period) override;

private:
  using HomeAction = aidin_hand2_msgs::action::Home;
  using HomeGoalHandle = rclcpp_action::ServerGoalHandle<HomeAction>;

  // =============================== Functions ================================

  // ------------------------------ Service node ------------------------------

  // Services, the home action and the executor between configure and cleanup, the node itself stays
  void start_service_node();
  void stop_service_node();

  // ---------------------- Hand action [service thread] ----------------------

  // Run synchronously on the service callback thread, apart from the read and write loop
  // A failure message goes back in the service response
  bool exec_run(std::string & failure_message);
  bool exec_stop(std::string & failure_message);
  bool exec_clear_fault(std::string & failure_message);
  bool exec_get_tactile_bias(ah2::TactileState & bias, std::string & failure_message);

  // The failure of a call a stop cut short, worded like an SDK one: "[left] cannot run hand: ..."
  std::string interrupted_message(const std::string & action) const;

  // ----------------------- Home action [home thread] ------------------------

  // One goal at a time, homing is stopped by ~/stop and never by a cancel
  void execute_home(const std::shared_ptr<HomeGoalHandle> & goal_handle);

  // ---------------------------- Tuning parameter ----------------------------

  // Declare max_effort and the SDK controller configs on the service node and stage them
  // False, with the reason logged, when a value from controllers.yaml is refused
  bool declare_tuning_parameters();

  // Validate and stage [service thread]
  rcl_interfaces::msg::SetParametersResult on_set_tuning_parameters(
    const std::vector<rclcpp::Parameter> & parameters);

  // Push a dirty staging to the SDK [CM thread]
  void apply_tuning_parameters();

  // Copy the settings the SDK holds into the controller_config state interfaces [CM thread]
  void read_controller_config();

  // ----------------------- Command write [CM thread] ------------------------

  // Blank the command storage of the current mode, NaN meaning no command
  void clear_mode_command();

  // Fill target from the command storage, a NaN axis from the previous target
  // False when an axis has no value from either
  static bool fill_command(
    const std::vector<double> & storage, const std::vector<double> & previous,
    std::vector<double> & target);

  void warn_incomplete_command();

  // -------------------------------- Helpers ---------------------------------

  rclcpp::Logger logger() const;

  // Every command interface one mode needs, the lock included unless include_lock is false
  std::vector<std::string> mode_command_interfaces(ah2::CommandMode mode, bool include_lock = true) const;

  // Every command interface this component exports
  std::vector<std::string> all_command_interfaces() const;

  // The mode whose complete set the claim matches, Idle when empty and nullopt on a partial claim
  std::optional<ah2::CommandMode> exact_mode_for_interfaces(const std::set<std::string> & claimed) const;

  // =============================== Variables ================================

  // -------------------- Config [all threads, read only] ---------------------

  // Parsed in on_init from the URDF hardware parameters

  // "left" or "right"
  std::string hand_side_name_;

  // "<side>_", prepended to every interface name
  std::string prefix_;

  std::string can_interface_;
  ah2::HandSide hand_side_{ah2::HandSide::Left};
  ah2::HandModel hand_model_{ah2::HandModel::Gen2};
  bool auto_home_{true};

  // Defaults below match HandConfig

  // CPU to pin the RT loop to, -1 for none
  int rt_cpu_affinity_{-1};

  // Actuator indices left unpowered
  std::vector<int> disabled_actuators_{};

  ah2::ConnectionMode connection_mode_{ah2::ConnectionMode::TactileIncluded};
  ah2::SafetyPolicy actuator_safety_policy_{ah2::SafetyPolicy::Safe};
  ah2::SafetyPolicy tactile_safety_policy_{ah2::SafetyPolicy::LooseSafe};

  // The model's names and sizes, which size every vector below
  const ah2::HandDescription * description_{nullptr};

  // Interface base names, without prefix_
  std::vector<std::string> actuator_names_;
  std::vector<std::string> joint_names_;
  std::vector<std::string> active_joint_names_;

  // -------------------- SDK session [CM, service thread] --------------------

  ah2::HandManager manager_;
  std::optional<ah2::Hand> hand_;

  // -------------------- Single thread: plain [CM thread] --------------------

  // Backing memory of the exported state interfaces, refilled by read()
  // Sized in on_init and never resized, the exported pointers stay valid

  ah2::HandState state_{};
  ah2::Diagnostics diagnostics_{};
  std::vector<double> joint_position_rad_;
  std::vector<double> joint_velocity_rad_s_;

  // Exported for the active joints only, a passive joint has no effort
  std::vector<double> joint_effort_nm_;

  // The SDK carries these as integers, while a state interface is always a double
  std::vector<double> actuator_position_count_;
  std::vector<double> actuator_velocity_rpm_;
  std::vector<double> actuator_current_ma_;

  // Every taxel in tactile_areas order
  std::vector<double> tactile_;

  // alert, lifecycle, homing_state, error_code, rejected_command_count,
  // cycles, deadline_misses, period_ms, compute_ms
  std::array<double, 9> hand_diagnostics_{};
  std::vector<double> actuator_enabled_;
  std::vector<double> actuator_issue_;
  std::vector<double> actuator_error_code_;
  std::vector<double> receive_status_;
  std::vector<double> receive_interval_ms_;
  std::vector<double> transmit_status_;
  std::vector<double> transmit_interval_ms_;

  // Command echo, CommandedState split by unit
  double commanded_mode_{};
  double commanded_setpoint_mode_{};
  double commanded_source_{};
  std::vector<double> commanded_target_rad_;
  std::vector<double> commanded_target_position_count_;
  std::vector<double> commanded_target_effort_pct_;
  std::vector<double> commanded_setpoint_position_count_;
  std::vector<double> commanded_setpoint_effort_pct_;

  // HandState.timestamp split in two, a double cannot hold the whole ns count
  double observed_stamp_sec_{};
  double observed_stamp_nanosec_{};

  // Max effort, controller configs and workspace clamp the SDK holds, filter_enabled as 0 or 1
  std::vector<double> config_max_effort_;
  std::array<double, 3> config_joint_position_{};   // filter_enabled, cutoff_freq, deadband
  std::vector<double> config_stiffness_;
  std::array<double, 2> config_joint_impedance_{};  // filter_enabled, cutoff_freq
  double config_workspace_clamp_{};                 // WorkspaceClamp ordinal

  // Backing memory of the exported command interfaces, written by the controllers

  // Claim-only, no controller reads or writes the value
  double command_lock_{};

  std::vector<double> joint_position_target_rad_;
  std::vector<double> joint_impedance_target_rad_;
  std::vector<double> actuator_position_target_count_;
  std::vector<double> actuator_effort_target_pct_;

  // Commands write() sends, made in on_init so write() does not allocate
  std::optional<ah2::JointPositionCommand> joint_position_command_;
  std::optional<ah2::JointImpedanceCommand> joint_impedance_command_;
  std::optional<ah2::ActuatorPositionCommand> actuator_position_command_;
  std::optional<ah2::ActuatorEffortCommand> actuator_effort_command_;

  // Mode in effect and the one prepare_command_mode_switch validated
  ah2::CommandMode command_mode_{ah2::CommandMode::Idle};
  ah2::CommandMode pending_mode_{ah2::CommandMode::Idle};
  std::set<std::string> active_command_interfaces_;
  std::set<std::string> pending_command_interfaces_;
  bool pending_mode_switch_valid_{false};

  // Raised when a switch enters a position mode, write() then holds the pose until a target comes
  bool hold_on_entry_{false};

  // Last incomplete command warning, kept per hand where RCLCPP_WARN_THROTTLE shares one time
  std::optional<std::chrono::steady_clock::time_point> incomplete_command_warned_;

  // The previous cycle's read() failure, so a failure repeated every cycle logs once
  std::string read_failure_;

  // -------------- Cross thread: atomic [CM <-> service thread] --------------

  // False after stop, which keeps write() from sending commands
  std::atomic<bool> started_{false};

  // Counts the stops this component asked the SDK for. run(), home() and clear_fault() return
  // without an exception when a stop cuts them short, so a caller compares the count before and
  // after its call to tell whether one did
  std::atomic<std::uint64_t> stop_requests_{0};

  // ----------- Cross thread: mutex [service thread -> CM thread] ------------

  // The parameter callback validates and stages, write() applies a dirty staging
  // Every staged value is sized in on_configure, so the copy in write() does not allocate

  std::mutex tuning_mutex_;
  std::vector<double> staged_max_effort_;
  ah2::JointPositionConfig staged_joint_position_{};
  std::optional<ah2::JointImpedanceConfig> staged_joint_impedance_;
  ah2::WorkspaceClamp staged_workspace_clamp_{ah2::WorkspaceClamp::Nearest};
  bool tuning_dirty_{false};

  // write()'s copies of the staging, applied outside the lock
  std::vector<double> applied_max_effort_;
  ah2::JointPositionConfig applied_joint_position_{};
  std::optional<ah2::JointImpedanceConfig> applied_joint_impedance_;
  ah2::WorkspaceClamp applied_workspace_clamp_{ah2::WorkspaceClamp::Nearest};

  // --------------------- Service node [service thread] ----------------------

  // This component's own node, exposing ~/run, ~/stop, ~/clear_fault, ~/set_tactile_bias,
  // ~/reset_tactile_bias, ~/get_tactile_bias and the ~/home action
  // Made in on_init and kept, so its logger, which also carries this hand's SDK lines, reaches /rosout

  rclcpp::Node::SharedPtr service_node_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr run_service_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr stop_service_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr clear_fault_service_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr set_tactile_bias_service_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr reset_tactile_bias_service_;
  rclcpp::Service<aidin_hand2_msgs::srv::GetTactileBias>::SharedPtr get_tactile_bias_service_;
  rclcpp_action::Server<HomeAction>::SharedPtr home_server_;

  // ~/stop has a group of its own, so it is served while homing or another call runs
  rclcpp::CallbackGroup::SharedPtr stop_group_;
  rclcpp::CallbackGroup::SharedPtr control_group_;

  // One homing at a time, run on home_thread_ so the executor keeps serving
  std::atomic<bool> homing_active_{false};
  std::thread home_thread_;

  rclcpp::node_interfaces::OnSetParametersCallbackHandle::SharedPtr tuning_callback_;
  std::unique_ptr<rclcpp::executors::MultiThreadedExecutor> service_executor_;
  std::thread service_spin_thread_;
};

}  // namespace aidin_hand2_hardware
