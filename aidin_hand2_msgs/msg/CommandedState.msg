# Values for command_mode
uint8 COMMAND_MODE_IDLE=0
uint8 COMMAND_MODE_JOINT_POSITION=1
uint8 COMMAND_MODE_JOINT_IMPEDANCE=2
uint8 COMMAND_MODE_ACTUATOR_POSITION=3
uint8 COMMAND_MODE_ACTUATOR_EFFORT=4

# Values for setpoint_mode
uint8 SETPOINT_MODE_NONE=0
uint8 SETPOINT_MODE_ACTUATOR_POSITION=1
uint8 SETPOINT_MODE_ACTUATOR_EFFORT=2

# Values for source, what controlled the hand this cycle
#   NONE       nothing, the lifecycle is Connected or Faulted
#   COMMAND    the received command
#   INTERNAL   the SDK itself: stop, homing, or the pose held before homing
uint8 SOURCE_NONE=0
uint8 SOURCE_COMMAND=1
uint8 SOURCE_INTERNAL=2

# What the command asked for, empty for IDLE, its unit set by command_mode
#   JOINT_POSITION, JOINT_IMPEDANCE   rad per active joint
#   ACTUATOR_POSITION                 encoder count per actuator
#   ACTUATOR_EFFORT                   0.1% of rated current per actuator, 1000 = 100%
uint8 command_mode
float64[] target

# What each actuator was sent, its unit set by setpoint_mode
#   ACTUATOR_POSITION   encoder count
#   ACTUATOR_EFFORT     0.1% of rated current, 1000 = 100%
#   NONE                all NaN
uint8 setpoint_mode
float64[] setpoint

uint8 source
