// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <string>

#include <aidin_hand2/export.hpp>

namespace aidin_hand2
{

// -------------------------------- Log level ---------------------------------

enum class LogLevel {
  Trace    = 0,
  Debug    = 1,
  Info     = 2,
  Warn     = 3,
  Error    = 4,
  Critical = 5,
  Off      = 6,
};

// --------------------------------- Record -----------------------------------

// One log line as the callback receives it
struct LogRecord {
  LogLevel level{LogLevel::Info};

  // When it happened
  std::chrono::system_clock::time_point time{};

  // "aidin_hand2.left" or "aidin_hand2.right", "aidin_hand2" when no hand
  std::string logger{};

  // A number from error_codes.hpp, 0 when the line has none
  std::uint16_t code{0};

  // The text without the "[left] [E<code>] " prefix
  std::string message{};
};

// ----------------------------------- Sinks ----------------------------------

// Set the console level, the file and the callback always keep Debug
AIDIN_HAND2_EXPORT void set_log_level(LogLevel level);

// Turn console output on or off
AIDIN_HAND2_EXPORT void set_log_to_console(bool enabled);

// Turn the log file on or off, on by default
// A folder that cannot be written gives a warning, not an exception
AIDIN_HAND2_EXPORT void set_log_to_file(bool enabled);

// The folder of the log files, ~/.aidin_hand/log by default
// A run already writing continues in a new file there
AIDIN_HAND2_EXPORT void set_log_directory(const std::string& path);

// Flush every sink
AIDIN_HAND2_EXPORT void flush_log();

// --------------------------------- Callback ---------------------------------

// Every line from Debug up, on the thread that logs it, nullptr clears it
// One callback at a time, and it must not log through the SDK
using LogCallback = std::function<void(const LogRecord&)>;
AIDIN_HAND2_EXPORT void set_log_callback(LogCallback callback);

}  // namespace aidin_hand2
