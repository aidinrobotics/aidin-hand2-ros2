# Changelog

All notable changes to the AIDIN Hand Gen2 ROS 2 wrapper are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/), and this
project adheres to [Semantic Versioning](https://semver.org/).

## [Unreleased]

## [1.0.1] - 2026-12-17

### Notable changes

- Description
  - A fingertip link, such as `right_index_fingertip_link`, is added.
  - The link origins of the long fingers are the same from finger to finger.

### Added

- **A fingertip link is added, such as `right_index_fingertip_link`.**

### Fixed

- **The link origins of the long fingers differed slightly from finger to finger.** Some links
  and tactile pads were drawn a few degrees tilted. Joint values and limits are unchanged.

## [1.0.0] - 2026-12-11

The wrapper moves to the SDK 1.0 API and adds the web dashboard. Requires SDK 1.0.x, and every
package has to be rebuilt.

### Notable changes

- Build
  - SDK 1.0 is required. `sudo ./sdk/install.sh` installs the prebuilt SDK 1.0 in `/usr/local`, or
    build SDK 1.0 from source. Rebuild every package.
  - `aidin_hand2.repos` is removed. Install the SDK with `sdk/install.sh` instead of `vcs import`.
- Hand model
  - The `hand_model` parameter is added to the hardware, the controllers and the broadcasters, with
    the `left_hand_model` and `right_hand_model` launch arguments. It defaults to `gen2`.
- Connection and safety
  - The `connection_mode` launch argument is added. Under a `tactile_safety_policy` of `safe` or
    `strict_safe` the hardware waits for the tactile frames, so set `tactile_excluded` for a hand
    without tactile sensors.
  - The `actuator_safety_policy` and `tactile_safety_policy` launch arguments are added. Under the
    default `safe` of `actuator_safety_policy`, an actuator error that does not clear stops a
    running hand. `tactile_safety_policy` defaults to `loose_safe`.
  - A second program commanding the same hand faults it with E307. Run one program per hand.
  - The `auto_reconnect`, `auto_reconnect_timeout_ms` and `auto_reconnect_home` launch arguments
    and hardware parameters are removed.
- Services
  - `~/home` is an action of type `aidin_hand2_msgs/action/Home`. Send it with
    `ros2 action send_goal` instead of `ros2 service call`. The released GUI calls it as a service
    and cannot drive this version.
  - `~/reconnect` is replaced by `~/clear_fault`. Home again after it.
  - The `Stopped` lifecycle is removed. `~/stop` returns the hand to `Connected`.
  - The `~/get_tactile_bias` service is added.
- Control
  - The `control_rate` and `max_effort` hardware parameters and xacro arguments are removed. Set
    the `max_effort` parameter in `controllers.yaml` instead.
  - The `joint_position_controller.*` and `joint_impedance_controller.*` parameters are renamed
    `joint_position.*` and `joint_impedance.*`.
  - The `joint_impedance.stiffness` parameter holds a value from 0 to 1 per active joint, and
    `joint_impedance.damping` is removed.
  - The `workspace_clamp` parameter is added.
  - The `max_effort` parameter accepts values from 0 to 2000 only.
  - Encoder count 0 is the hard stop. Add 1000 to stored actuator position targets.
  - The `controllers_file` launch argument is added. It loads a copy of `controllers.yaml` in place
    of the installed one.
  - `aidin_hand2_controllers.launch.py` no longer spawns `joint_state_broadcaster`. Spawn it in your
    own launch.
  - `controllers_mock.yaml` declares the joint position and joint impedance command controllers
    only.
  - The `read_tactile` parameter of the user controller skeletons is removed.
- State
  - `HandState` groups its fields into `actuators`, `joints` and `commanded`, and holds one tactile
    array per area with the palm as one area.
  - `CommandState` is renamed `CommandedState`, with the fields `command_mode`, `target`,
    `setpoint_mode`, `setpoint` and `source`. `max_effort_pct` is removed; read the max effort from
    `~/controller_config`.
  - `HandDiagnostics` is replaced by `Diagnostics` on the same topic, with numeric `lifecycle` and
    `homing_state` and the health of each actuator, frame and the control loop.
  - The state interfaces of the actuators, tactile, diagnostics and command echo follow the
    message names, such as `position_count` and `tactile_0`.
  - The joints export `velocity` and `effort` state interfaces, and `/joint_states` carries them.
  - The `ControllerConfigBroadcaster` broadcaster is added. It publishes the settings in effect on
    the `~/controller_config` topic.
  - `/dynamic_joint_states` is turned off in the bringup and mock configurations.
- Errors and log
  - Error messages take the SDK 1.0 form, such as `[left] [E305] cannot connect hand: ...`, and
    the hardware logs them when configure, activate or deactivate fails.
  - The SDK writes a log file for every run under `~/.aidin_hand/log`.
  - The SDK lines of each hand go to that hand's logger, such as `left_hand_control`, and reach
    `/rosout`.
  - The `log_level` launch argument is added.
  - A tuning value in `controllers.yaml` that `ros2 param set` would refuse fails the configure of
    the hardware.
- Dashboard
  - The `aidin_hand2_dashboard` package is added. The bringup launch starts it at
    `http://127.0.0.1:48762` by default, and `dashboard:=false` turns it off.

### Added

- **The `aidin_hand2_dashboard` package provides a browser dashboard.** The bringup launch starts
  it at `http://127.0.0.1:48762`, `dashboard:=false` turns it off, and `dashboard_address` and
  `dashboard_port` change where it listens. It shows the diagnostics of both hands, runs, stops
  and homes them, clears a fault, switches the controllers, changes the parameters and moves the
  hand to the Zero and V check poses. With your own launch file, run
  `ros2 launch aidin_hand2_dashboard dashboard.launch.py` in another terminal.

- **The documentation is available in English in `docs/en`.** Each chapter of `docs/ko` has an
  English chapter of the same name, and the English READMEs link to them.

- **The documentation has a command reference.** `docs/*/19_command_reference.md` collects the
  commands for running, checking the state, publishing commands and changing the settings, for the
  left and the right hand, with a link to the section that explains each one.

- **`scripts/setup_realtime.sh` sets up the real-time permission.** Run `sudo scripts/setup_realtime.sh`
  once, log in again, and check with `scripts/setup_realtime.sh --check`. Without the permission the
  control and communication loop runs at normal priority.

- **The `sdk` folder carries the prebuilt SDK 1.0 for x86_64 and aarch64, and `sdk/install.sh`
  installs it in `/usr/local`.** Run `sudo ./sdk/install.sh` from the repository once in place of
  building the SDK. It runs `ldconfig` and keeps a newer SDK unless given `--force`. If an SDK is
  also in `~/.local`, remove it and the `LD_LIBRARY_PATH` and `CMAKE_PREFIX_PATH` lines added for
  it, so that the one in `/usr/local` is used.

- **The hardware, the controllers and the broadcasters take a `hand_model` parameter, `gen2` or
  `gen2b`.** The `left_hand_model` and `right_hand_model` launch arguments, the `hand_bringup.yaml`
  keys of the same names and the `hand_model` argument of the ros2_control xacro macro pass it to
  the hardware, and `controllers.yaml` sets it for each controller. A missing value means `gen2`.
  Set `gen2b` for a Gen2B hand; the model is given with the hand.

- **`aidin_hand2.launch.py` takes `connection_mode`, `actuator_safety_policy` and
  `tactile_safety_policy` for both hands.** `connection_mode` takes `tactile_included`, the default,
  or `tactile_excluded`, which ignores the tactile frames. The two policies take `loose_safe`,
  `safe` or `strict_safe`, and default to `safe` for `actuator_safety_policy` and `loose_safe` for
  `tactile_safety_policy`. A `tactile_safety_policy` of `safe` or `strict_safe` makes the hardware
  wait for the tactile frames when it connects and `~/run` and `~/home` refuse to start while they
  are lost. `hand_bringup.yaml` and the xacro macro have the same keys.

- **The hardware node has a `workspace_clamp` parameter, `nearest` or `preserve_flexion`.** It
  chooses how a joint target outside the workspace is pulled in, and `ros2 param set` changes it
  while the hand runs. `controllers.yaml` sets `nearest`.

- **`/joint_states` carries the joint velocity and effort.** Every joint exports a `velocity` state
  interface and every active joint an `effort` interface. The effort is estimated from the motor
  current without transmission losses or friction, so it can differ from the actual joint torque.
  A passive joint has no effort interface, and joint_state_broadcaster writes NaN for it.
  `HandState` carries the same values in `joints.velocity_rad_s` and `joints.effort_nm`.

- **`ControllerConfigBroadcaster` publishes the settings in effect on `~/controller_config`.** It
  sends the max effort, the joint position and joint impedance settings and the workspace clamp as
  soon as they change and again every second. The bringup launch spawns one per hand, and a user
  controller reads the same values from the `<side>_controller_config` state interfaces.

- **The mock exports the tactile state interfaces, all 0.** A user controller that reads tactile
  activates with the mock as it does with the robot hand.

- **The hardware node offers `~/get_tactile_bias`.** It returns the values `~/set_tactile_bias`
  took as zero, in the tactile layout of `HandState`, through the new
  `aidin_hand2_msgs/srv/GetTactileBias`.

- **The SDK writes a log file for every run under `~/.aidin_hand/log`.** Attach the file of the run
  when reporting a fault. It holds the lines of both hands, including the diagnostics at the moment
  a hand faulted.

- **`aidin_hand2.launch.py` takes `log_level`.** It sets the log level of `ros2_control_node`, `info`
  by default, and `left_hand_control:=debug` raises one hand alone. `hand_bringup.yaml` has the
  same key.

- **`aidin_hand2.launch.py` takes `controllers_file`.** It is the path of the controller parameter
  YAML, and an empty value keeps the installed `controllers.yaml`. Copy `controllers.yaml`, change
  the copy and pass its path, on the command line or as the key of the same name in the config
  file.

### Changed

- **Breaking: requires SDK 1.0.x.** `find_package(aidin_hand2 1.0 REQUIRED)` fails at configure time
  against 0.8. Install SDK 1.0, then rebuild every package.

- **Breaking: `~/home` is an action of type `aidin_hand2_msgs/action/Home`.** Send a goal with
  `ros2 action send_goal /left_hand_control/home aidin_hand2_msgs/action/Home "{}"`. The result
  carries the SDK error message and error code on failure, and `~/stop` stops homing in progress.
  The released GUI calls `~/home` as a service and cannot drive this version.

- **Breaking: `~/clear_fault` replaces `~/reconnect`.** It leaves `Faulted` and returns the hand to
  `Connected`, after which the hand needs homing again. In `Connected` it clears the actuator
  errors and keeps the homing.

- **Breaking: the `Stopped` lifecycle is removed.** `~/stop` and a failed `~/run` or `~/home` return
  the hand to `Connected`, and `~/run` starts it again.

- **Breaking: an actuator error stops a running hand under the default `safe` policy.** The hand
  faults when an actuator error does not clear in time or repeats too often, and `~/run` and
  `~/home` refuse to start on a silent actuator or an actuator error. Set
  `actuator_safety_policy:=loose_safe` to keep the earlier behavior. Homing needs every actuator
  outside `disabled_actuators` to enable, so list a dead actuator there.

- **Breaking: a second program commanding the same hand faults it with E307.** `~/run` and `~/home`
  refuse to start while another master sends commands on the same CAN interface. Run one program
  per hand.

- **Breaking: `HandState` groups its fields.** `actuators` holds `position_count`, `velocity_rpm`
  and `current_ma`, `joints` holds `position_rad`, `velocity_rad_s` and `effort_nm`, and `commanded`
  replaces `command_state`. The tactile arrays are sized by the hand model, one per area,
  `tactile_palm` holding the whole palm. `hand_side` is removed, since the topic names the hand.
  Rebuild every `HandState` subscriber and read the new fields.

- **Breaking: `CommandState` is renamed `CommandedState` and holds the command in `target` and the
  setpoint in `setpoint`.** `command_mode` sets the unit of `target`: rad per active joint for joint
  position and joint impedance, encoder count or 0.1% of rated current per actuator for actuator
  position and actuator effort. `setpoint_mode` sets that of `setpoint` the same way. `source` takes
  `SOURCE_NONE` (0), `SOURCE_COMMAND` (1) or `SOURCE_INTERNAL` (2), and only `SOURCE_COMMAND` means
  the command was applied.

- **Breaking: `Diagnostics` replaces `HandDiagnostics` on `~/hand_diagnostics`.** `lifecycle` and
  `homing_state` are numbers with `LIFECYCLE_*` and `HOMING_*` constants. `error_code` holds the
  cause of `Faulted`, `actuator_health` the `issue` and `actuator_error_code` of each actuator,
  `comms_health` the status of each frame and `loop_health` the control loop counters.
  `rejected_command_count` replaces `nan_command_count` and also counts out-of-range targets.
  Rebuild every subscriber.

- **Breaking: the state interfaces follow the message names.** The actuators export
  `position_count` in place of `position_cnt`. Each tactile area is one sensor with cells from
  `tactile_0`, and the palm is the single `<side>_palm_sensor`. The diagnostics and command echo
  interfaces take the field names of `Diagnostics` and `CommandedState`. Update the interface names
  a user controller claims.

- **Breaking: the tuning parameters are `joint_position.*` and `joint_impedance.*`.** They replace
  `joint_position_controller.*` and `joint_impedance_controller.*` in the `left_hand_control` and
  `right_hand_control` blocks of your controller configuration.

- **Breaking: `joint_impedance.stiffness` takes a value from 0 to 1 per active joint.** It holds 1
  or 16 values in the order thumb_joint0 to baby_joint3, where 1 is the joint's hard stiffness and
  the SDK sets the damping to match. The default is 0.8, and a value above 1 is rejected. The new
  `joint_impedance.filter_enabled` and `joint_impedance.cutoff_freq` parameters filter the target,
  on at 10 Hz by default. Replace stored stiffness values.

- **Breaking: `max_effort` rejects a value outside 0 to 2000.** `ros2 param set` fails with
  `max_effort must be finite and in [0, 2000]`. A value above 2000 used to be accepted and clamped
  by the SDK, so the parameter showed a value that was not in effect.

- **Breaking: encoder count 0 is the hard stop.** `position_count` and the actuator position
  command read 1000 higher than with SDK 0.8 at the same pose, so add 1000 to stored actuator
  position targets. A target below 1000 is raised to 1000.

- **Breaking: a tuning value in `controllers.yaml` that `ros2 param set` would refuse fails the
  configure.** It used to be dropped without a word, leaving the SDK defaults in effect while the
  parameter showed the refused value. The hardware now logs `cannot configure hand:` with the
  reason and does not connect. Correct the value in your controller configuration.

- **Error messages take the SDK 1.0 form, and the hardware logs them.** A failed configure,
  activate or deactivate logs the SDK error on the hardware's logger, as in
  `[left] [E305] cannot connect hand: CAN interface 'can0' is down`. A failed service or action
  returns the same text, and the error code leads to its entry in the error message chapter of the
  documentation. A `~/run`, `~/home` or `~/clear_fault` that `~/stop` cuts short fails with
  `cannot <action>: interrupted by a stop request`, which carries no error code. Compare `success`,
  not the text.

- **joint_state_broadcaster no longer publishes `/dynamic_joint_states`.** `/joint_states`,
  `hand_state` and `hand_diagnostics` carry all of its values. Set
  `publish_dynamic_joint_states: true` in the `joint_state_broadcaster` block of `controllers.yaml`
  to bring it back.

- **After a communication fault the hand receives nothing, not even a stop.** A control loop
  failure still sends the stop.

- **`aidin_hand2_controllers.launch.py` brings its own controller types and parameters, and no
  longer spawns `joint_state_broadcaster`.** Including it in your robot launch is enough to run the
  hand controllers; your controller YAML needs no entry for them. Their parameters come from the new
  `controllers_file` argument, the bundled `controllers.yaml` by default. If your launch relied on it
  for `joint_state_broadcaster`, spawn `joint_state_broadcaster` yourself.

### Removed

- **Breaking: the `auto_reconnect`, `auto_reconnect_timeout_ms` and `auto_reconnect_home` launch
  arguments, `hand_bringup.yaml` keys and hardware parameters.** The SDK no longer reconnects on
  its own. Remove them from your launch and ros2_control macro calls, and call `~/clear_fault`
  after a fault.

- **Breaking: the `control_rate` hardware parameter and xacro argument.** The SDK runs its loop at
  a fixed 500 Hz. Remove `control_rate` from your ros2_control macro calls, which otherwise fail
  with `Invalid parameter "control_rate"`.

- **Breaking: the `max_effort` hardware parameter and xacro argument.** The `max_effort` node
  parameter is the one place for the effort cap, and the bringup launch already overrode the
  xacro value from `controllers.yaml`. Set the initial value in the `left_hand_control` or
  `right_hand_control` block of your controller configuration, and remove `max_effort` from your
  ros2_control macro calls, which otherwise fail with `Invalid parameter "max_effort"`. The mock
  holds the effort cap at 1000.

- **Breaking: `joint_impedance_controller.damping`.** The SDK sets the damping from the stiffness.
  Remove it from your controller configuration.

- **Breaking: `CommandState.max_effort_pct` and the `max_effort_pct` command echo interfaces.** The
  effort cap is a setting like the other hardware node parameters, so read it with
  `ros2 param get /<side>_hand_control max_effort` or from `~/controller_config`.

- **`aidin_hand2.repos`.** The SDK comes with this repository in the `sdk` folder, so there is
  nothing for `vcs import` to fetch. Install it with `sudo ./sdk/install.sh`.

- **The `read_tactile` parameter of the user controller skeletons.** The skeletons always read
  tactile. Remove `read_tactile` from your skeleton parameter files.

- **The actuator position and actuator effort command controllers in `controllers_mock.yaml`.**
  `aidin_hand2_mock.launch.py` cannot load them any more, so try those modes on the robot hand.

### Fixed

- **A position or impedance controller activated after `Idle` left the hand torque free.**
  `JointPositionController`, `JointImpedanceController` and `ActuatorPositionController` now hold
  the current pose until their first target arrives.

- **The SDK lines of each hand did not reach `/rosout`.** They went to the `aidin_hand2` logger,
  which Humble does not publish on `/rosout`. They now go to that hand's logger, such as
  `left_hand_control`.

## [0.8.1] - 2026-11-12

The wrong thumb joint1 `<origin>` pitch in the URDF is fixed. Only the description and the viewer
change, and the SDK pin stays at `v0.8.0`, so the SDK does not need a rebuild.

### Fixed

- **The wrong `thumb_joint1` `<origin>` pitch of 0.3155 rad (18.08°) is fixed to 0.248479 rad
  (14.24°).** At `thumb_joint1` = 0 the URDF thumb was 3.84° off the real hand. Joint values and
  limits are unchanged, while the thumb link poses in TF shift by that angle. The viewer uses the
  same value.

## [0.8.0] - 2026-10-07

The tactile arrays of `HandState` are `int32[]`, and the hardware node takes a tactile bias through
two services. Requires SDK 0.8.0, and every `HandState` subscriber has to be rebuilt.

### Added

- **The hardware node offers `~/set_tactile_bias` and `~/reset_tactile_bias`.** Telling contact
  apart meant recording the no-contact values and subtracting them in every subscriber. After
  `~/set_tactile_bias`, the tactile fields of `HandState` carry the difference from the values of
  that moment, negative included, and `~/reset_tactile_bias` brings the raw values back. Both are
  `std_srvs/Trigger`, need `Connected`, `Running` or `Stopped`, and answer as soon as the SDK
  accepts the request, which takes effect from its next cycle. The bias stays until it is reset,
  across `~/stop` and `~/reconnect`. No topic or service reports the bias in effect, so record when
  it was set if a bag has to be read later.

### Changed

- **Breaking: requires SDK 0.8.x.** `find_package(aidin_hand2 0.8 REQUIRED)` fails at configure
  time against 0.7, and `aidin_hand2.repos` pins `v0.8.0`. That release changes the tactile type
  and adds the bias, so both the struct layout and the soname move.

- **Breaking: the eight tactile arrays in `HandState` are `int32[]` instead of `uint16[]`.** The
  values are still the raw sensor readings. A reading is used as a difference from a
  baseline, and that difference has to go negative, but a Python subscriber that receives a
  `uint16[]` field as a numpy `uint16` array turns `100 - 200` into `65436` without an error. A
  snapshot grows by 286 bytes, from 1540 to 1826. Rebuild every subscriber, and read bags recorded
  before this change with the old message definition, since the message type no longer matches.
  The state interfaces are unchanged, because ros2_control carries every interface value as a
  `double`.

## [0.7.2] - 2026-10-06

The URDF joint limits follow the workspace the SDK clamps to after the hand's mechanical design
change, and `aidin_hand2.repos` pins SDK 0.7.1, which brings that clamp. Rebuild the SDK from the new pin
and run `sudo ldconfig`.

### Changed

- **The joint limits follow the workspace of the new mechanical design.** The SDK clamp was
  changed to the workspace measured after the mechanical design change, and every `<limit>`
  takes the range in the SDK's workspace limits document again. The viewer moves within the
  same ranges.
- **`aidin_hand2.repos` pins SDK `v0.7.1`.** The joint limits above follow its clamp, while 0.7.0
  still clamps to the old workspace, so a workspace that keeps 0.7.0 drives the hand through
  ranges the URDF does not state.

## [0.7.1] - 2026-09-29

`gui_bridge.launch.py` becomes the rosbridge for the GUI alone: it takes only the names the GUI
uses and listens on a port of its own, and the URDF joint limits are the SDK clamp bounds again.
Requires SDK 0.7.x as 0.7.0 did. A GUI profile that names port 9090 has to name 26351 or no port.

### Changed

- **`gui_bridge.launch.py` takes only the names the GUI uses.** The GUI's web_bridge,
  not the browser, now connects to this rosbridge. Any other name is refused with
  `No match found` in the rosbridge log, so a tool that used this rosbridge for other topics
  starts a rosbridge_server of its own. Service calls run in their own threads, so `~/run`,
  which waits up to 4 s for the drives, no longer holds the hand's state back.
  `address:=127.0.0.1` takes connections from this PC only.
- **`gui_bridge.launch.py` listens on port 26351 instead of 9090.** 9090 is rosbridge_server's own
  default, and Cockpit and Prometheus take it by default too, so gui_bridge could not start while
  one of them ran. 26351 also sits below the ports Linux hands out to outgoing connections
  (32768-60999). A GUI profile whose address ends in `:9090` has to end in `:26351` or name no
  port, since the GUI adds 26351 to an address without one. `port:=9090` brings the old port back.

### Fixed

- **The joint limits are the SDK clamp bounds again, not the CAD values.** Rebuilding the hands
  from the 260918 CAD revision gave every `<limit>` the range the CAD model allows, not the range
  the hand is driven through: `thumb_joint0` read 109.34° where the SDK clamps at 110°, and the
  long-finger `joint1` ±30° where it clamps at ±27.5°. A planner or slider that trusted the URDF
  asked for positions the SDK cut short, or never reached ones it allows. The active 16 follow
  `joint_clamp.cpp`, and each passive `joint4` is what the SDK's kinematics gives at the `joint3`
  bound.

## [0.7.0] - 2026-09-22

Each hand ships as a plain URDF that a tool without `package://` resolution can open, the model
xacro moves to `xacro/` to make room for it, the two palm tactile frames take the board numbering
the readings already use, and `HandState` carries its readings at the width the sensors and drives
send them. Requires SDK 0.7.x, and anything that subscribes to `HandState` has to be rebuilt: the
tactile and actuator arrays are integers now.

### Added

- **`urdf/aidin_hand2_left.urdf` and `urdf/aidin_hand2_right.urdf` carry one hand each as plain
  URDF.** Tools that do not resolve `package://` — MuJoCo, PyBullet, pinocchio, browser viewers —
  could not load this description at all: reaching a file they can open took a ROS 2 installation
  to run xacro, then a rewrite of all 78 mesh URIs. Each file is rooted at its
  `{side}_hand_base_link` and names its meshes relative to itself, so a tool opens it where it
  sits. Every finger's `joint4` follows its `joint3` through a four-bar linkage that URDF cannot
  state, so constrain that pair in your own tool.

### Changed

- **The model xacro moved from `urdf/` to `xacro/`.** `urdf/` now holds the plain URDF above, and
  keeping both kinds in one directory would have left two files per hand whose names differ only
  by extension. A robot that includes the hand updates two lines, and its
  `ros2_control/aidin_hand2.ros2_control.xacro` include stays as it is.

  ```xml
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_left.urdf.xacro"/>
  <xacro:include filename="$(find aidin_hand2_description)/xacro/aidin_hand2_right.urdf.xacro"/>
  ```

- **Breaking: the palm tactile links and joints carry the board number the readings use.**
  `{side}_palm_tactile_top_link` and `{side}_palm_tactile_bottom_link` become
  `{side}_palm1_tactile_link` and `{side}_palm2_tactile_link`, their joints follow, and the four
  meshes are renamed to match. The description was the only place that called the two boards top
  and bottom: every reading that comes off them is numbered — `tactile_palm1_upper`,
  `tactile_palm1_lower` and `tactile_palm2` in `HandState`, `palm1_upper_1..20`,
  `palm1_lower_1..20` and `palm2_1..18` on the `{side}_palm_sensor` component — so nothing tied
  the frame a contact was drawn in to the array it came from. The new names also match the
  `{side}_{finger}_tactile_link{2,3,4}` the fingers already use. Update any TF lookup, RViz
  display or SRDF that names these frames.

- **Breaking: requires SDK 0.7.x.** `find_package(aidin_hand2 0.7 REQUIRED)` fails at configure
  time against 0.6, and `aidin_hand2.repos` pins `v0.7.0`. That release narrows the observation
  fields in `HandState` and drops two joint arrays, so both the struct layout and the soname move.

- **Breaking: `HandState` carries its readings at the width the wire carries them.** The eight
  tactile arrays become `uint16[]`, `actuator_position` and `actuator_velocity` become `int32[]`,
  and `actuator_current` becomes `int16[]`. Nothing converts these values on the way, so the wider
  type carried no more information while it added 1082 bytes to every message: a snapshot is 1540
  bytes instead of 2622, and the hand publishes one on every broadcaster tick. `joint_position`
  stays `float64[]`, because forward kinematics computes it rather than reading it. Rebuild any
  subscriber and read the narrowed fields as integers. The state interfaces are unchanged, because
  ros2_control carries every interface value as a `double`.

## [0.6.0] - 2026-09-18

A command is a `sensor_msgs/JointState` on `~/cmd`, so anything standard can drive the hand and the
wrapper's joint order is no longer a contract. Both hands are rebuilt from the 260918 CAD revision
and carry the tactile pads as links. The wrapper is licensed under Apache-2.0 and requires SDK
0.6.x.

### Added

- **The documentation defines the ros2_control terms it uses and draws the lifecycle.** A reader
  met `active`, `hardware component` and `chained mode` for the first time in a Bringup check step,
  with no definition anywhere and one link to the ros2_control site. Both READMEs now carry a Terms
  table, Bringup says what a hardware component and a controller are before the first check, and
  the Lifecycle chapter carries a state diagram that puts the ROS services on the arrows, the
  ros2_control transitions beside them and the hardware component state inside each box. A table in
  that chapter separates the three values called `active`: the controller's, the hardware
  component's and the lifecycle the SDK reports.
- **Real-time kernel setup and CAN-FD setup are part of this repository's documentation.** They
  carry the same procedure as the SDK documents, so a reader who installs only the wrapper does
  not switch repositories. The last chapter of the CAN-FD document names the interface through the
  launch argument and the xacro macro instead of `HandConfig`.
- **The wrapper is licensed under the Apache License 2.0.** Every `package.xml` declared `TODO` as
  its license and the repository carried no license file, so nobody using this wrapper had terms to
  rely on and no ROS 2 tool could report one. `LICENSE` and `NOTICE` now sit at the root, the six
  packages declare `Apache-2.0`, and the C++ and launch sources carry an SPDX header. This is the
  license the SDK already uses, so linking the two raises no question.
- **Each hand carries 17 tactile links on fixed joints, three per finger and two on the palm.**
  The pads exist on the hardware but nothing in the description said where they were, so a reader
  had no frame to attach a reading to. They are `{side}_<finger>_tactile_link2` to `link4` and
  `{side}_palm_tactile_<top|bottom>_link`, and because the joints are fixed they add no actuator
  and no command interface. Read a pad's pose from TF.

### Changed

- **Breaking: requires SDK 0.6.x.** `find_package(aidin_hand2 0.6 REQUIRED)` fails at configure
  time against 0.5.x, because 0.x treats a minor bump as breaking. Install SDK 0.6.0 before
  building this release; `aidin_hand2.repos` pins it.
- **Breaking: both hands are rebuilt from the 260918 CAD revision and the meshes move.** The
  description held geometry from before the revision that added the tactile pads, so the palm mass
  was 32 g short and the finger roots sat 8.9 mm too low. Meshes are now
  `meshes/<side>_aidin_hand2/{visual,collision}/`, each file named after the link it draws, and the
  left hand has its own meshes instead of borrowing the right hand's through a negative scale.
  Anything referencing `meshes/{visual,collision}/*.STL` by path has to follow. Joint limits are
  the CAD values, which differ from the measured ones the previous release carried.
- **Breaking: the four command controllers take `sensor_msgs/JointState` on `~/cmd`.** A command
  used to be a bare `float64[16]` in a message of this repository, so nothing standard could
  publish it and the reader had to know the wrapper's joint order. The controllers now match
  `name` against the URDF names, `{side}_thumb_joint0` to `{side}_baby_joint3` for the joint
  controllers and `{side}_thumb_actuator0` to `{side}_baby_actuator3` for the actuator controllers,
  in any order. Joint position, joint impedance and actuator position read `position`, actuator
  effort reads `effort`, in rad, encoder count and 0.1 % of rated current as before. A name the
  controller does not own is ignored and a name left out is not commanded this cycle, so a
  `joint_state_publisher_gui` remapped to `~/cmd` drives the mock directly. The first message after
  activation still has to name all 16. An empty `name` with exactly 16 values is taken in the
  wrapper's joint order, as the old messages were. A message whose `name` differs in length from
  the field read or repeats a name is dropped with a warning and the controller stays active.
  Publish `sensor_msgs/msg/JointState` to `/{side}_<mode>_controller/cmd`.
- **The upper controller skeletons take a `~/cmd` `sensor_msgs/JointState` and read state through
  state interfaces.** They had no command input and subscribed to the `HandState` topic, which put a
  topic round trip inside the control loop and needed `aidin_hand2_msgs`. Each skeleton now
  subscribes its own `~/cmd` with the command controllers' name matching, claims the joint,
  actuator and, with the new `read_tactile` parameter, tactile state interfaces, copies them into
  member arrays every update, and forwards the input scaled by zero where the algorithm goes. The
  `hand_state_topic` parameter is gone; `read_tactile` defaults to false because the mock exports
  no tactile interface. `aidin_hand2_examples` no longer depends on `aidin_hand2_msgs`; a skeleton
  needs only `sensor_msgs` and the ros2_control packages, so it can be copied into your own package
  as it is.
- **`CommandState` carries the command echo as flat arrays.** `joint_position_input` is
  `joint_position_input_rad`, `joint_impedance_input` is `joint_impedance_input_rad`,
  `actuator_position_input` is `actuator_position_input_cnt` and `actuator_effort_input` is
  `actuator_effort_input_pct`, each `float64[16]`. Readers of `hand_state.command_state` drop one
  level of nesting.
- **The documentation is organized by ROS 2 interface kind.** Installation, Bringup and
  Integration are procedures in the order a reader does them. Controllers, Topics, Services,
  Parameters and Launch files each describe one kind of interface. Troubleshooting is the
  appendix. The former Interface reference, Bringup example and Operations
  documents are folded into these. The startup gate, supervisor policy and production checklist
  sections are gone, because they described the reader's system rather than the wrapper. The facts
  they carried, that there is no command age watchdog and no composite ready flag, are stated with
  the topics.
- **Stale statements are corrected.** The default `cutoff_freq` is 10 Hz, not 60. The mock launch
  starts RViz by default. A controller fills its references with NaN at activation and seeds
  nothing from state. The README no longer points at SDK documents that do not exist.
- `README.ko.md` uses the same English headings as `README.md` and the SDK's Korean README.
- `aidin_hand2.repos` pins SDK v0.5.2, the release that the linked SDK documents describe. v0.5.1
  had no kinematics choice at configure time.

### Removed

- **Breaking: the `JointPositionCommand`, `JointImpedanceCommand`, `ActuatorPositionCommand` and
  `ActuatorEffortCommand` messages are gone.** Their only reader was the command topics, which now
  take `sensor_msgs/JointState`. `aidin_hand2_msgs` keeps `HandState`, `CommandState` and
  `HandDiagnostics`. A node that only published commands no longer needs this package.
- **Breaking: the Isaac Sim backend is removed.** The `AidinHand2IsaacSystemInterface` plugin,
  `aidin_hand2_isaac.launch.py`, `controllers_isaac.yaml` and the `use_isaac` and `isaac_*`
  arguments of the xacro macro are gone, so drop those arguments from your URDF and your launch
  commands. The robot hand and the mock remain, and `use_mock` selects between them. We plan to add
  the backend again once the wrapper framework is stable.
- **The Interface matrix document.** The wrapper exposes its interfaces at the controller level. A
  command enters through a command controller's `~/cmd` topic or its reference interfaces, and
  the hardware rejects any claim of a command port that is not the whole port together with
  `command_lock`. State is read from the topics of the three broadcasters, whose message fields are
  in the Topics document. No user path therefore reads the 65 hardware command interfaces or the 352
  state interfaces by name, and the document that enumerated them also still listed the interfaces
  that 0.4.0 removed. The interface groups, their counts per backend and a diagram of who exports and
  who claims each kind are in the Controllers document, section 1.3, and the reference interface
  names are in section 4.2. A controller of your own that claims a state interface directly gets the
  names from those patterns, the joint and actuator order in section 2 and
  `ros2 control list_hardware_interfaces` on the running system.

## [0.5.0] - 2026-09-10

Requires SDK 0.5.x, whose lifecycle now reports what the hand reached rather than what was asked
of it. Glove teleop is gone. The URDF joint limits were wrong and are corrected. Read the
**Breaking** entries before upgrading.

### Removed

- **Breaking.** Glove teleop. The sources, the config, the scripts and the `use_glove` wiring in
  `aidin_hand2_bringup` are removed. `aidin_hand2_examples` no longer builds conditionally on
  `manus_ros2_msgs`, so it always builds.
- **Breaking.** The controllers no longer publish `/diagnostics`. Read the hand's health from
  `~/hand_diagnostics` instead, which is the single publisher now.

### Changed

- **Breaking: requires SDK 0.5.x.** `find_package(aidin_hand2 0.5 REQUIRED)` fails at configure
  time against 0.4. The compatibility policy is `SameMinorVersion`.
- **Breaking: `~/reconnect` fails outside a fault.** The service returns the SDK's message, and
  the SDK now allows `reconnect()` only in `Faulted`. Rebuilding a healthy link is no longer
  possible through this service; deactivate and activate the hardware component instead.
- **Breaking: `~/run` blocks until the drives confirm Operation Enabled**, up to 4000 ms, and the
  service reports the failure when they do not. It used to return as soon as the SDK recorded the
  request, so a success now means the hardware got there.
- **Breaking: `~/stop` reports failure when the drives do not confirm the quick stop.** The
  lifecycle stays `Running` in that case, which means the actuators may still hold the last
  command. Power the hand off rather than retrying.
- **A command with a non-finite value is dropped instead of raising an error.** The previous
  command keeps going out and the SDK increments its own counter, so a bad target no longer shows
  up as a failed write. Check the value before you publish it.
- **`aidin_hand2` is no longer declared in any `package.xml`.** It is neither a ROS package nor a
  rosdep key, so no resolver could act on the name and every `rosdep install` needed
  `--skip-keys "aidin_hand2"` to get past it. The requirement lives in each `CMakeLists.txt`,
  where `find_package(aidin_hand2 0.5 REQUIRED)` enforces it at configure time.
- Eigen is no longer looked for in `aidin_hand2_hardware`. The SDK stopped exposing it as a
  dependency, because it is compiled into the prebuilt kinematics library.
- The Isaac topic parameters are always created rather than conditionally, which makes them
  consistent with the other arguments. The defaults live in the xacro.
- The joint and actuator count constants come from the SDK's `description.hpp` instead of being
  declared in `aidin_hand2_controllers` and `aidin_hand2_examples`.

### Added

- `use_left_hand` and `use_right_hand` arguments on the mock launch, with the matching `right_*`
  entries in `controllers_mock.yaml`. The defaults are aligned across the xacro, the launch file
  and the YAML.

### Fixed

- **The URDF joint limits disagreed with the SDK.** The 16 active limits now match the measured
  bounds in the SDK's `joint_clamp.cpp`, and the five passive `q4` limits are derived from the
  `q3` limit through the four-bar linkage. A planner reading the URDF was allowed to ask for
  poses the SDK clamps.

### Documentation

- **The install guide duplicated the SDK's build and install commands, and the copy had gone stale
  in three places.** It passed `-DAIDIN_HAND2_BUILD_WEB_BRIDGE=OFF`, which the SDK does not
  define, installed `libeigen3-dev`, which the SDK stopped needing, and omitted `sudo ldconfig`,
  without which the wrapper builds and then fails to load. The SDK section links the SDK document
  instead and keeps only the check that `find_package` will succeed, so one procedure has one
  home. The thumb ball screw lead is called out there, because building for the wrong lead moves
  two thumb actuators by twice or half the commanded distance.
- The prerequisites and workspace layout sections are gone. The list repeated what the following
  sections install, and the tree was the standard colcon layout. What the reader needs from them,
  the ROS 2 install link and the `COLCON_IGNORE` that keeps colcon out of an SDK clone under
  `src/`, moved to the header and the SDK section. The guide is three sections.
- `rosdep install` no longer carries `--recursive`, which is not an option and fails before rosdep
  does anything, nor `--skip-keys "aidin_hand2"`, which the manifests no longer need. The package
  config check reads the installed version rather than being a bare `test -f`, which printed
  nothing either way.
- **The service contract table described three of the four services incorrectly.** `~/run` and
  `~/stop` block until the drives confirm, and the table now names both timeouts. `~/reconnect`
  succeeds only while the lifecycle is `Faulted`, and manual recovery names the hardware component
  transition for the case where the link is alive.
- **Troubleshooting covers the two failures a first build actually hits.** `ament_cmake` not found
  means the ROS 2 environment was not sourced in that shell, and an SDK in two prefixes means
  `find_package` may pick either one — with the libraries of two releases ending up in one
  process. Section 3 no longer documents a rosdep failure that cannot happen any more.
- Both READMEs carry the centered header and the logo, matching the SDK. The three package
  READMEs and `EXAMPLE.md` are in English, `aidin_hand2_bringup` documents the Isaac launch file
  and its config, and `EXAMPLE.md` no longer points at a TODO that the code had moved past.
- `docs/comment_style.md` records the comment rules, which are the SDK's, and they are applied
  across `aidin_hand2_msgs`, `aidin_hand2_hardware` and `aidin_hand2_controllers`.
- `08_interface_matrix` drops the controller table row and section 8.7 that described glove
  teleop, and 8.8 becomes 8.7.

## [0.4.0] - 2026-08-26

### Added

- Runtime tuning parameters on the hardware component's own node (`<side>_hand_control`):
  `max_effort`, `joint_position_controller.{filter_enabled,cutoff_freq,deadband}` and
  `joint_impedance_controller.{stiffness,damping}`. Array parameters take 1 value (shared by every
  actuator) or 16 (per actuator). Set them at launch through `controllers.yaml` or at runtime with
  `ros2 param set`; a change applies on the next cycle.

### Removed

- **Breaking.** `~/set_max_effort`. The `max_effort` parameter replaces it and takes a per-actuator
  array, so one value no longer has two write paths.
- **Breaking.** `speed_rad_s` and the 32 impedance gain command interfaces. The hardware command
  contract goes from 98 resources to 65, `JointPositionController` exports 16 references instead of
  17, and `JointImpedanceController` 16 instead of 48.
- **Breaking.** `speed_rad_s` from `JointPositionCommand.msg`, and `stiffness`/`damping` from
  `JointImpedanceCommand.msg`. `CommandState` nests both, so its echo shrinks with them.
- The `speed_rad_s` parameter of `JointPositionController` and the `stiffness`/`damping` parameters
  of `JointImpedanceController`.

### Changed

- Requires SDK 0.4.x.
- The mock and Isaac backends apply a joint position target immediately. Their speed rate limit went
  with `speed_rad_s`, and neither emulates the SDK's filter, so a target reaches them unshaped.

## [0.3.2] - 2026-08-26

### Changed

- Requires SDK 0.3.1. `find_package(aidin_hand2 0.3.1 REQUIRED)` fails at configure
  time against 0.3.0, which lacks the hold below.
- `~/run` after `~/stop` no longer leaves the hand torque-free. The hold is the SDK's:
  `run()` commands the observed pose, and the hardware sends nothing until a
  controller does.
- With `auto_home` true and homing incomplete, a run triggers homing again. The
  trigger was armed only on activation and after `~/reconnect`, so a `~/stop` during
  homing needed `~/home` or `~/reconnect` to recover.

## [0.3.1] - 2026-08-25

### Added

- `AidinHand2IsaacSystemInterface` — an Isaac Sim bridge hardware that talks to the
  simulator over ROS 2 topics only. Its command contract (98) and state contract
  (tactile and diagnostics included) match the real hardware, so
  `HandStateBroadcaster` and `DiagnosticsBroadcaster` attach unchanged.
- `use_isaac` (plus `isaac_topic_prefix`, `isaac_joint_state_topic`,
  `isaac_joint_command_topic`, `isaac_tactile_prefix`, `isaac_state_timeout`) on the
  `aidin_hand2_ros2_control` xacro macro. The backend resolves as
  `use_isaac` > `use_mock` > real CAN.
- `aidin_hand2_bringup`: `aidin_hand2_isaac.launch.py` and `config/controllers_isaac.yaml`.

### Removed

- Jazzy support. Humble is the only supported distro; the `jazzy` branch is gone.

## [0.3.0] - 2026-08-24

### Changed

- Requires SDK 0.3.x.
- `HandDiagnostics.homed` replaced by `homing_state`.
- Diagnostics state interface `homed` renamed to `homing_state`.
- `NaN` in a command interface means "no command"; the hardware then holds the
  last command.
- A partial `NaN` is an axis the upstream does not own, filled from its last
  commanded value.
- Controllers write a command only on the cycle they receive one.
- Controllers claim no state interfaces and seed no target on activation.
- Controllers drop their command subscription while in chained mode.

### Fixed

- The hand no longer returns to its pre-homing pose after homing.

## [0.2.0]

### Changed

- Requires SDK 0.2.x. `find_package(aidin_hand2 0.2 REQUIRED)` now fails at
  configure time on a version mismatch instead of at compile time.
- Followed the SDK's five-state `HandLifecycle`: `Connecting` and
  `FaultStopping` no longer exist, and recovery is decided by `Faulted` alone.

### Fixed

- A communication loss no longer takes down other hardware components. The
  non-`Running` gate in `write()` was conditional on `auto_reconnect`, so with
  it off `set_command()` threw in `Faulted` and the resulting `ERROR` pushed
  ros2_control to unconfigure this component — along with every controller
  claiming its interfaces, such as `joint_state_broadcaster`.

## [0.1.0]

- Initial release.

[Unreleased]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v1.0.1...develop
[1.0.1]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.8.1-humble...v1.0.0
[0.8.1]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.8.0-humble...v0.8.1-humble
[0.8.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.7.2-humble...v0.8.0-humble
[0.7.2]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.7.1-humble...v0.7.2-humble
[0.7.1]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.7.0-humble...v0.7.1-humble
[0.7.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.6.0-humble...v0.7.0-humble
[0.6.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.4.0-humble...v0.6.0-humble
[0.4.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.3.2-humble...v0.4.0-humble
[0.3.2]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.3.1-humble...v0.3.2-humble
[0.3.1]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.3.0-humble...v0.3.1-humble
[0.3.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.2.0-humble...v0.3.0-humble
[0.2.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v0.1.0...v0.2.0-humble
[0.1.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/releases/tag/v0.1.0
