cmake_minimum_required(VERSION 3.8)
project(aidin_hand2_msgs)

find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/HandState.msg"
  "msg/ActuatorState.msg"
  "msg/JointState.msg"
  "msg/CommandedState.msg"
  "msg/Diagnostics.msg"
  "msg/ActuatorHealth.msg"
  "msg/CommsHealth.msg"
  "msg/LoopHealth.msg"
  "msg/ControllerConfig.msg"
  "msg/JointPositionConfig.msg"
  "msg/JointImpedanceConfig.msg"
  "srv/GetTactileBias.srv"
  "action/Home.action"
  DEPENDENCIES std_msgs
)

ament_export_dependencies(rosidl_default_runtime)
ament_package()
