# Changelog

All notable changes to the AIDIN Hand Gen2 ROS 2 wrapper are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/), and this
project adheres to [Semantic Versioning](https://semver.org/).

This branch targets ROS 2 Jazzy and carries its own version line. Releases up to 1.0.0 are on the
Humble branch and are listed in
[its changelog](https://github.com/aidinrobotics/aidin-hand2-ros2/blob/main/CHANGELOG.md).

## [Unreleased]

## [2.0.2] - 2026-12-28

### Notable changes

- Controllers
  - `aidin_hand2.launch.py` starts the hand controllers, which failed in 2.0.0 and 2.0.1.
  - The spawner reads `type` from the parameters of each controller. Add `type` to a
    `controllers_file` of your own.

### Fixed

- **`aidin_hand2.launch.py` started none of the hand controllers.** Every spawner stopped with
  `unrecognized arguments: --controller-type`. A `controllers_file` of your own that
  `aidin_hand2_controllers.launch.py` reads needs a `type` under each controller, as in the
  installed `controllers.yaml`.
- **The documented commands that load the example user controllers stopped with the same error.**
  Run the spawner without `--controller-type`, and set `type` in the `ros__parameters` of your
  controller, as in `config/upper_controllers` of `aidin_hand2_examples`.

## [2.0.1] - 2026-12-17

### Notable changes

- Description
  - A fingertip link, such as `right_index_fingertip_link`, is added.
  - The link origins of the long fingers are the same from finger to finger.

### Added

- **A fingertip link is added, such as `right_index_fingertip_link`.**

### Fixed

- **The link origins of the long fingers differed slightly from finger to finger.** Some links
  and tactile pads were drawn a few degrees tilted. Joint values and limits are unchanged.

## [2.0.0] - 2026-12-16

The first release for ROS 2 Jazzy on Ubuntu 24.04. It carries the features of 1.0.0 on the Humble
branch and requires SDK 1.0.x. The major version marks the branch, not a change to what the
packages offer.

### Notable changes

- Build
  - ROS 2 Jazzy on Ubuntu 24.04 is the target, and ros2_control 4.44.0 or newer is required.

### Changed

- **The packages target ROS 2 Jazzy on Ubuntu 24.04.** Build and install them there, and stay on
  the Humble branch for Ubuntu 22.04. Both branches offer the same topics, services, actions and
  interface names.

[Unreleased]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v2.0.2...jazzy
[2.0.2]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v2.0.1...v2.0.2
[2.0.1]: https://github.com/aidinrobotics/aidin-hand2-ros2/compare/v2.0.0...v2.0.1
[2.0.0]: https://github.com/aidinrobotics/aidin-hand2-ros2/releases/tag/v2.0.0
