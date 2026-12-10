# Observation snapshot of one hand, health and faults are in Diagnostics
# header.stamp is when the hand was observed, not when this message was published
# Every array is sized and ordered by the hand model, see the specification document
std_msgs/Header header

ActuatorState actuators
JointState joints

# Raw sensor values, no unit and no normalization
# After ~/set_tactile_bias, the difference from the bias
int32[] tactile_thumb
int32[] tactile_index
int32[] tactile_middle
int32[] tactile_ring
int32[] tactile_baby
int32[] tactile_palm

# The setpoint is not proof the actuators applied it, source says which path ran
CommandedState commanded
