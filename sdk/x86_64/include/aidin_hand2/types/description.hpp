// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <aidin_hand2/export.hpp>

namespace aidin_hand2
{

// ----------------------------------- Enums ----------------------------------

enum class HandSide {
  Left  = 0,
  Right = 1,
};

// ---------------------------------- Finger ----------------------------------

// A finger by its kind, fixed values
enum class Finger {
  Thumb  = 0,
  Index  = 1,
  Middle = 2,
  Ring   = 3,
  Baby   = 4,
};

// Finger name for logs and printouts
[[nodiscard]] constexpr const char* to_string(Finger finger) noexcept
{
  switch (finger) {
    case Finger::Thumb: return "Thumb";
    case Finger::Index: return "Index";
    case Finger::Middle: return "Middle";
    case Finger::Ring: return "Ring";
    case Finger::Baby: return "Baby";
  }
  return "Unknown";
}

// ------------------------------- Tactile area -------------------------------

// A tactile area by its kind, fixed values, the first five match Finger
enum class TactileArea {
  Thumb  = 0,
  Index  = 1,
  Middle = 2,
  Ring   = 3,
  Baby   = 4,
  Palm   = 5,
};

// TactileArea name for logs and printouts
[[nodiscard]] constexpr const char* to_string(TactileArea area) noexcept
{
  switch (area) {
    case TactileArea::Thumb: return "Thumb";
    case TactileArea::Index: return "Index";
    case TactileArea::Middle: return "Middle";
    case TactileArea::Ring: return "Ring";
    case TactileArea::Baby: return "Baby";
    case TactileArea::Palm: return "Palm";
  }
  return "Unknown";
}

// -------------------------------- Hand model --------------------------------

// The robot hand's model, given with the hand
enum class HandModel {
  Gen2  = 0,
  Gen2B = 1,
};

// HandModel name for launch arguments and settings
[[nodiscard]] constexpr const char* to_string(HandModel model) noexcept
{
  switch (model) {
    case HandModel::Gen2: return "gen2";
    case HandModel::Gen2B: return "gen2b";
  }
  return "unknown";
}

// "gen2" or "gen2b" in any letter case, nullopt for anything else
[[nodiscard]] constexpr std::optional<HandModel> parse_hand_model(std::string_view text) noexcept
{
  const auto matches = [text](std::string_view name) {
    if (text.size() != name.size()) return false;
    for (std::size_t i = 0; i < name.size(); ++i) {
      const char lower =
          (text[i] >= 'A' && text[i] <= 'Z') ? static_cast<char>(text[i] - 'A' + 'a') : text[i];
      if (lower != name[i]) return false;
    }
    return true;
  };
  if (matches("gen2")) return HandModel::Gen2;
  if (matches("gen2b")) return HandModel::Gen2B;
  return std::nullopt;
}

// ----------------------------- Hand description -----------------------------

// What each public array holds and in which order, for one hand model
struct HandDescription {
  HandModel model{};

  std::size_t actuator_count{};
  std::size_t joint_count{};
  std::size_t active_joint_count{};
  std::size_t finger_count{};
  std::size_t taxel_count{};

  std::vector<std::string> actuator_names{};
  std::vector<std::string> joint_names{};

  // The name of each CommsHealth::receive_interval_ms and transmit_interval_ms entry, in order
  std::vector<std::string> receive_names{};
  std::vector<std::string> transmit_names{};

  // The fingers the model has, in order
  std::vector<Finger> fingers{};

  // The finger of each actuator and of each joint
  std::vector<Finger> actuator_finger{};
  std::vector<Finger> joint_finger{};

  // The joint index of each active joint, in the order of joint commands
  std::vector<std::size_t> active_joints{};

  // Joints that follow another joint
  std::vector<std::size_t> passive_joints{};

  // The tactile areas the model has in buffer order, and the taxels in each
  std::vector<TactileArea> tactile_areas{};
  std::vector<std::size_t> tactile_area_sizes{};
};

// The same object for the life of the program
[[nodiscard]] AIDIN_HAND2_EXPORT const HandDescription& get_description(HandModel model);

// --------------------------------- Hand info --------------------------------

// What the hand reports about itself on connect(), empty if it does not
struct HandInfo {
  std::string serial_number{};

  // The master board firmware
  std::string firmware_version{};

  // connect() refuses one other than HandConfig::hand_model (E111)
  std::optional<HandModel> hand_model{};
};

}  // namespace aidin_hand2
