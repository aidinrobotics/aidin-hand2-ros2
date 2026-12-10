# The settings the SDK holds for one hand, published when they change and every second
# header.stamp is the publishing cycle, at most one cycle after a change was applied

# Values for workspace_clamp, how a joint target outside the workspace is pulled in
uint8 WORKSPACE_CLAMP_PRESERVE_FLEXION=0
uint8 WORKSPACE_CLAMP_NEAREST=1

std_msgs/Header header

# 0.1% of rated current, 1000 being 100%, one per actuator in the hand model's actuator order
float64[] max_effort

JointPositionConfig joint_position
JointImpedanceConfig joint_impedance
uint8 workspace_clamp
