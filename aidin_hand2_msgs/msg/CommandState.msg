# Values for controller_input_mode
uint8 CONTROLLER_INPUT_IDLE=0
uint8 CONTROLLER_INPUT_JOINT_POSITION=1
uint8 CONTROLLER_INPUT_JOINT_IMPEDANCE=2
uint8 CONTROLLER_INPUT_ACTUATOR_POSITION=3
uint8 CONTROLLER_INPUT_ACTUATOR_EFFORT=4

# Values for controller_output_type
uint8 OUTPUT_NONE=0
uint8 OUTPUT_ACTUATOR_POSITION=1
uint8 OUTPUT_ACTUATOR_EFFORT=2

# Values for selected_source, what controlled the hand this cycle
#   NONE       nothing, the lifecycle is Connected or Faulted
#   COMMAND    the received command
#   INTERNAL   the SDK itself: quick stop, homing, or the idle held before homing
uint8 SOURCE_NONE=0
uint8 SOURCE_COMMAND=1
uint8 SOURCE_INTERNAL=2

# The last command received, its unit set by controller_input_mode
# All NaN unless selected_source is COMMAND
#   JOINT_POSITION, JOINT_IMPEDANCE   rad per active joint, thumb_joint0..3 then index_joint1..3 and on
#   ACTUATOR_POSITION                 encoder count per actuator
#   ACTUATOR_EFFORT                   0.1% of rated current per actuator, 1000 = 100%
#   IDLE                              all NaN
uint8 controller_input_mode
float64[16] controller_input

# The value sent to the hand, converted from the command, its unit set by controller_output_type
# NONE unless selected_source is COMMAND
#   ACTUATOR_POSITION   encoder count per actuator
#   ACTUATOR_EFFORT     0.1% of rated current per actuator, 1000 = 100%
#   NONE                all NaN
uint8 controller_output_type
float64[16] controller_output

uint8 selected_source
