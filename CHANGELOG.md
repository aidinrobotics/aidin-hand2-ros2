# Changelog

All notable changes to the AIDIN Hand Gen2 ROS 2 wrapper are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/), and this
project adheres to [Semantic Versioning](https://semver.org/).

This branch targets ROS 2 Jazzy and carries its own version line. Releases up to 1.0.0 are on the
Humble branch and are listed in
[its changelog](https://github.com/aidinrobotics/aidin-hand2-ros2/blob/main/CHANGELOG.md).

## [Unreleased]

## [2.0.0] - 2026-12-16

The first release for ROS 2 Jazzy on Ubuntu 24.04. It carries the features of 1.0.0 on the Humble
branch and requires SDK 1.0.x. The major version marks the branch, not a change to what the
packages offer.

### Notable changes

- Build
  - ROS 2 Jazzy on Ubuntu 24.04 is the target, and ros2_control 4.44.0 or newer is required.
- Description
  - The actuators are declared as `gpio` in the `ros2_control` tag, and their interface names are
    unchanged.

### Changed

- **The packages target ROS 2 Jazzy on Ubuntu 24.04.** Build and install them there, and stay on
  the Humble branch for Ubuntu 22.04. Both branches offer the same topics, services, actions and
  interface names.

- **The actuators are declared as `gpio` instead of `joint` in the `ros2_control` tag.** Their
  interface names stay `<side>_<actuator>/position_count` and the rest, so controllers and
  subscribers need no change. A launch that sets `publish_dynamic_joint_states` to true no longer
  finds the actuators in `/dynamic_joint_states`, where `HandState` carries the same values.

[Unreleased]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v2.0.0...jazzy
[2.0.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/releases/tag/v2.0.0
