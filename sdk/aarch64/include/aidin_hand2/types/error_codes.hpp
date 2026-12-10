// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>

// One number per cause, in exceptions, Diagnostics::error_code and the log
// The hundreds digit is where to look for the cause
// Never changed or reused, a new cause takes the next free number of its digit

namespace aidin_hand2::error_code
{

// ----------------------- E1xx Arguments and settings ------------------------

constexpr std::uint16_t kInterfaceNameEmpty          = 101;
constexpr std::uint16_t kHandSideInvalid             = 102;
constexpr std::uint16_t kHandModelInvalid            = 103;

// run() or home() with ConnectionMode::TactileOnly
constexpr std::uint16_t kTactileOnly                 = 104;

constexpr std::uint16_t kMaxEffortInvalid            = 105;
constexpr std::uint16_t kJointPositionConfigInvalid  = 106;
constexpr std::uint16_t kImpedanceStiffnessInvalid   = 107;
constexpr std::uint16_t kImpedanceCutoffInvalid      = 108;

// A public array whose length is not the hand model's
constexpr std::uint16_t kArrayLengthInvalid          = 109;

// A tactile taxel read past the end of its area
constexpr std::uint16_t kTaxelIndexInvalid           = 110;

// connect() on a hand that reports a model other than HandConfig::hand_model
constexpr std::uint16_t kHandModelMismatch           = 111;

// set_command() with a NaN or Inf target, or an actuator position target outside int32
constexpr std::uint16_t kCommandValueInvalid         = 112;

// set_workspace_clamp() with a value outside WorkspaceClamp
constexpr std::uint16_t kWorkspaceClampInvalid       = 113;

// ----------------------------- E2xx Call order ------------------------------

constexpr std::uint16_t kAlreadyConnected            = 201;
constexpr std::uint16_t kNotConnected                = 202;
constexpr std::uint16_t kNotRunning                  = 204;
constexpr std::uint16_t kNotHomed                    = 205;

// clear_fault() while Running
constexpr std::uint16_t kHandRunning                 = 206;

constexpr std::uint16_t kHandDestroyed               = 207;

// ------------------------------ E3xx CAN setup ------------------------------

constexpr std::uint16_t kInterfaceNotFound           = 301;
constexpr std::uint16_t kSocketPermissionDenied      = 302;
constexpr std::uint16_t kCanNotSupported             = 303;
constexpr std::uint16_t kCanFdNotConfigured          = 304;
constexpr std::uint16_t kInterfaceDown               = 305;
constexpr std::uint16_t kInterfaceOpenFailed         = 306;
constexpr std::uint16_t kOtherMaster                 = 307;

// interface_name "auto", not documented
constexpr std::uint16_t kAutoNoInterface             = 308;
constexpr std::uint16_t kAutoNoHand                  = 309;

// ---------------------------- E4xx Communication ----------------------------

constexpr std::uint16_t kNoFirstFrame                = 401;
constexpr std::uint16_t kStopUnconfirmed             = 402;
constexpr std::uint16_t kReceiveLost                 = 403;
constexpr std::uint16_t kTransmitFailed              = 404;

// ------------------------------ E5xx Actuator -------------------------------

constexpr std::uint16_t kNoResponse                  = 501;

// run() or home() with an actuator error the policy does not clear
constexpr std::uint16_t kErrorReported               = 502;

constexpr std::uint16_t kEnableTimeout               = 503;
constexpr std::uint16_t kHomingFailed                = 504;
constexpr std::uint16_t kStopTimeout                 = 505;

// Actuator errors or enable losses that did not clear in time
constexpr std::uint16_t kErrorClearFailed            = 506;

// Actuator errors or enable losses reached the safety policy limit
constexpr std::uint16_t kErrorLimitReached           = 507;

// ------------------- E6xx Control and communication loop --------------------

constexpr std::uint16_t kThreadStartFailed           = 601;
constexpr std::uint16_t kControlLoopTerminated       = 602;

// -------------------------- E9xx Unexpected errors --------------------------

constexpr std::uint16_t kUnexpectedException         = 901;

// An SDK bug, a condition that should always hold did not
constexpr std::uint16_t kInternalError               = 902;

}  // namespace aidin_hand2::error_code
