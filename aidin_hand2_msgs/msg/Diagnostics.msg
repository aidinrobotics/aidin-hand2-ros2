# Health of one hand
std_msgs/Header header

# Values for alert
#   WARN    an actuator error code alone, a lost tactile frame or a slow loop
#   ERROR   Faulted, an actuator issue, a lost hand frame or transmit, or an actuator off in Running
uint8 ALERT_NONE=0
uint8 ALERT_WARN=1
uint8 ALERT_ERROR=2

# Values for lifecycle
uint8 LIFECYCLE_DISCONNECTED=0
uint8 LIFECYCLE_CONNECTED=1
uint8 LIFECYCLE_RUNNING=2
uint8 LIFECYCLE_FAULTED=3

# Values for homing_state
uint8 HOMING_NOT_RUN=0
uint8 HOMING_SUCCEEDED=1
uint8 HOMING_IN_PROGRESS=2
uint8 HOMING_FAILED=3

uint8 alert
uint8 lifecycle           # what the hand was observed to reach, not what was asked for
uint8 homing_state
uint16 error_code         # the cause that put the hand in Faulted, 0 while not Faulted

ActuatorHealth[] actuator_health   # one per actuator, in the hand model's actuator order
CommsHealth comms_health
LoopHealth loop_health

uint64 rejected_command_count     # commands dropped for a NaN, Inf or out-of-range target
