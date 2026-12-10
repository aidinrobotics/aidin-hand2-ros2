# Values for issue, what the SDK holds against the actuator
uint8 ISSUE_NONE=0
uint8 ISSUE_NO_RESPONSE=1
uint8 ISSUE_ENABLE_TIMEOUT=2
uint8 ISSUE_ERROR_LIMIT_REACHED=3
uint8 ISSUE_STOP_UNCONFIRMED=4
uint8 ISSUE_HOMING_ENABLE_TIMEOUT=5
uint8 ISSUE_HOMING_DISABLE_TIMEOUT=6
uint8 ISSUE_HOMING_RE_ENABLE_TIMEOUT=7
uint8 ISSUE_HOMING_SET_HOME_ERROR=8
uint8 ISSUE_HOMING_SET_HOME_TIMEOUT=9
uint8 ISSUE_ERROR_CLEAR_FAILED=10

bool enabled                # operation enabled, normal to be false while not running
uint8 issue
uint16 actuator_error_code  # what the actuator reports itself now, the SDK ActuatorErrorCode, 0 for none
