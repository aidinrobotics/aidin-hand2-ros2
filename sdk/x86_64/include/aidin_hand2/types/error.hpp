// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#include <aidin_hand2/export.hpp>
#include <aidin_hand2/types/description.hpp>  // HandSide
#include <aidin_hand2/types/error_codes.hpp>

namespace aidin_hand2
{

namespace detail
{

// "[E<code>] <message>"
[[nodiscard]] inline std::string coded_message(std::uint16_t code, std::string message)
{
  return "[E" + std::to_string(code) + "] " + message;
}

// "[left] " or "[right] ", in front of every message about one hand
[[nodiscard]] constexpr const char* hand_prefix(HandSide side) noexcept
{
  return side == HandSide::Left ? "[left] " : "[right] ";
}

}  // namespace detail

// --------------------------------- Exception --------------------------------

// Thrown by a failed public call, except the set_*() calls and reset_tactile_bias() that return false
class AIDIN_HAND2_EXPORT Exception : public std::runtime_error {
 public:
  // An SDK failure, whose what() is "[E<code>] <message>"
  Exception(std::uint16_t code, std::string message)
  : std::runtime_error(detail::coded_message(code, std::move(message))), code_(code)
  {
  }

  // An SDK failure about one hand, whose what() is "[left] [E<code>] <message>"
  Exception(HandSide side, std::uint16_t code, std::string message)
  : std::runtime_error(detail::hand_prefix(side) + detail::coded_message(code, std::move(message))),
    code_(code)
  {
  }

  // The number in error_codes.hpp
  [[nodiscard]] std::uint16_t code() const noexcept
  {
    return code_;
  }

 private:
  std::uint16_t code_{0};
};

// True for a failure reconnecting may fix once its cause is fixed
// Looks only at the code: E3xx, E401, E403 and E404
[[nodiscard]] inline bool can_reconnect(std::uint16_t code) noexcept
{
  return code / 100 == 3 || code == error_code::kNoFirstFrame || code == error_code::kReceiveLost ||
         code == error_code::kTransmitFailed;
}

[[nodiscard]] inline bool can_reconnect(const Exception& error) noexcept
{
  return can_reconnect(error.code());
}

}  // namespace aidin_hand2
