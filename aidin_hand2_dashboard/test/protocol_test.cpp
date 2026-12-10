#include "protocol.hpp"
#include <gtest/gtest.h>
#include <limits>
using namespace dashboard;
TEST(Protocol, DiffSendsOnlyChangedRows) {
  auto before = decode(R"({"actuators":{"0":{"enabled":true},"1":{"enabled":true}},"lifecycle":2})");
  auto after = before; after["actuators"]["1"]["enabled"] = false;
  EXPECT_EQ(encode(diff(before, after)), R"({"actuators":{"1":{"enabled":false}}})");
}
TEST(Protocol, RejectMalformedRequests) {
  EXPECT_THROW(decode("{\"x\":1,\"x\":2}"), std::invalid_argument);
  EXPECT_THROW(decode("{} trailing"), std::invalid_argument);
}
TEST(Protocol, DiagnosticsPreservesHealthAndNullIntervals) {
  aidin_hand2_msgs::msg::Diagnostics msg;
  msg.lifecycle = 3; msg.error_code = 507; msg.alert = 2;
  msg.actuator_health.resize(1); msg.actuator_health[0].actuator_error_code = 0x2310;
  msg.actuator_health[0].issue = 3;
  msg.comms_health.receive_status = {2};
  msg.comms_health.receive_interval_ms = {std::numeric_limits<float>::quiet_NaN()};
  auto out = diagnostics(msg, aidin_hand2::get_description(aidin_hand2::HandModel::Gen2));
  EXPECT_EQ(out["actuators"]["0"]["error"], "OverCurrentError");
  EXPECT_EQ(out["actuators"]["0"]["issue"], "ERROR_LIMIT_REACHED");
  EXPECT_TRUE(out["comms"]["rx0"]["ms"].isNull());
  EXPECT_EQ(out["error_code"], 507);
}
TEST(Protocol, FiltersLogsBySideAndExactNode) {
  rcl_interfaces::msg::Log msg;
  msg.name = "left_hand_control"; EXPECT_TRUE(belongs_to(msg, "left")); EXPECT_FALSE(belongs_to(msg, "right"));
  msg.name = "controller_manager"; msg.msg = "Activated right_joint_position_controller";
  EXPECT_FALSE(belongs_to(msg, "left")); EXPECT_TRUE(belongs_to(msg, "right"));
  msg.name = "left_diagnostics_broadcaster"; EXPECT_TRUE(belongs_to(msg, "left"));
  msg.name = "left_other"; EXPECT_FALSE(belongs_to(msg, "left"));
  msg.name = "unrelated"; EXPECT_FALSE(belongs_to(msg, "left"));
}
TEST(Protocol, PoseUsesNamedActiveJointsForBothModels) {
  for (const auto model : {aidin_hand2::HandModel::Gen2, aidin_hand2::HandModel::Gen2B}) {
    const auto &d = aidin_hand2::get_description(model);
    auto v = pose(d, "left", "v");
    EXPECT_EQ(v.position.size(), d.active_joint_count);
    EXPECT_EQ(v.name.front(), "left_thumb_joint0");
    EXPECT_NEAR(v.position.front(), 1.57079632679, 1e-9);
    for (auto value : pose(d, "right", "zero").position) EXPECT_DOUBLE_EQ(value, 0);
  }
}
TEST(Protocol, ChainedControllersDisableSwitchAndPose) {
  auto hand = decode(R"({"present":true,"model_ready":true,"lifecycle":2,"homing_state":1,"controllers":{"fresh":true,"active":"joint_position_controller","chained_by":""}})");
  EXPECT_TRUE(allowed(hand, "pose")); EXPECT_TRUE(allowed(hand, "stop")); EXPECT_FALSE(allowed(hand, "run"));
  hand["controllers"]["chained_by"] = "customer";
  EXPECT_FALSE(allowed(hand, "pose")); EXPECT_FALSE(allowed(hand, "switch_controller"));
  hand["present"] = false; EXPECT_FALSE(allowed(hand, "stop"));
}
TEST(Protocol, FindsCustomerChainWithoutTouchingOtherHand) {
  std::vector<controller_manager_msgs::msg::ControllerState> list(2);
  list[0].name = "left_joint_position_controller"; list[0].state = "active";
  list[1].name = "customer"; list[1].state = "active";
  list[1].claimed_interfaces = {"left_joint_position_controller/left_thumb_joint0/position"};
  EXPECT_EQ(controller_state(list, "left")["chained_by"], "customer");
  EXPECT_EQ(controller_state(list, "right")["chained_by"], "");
}
TEST(Protocol, ReadsOnlyHardwareLaunchValuesForSelectedSide) {
  auto xml = R"(<robot><ros2_control name="left_hand_control"><hardware><param name="auto_home">true</param><param name="connection_mode">tactile_included</param><param name="secret">ignore</param></hardware></ros2_control></robot>)";
  EXPECT_EQ(launch_values(xml, "left")["auto_home"], "true");
  EXPECT_FALSE(launch_values(xml, "left").isMember("secret"));
  EXPECT_TRUE(launch_values(xml, "right").isNull());
}

TEST(Protocol, DiffRemovesOldModelRows) {
  auto before = decode(R"({"comms":{"rx0":{"status":1},"rx1":{"status":1}}})");
  auto after = decode(R"({"comms":{"rx0":{"status":1}}})");
  EXPECT_TRUE(diff(before, after)["comms"].isMember("rx1"));
  EXPECT_TRUE(diff(before, after)["comms"]["rx1"].isNull());
}
