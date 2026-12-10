// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#ifndef AIDIN_HAND2_CONTROLLERS__JOINT_STATE_COMMAND_HPP_
#define AIDIN_HAND2_CONTROLLERS__JOINT_STATE_COMMAND_HPP_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "sensor_msgs/msg/joint_state.hpp"

namespace aidin_hand2_controllers
{

// A JointState resolved by name into the controller's own order, NaN for a name not sent
// sequence 0 is no message yet, with values empty
struct JointStateCommand
{
  std::uint64_t sequence{0};
  std::vector<double> values{};
};

enum class JointStateField { kPosition, kEffort };

// out sized to names, which it fills in the controller's own order
// An empty name takes out.size() values in that order
// Otherwise false when name differs in length from the field read or repeats a name
// A name the controller does not own is skipped
inline bool resolve_joint_state_command(
  const sensor_msgs::msg::JointState & msg, const std::vector<std::string> & names,
  JointStateField field, std::vector<double> & out)
{
  const auto & values = field == JointStateField::kPosition ? msg.position : msg.effort;
  if (msg.name.empty()) {
    if (values.size() != out.size()) {
      return false;
    }
    std::copy(values.begin(), values.end(), out.begin());
    return true;
  }
  if (msg.name.size() != values.size()) {
    return false;
  }
  std::fill(out.begin(), out.end(), std::numeric_limits<double>::quiet_NaN());
  std::vector<bool> seen(out.size(), false);
  for (std::size_t k = 0; k < msg.name.size(); ++k) {
    for (std::size_t i = 0; i < out.size() && i < names.size(); ++i) {
      if (msg.name[k] != names[i]) {
        continue;
      }
      if (seen[i]) {
        return false;
      }
      seen[i] = true;
      out[i] = values[k];
      break;
    }
  }
  return true;
}

}  // namespace aidin_hand2_controllers

#endif  // AIDIN_HAND2_CONTROLLERS__JOINT_STATE_COMMAND_HPP_
