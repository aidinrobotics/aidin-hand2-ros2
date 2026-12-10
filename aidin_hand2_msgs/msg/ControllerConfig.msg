# The settings the SDK holds for one hand, published when they change and every second
# header.stamp is the publishing cycle, at most one cycle after a change was applied
std_msgs/Header header

# 0.1% of rated current, 1000 being 100%, one per actuator in the hand model's actuator order
float64[] max_effort

JointPositionConfig joint_position
JointImpedanceConfig joint_impedance
