// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0
#include "protocol.hpp"
#include <aidin_hand2/types/diagnostics.hpp>
#include <tinyxml2.h>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace dashboard {
std::string encode(const Json &value) {
  ::Json::StreamWriterBuilder writer;
  writer["indentation"] = "";
  return ::Json::writeString(writer, value);
}
Json decode(const std::string &text) {
  ::Json::CharReaderBuilder builder;
  builder["rejectDupKeys"] = true;
  builder["failIfExtra"] = true;
  builder["stackLimit"] = 32;
  std::unique_ptr<::Json::CharReader> reader(builder.newCharReader());
  Json value;
  std::string error;
  if (!reader->parse(text.data(), text.data() + text.size(), &value, &error))
    throw std::invalid_argument("Invalid JSON request");
  return value;
}
Json diff(const Json &before, const Json &after) {
  Json result(::Json::objectValue);
  for (const auto &key : before.getMemberNames())
    if (!after.isMember(key)) result[key] = Json();
  for (const auto &key : after.getMemberNames()) {
    if (before[key] == after[key]) continue;
    if (before[key].isObject() && after[key].isObject()) result[key] = diff(before[key], after[key]);
    else result[key] = after[key];
  }
  return result;
}
Json metadata(const Description &d) {
  Json out;
  out["model"] = aidin_hand2::to_string(d.model);
  for (const auto &name : d.actuator_names) out["actuator_names"].append(name);
  for (auto i : d.active_joints) out["joint_names"].append(d.joint_names.at(i));
  return out;
}
Json diagnostics(const aidin_hand2_msgs::msg::Diagnostics &m, const Description &d) {
  Json out;
  out["present"] = true;
  out["lifecycle"] = m.lifecycle;
  out["homing_state"] = m.homing_state;
  out["alert"] = m.alert;
  out["error_code"] = m.error_code;
  out["rejected"] = ::Json::UInt64(m.rejected_command_count);
  out["loop"]["cycles"] = ::Json::UInt64(m.loop_health.cycles);
  out["loop"]["misses"] = ::Json::UInt64(m.loop_health.deadline_misses);
  out["loop"]["period"] = std::isfinite(m.loop_health.period_ms) ? Json(m.loop_health.period_ms) : Json();
  out["loop"]["compute"] = std::isfinite(m.loop_health.compute_ms) ? Json(m.loop_health.compute_ms) : Json();
  static const char *issues[] = {"", "NO_RESPONSE", "ENABLE_TIMEOUT", "ERROR_LIMIT_REACHED",
    "STOP_UNCONFIRMED", "HOMING_ENABLE_TIMEOUT", "HOMING_DISABLE_TIMEOUT", "HOMING_RE_ENABLE_TIMEOUT",
    "HOMING_SET_HOME_ERROR", "HOMING_SET_HOME_TIMEOUT", "ERROR_CLEAR_FAILED"};
  out["actuators"] = Json(::Json::objectValue);
  for (size_t i = 0; i < m.actuator_health.size(); ++i) {
    const auto &a = m.actuator_health[i];
    auto &row = out["actuators"][std::to_string(i)];
    row["name"] = i < d.actuator_names.size() ? d.actuator_names[i] : std::to_string(i);
    row["enabled"] = a.enabled;
    row["issue"] = a.issue < std::size(issues) ? issues[a.issue] : "UNKNOWN";
    row["error"] = a.actuator_error_code ? aidin_hand2::to_string(
      static_cast<aidin_hand2::ActuatorErrorCode>(a.actuator_error_code)) : "";
  }
  out["comms"] = Json(::Json::objectValue);
  const auto rows = [&](const auto &names, const auto &statuses, const auto &intervals, bool tx) {
    for (size_t i = 0; i < statuses.size(); ++i) {
      auto &row = out["comms"][(tx ? "tx" : "rx") + std::to_string(i)];
      row["name"] = i < names.size() ? names[i] : std::to_string(i);
      row["transmit"] = tx;
      row["status"] = statuses[i];
      row["ms"] = i < intervals.size() && statuses[i] == 1 && std::isfinite(intervals[i]) ?
        Json(intervals[i]) : Json();
    }
  };
  rows(d.receive_names, m.comms_health.receive_status, m.comms_health.receive_interval_ms, false);
  rows(d.transmit_names, m.comms_health.transmit_status, m.comms_health.transmit_interval_ms, true);
  return out;
}
Json config(const aidin_hand2_msgs::msg::ControllerConfig &m) {
  Json out;
  out["max_effort"] = Json(::Json::arrayValue);
  for (auto v : m.max_effort) out["max_effort"].append(v);
  out["workspace_clamp"] = m.workspace_clamp == 1 ? "nearest" : "preserve_flexion";
  out["joint_position.filter_enabled"] = m.joint_position.filter_enabled;
  out["joint_position.cutoff_freq"] = m.joint_position.cutoff_freq;
  out["joint_position.deadband"] = m.joint_position.deadband;
  out["joint_impedance.stiffness"] = Json(::Json::arrayValue);
  for (auto v : m.joint_impedance.stiffness) out["joint_impedance.stiffness"].append(v);
  out["joint_impedance.filter_enabled"] = m.joint_impedance.filter_enabled;
  out["joint_impedance.cutoff_freq"] = m.joint_impedance.cutoff_freq;
  return out;
}
Json controller_state(const std::vector<controller_manager_msgs::msg::ControllerState> &list,
                      const std::string &side) {
  Json out;
  out["active"] = "";
  out["chained_by"] = "";
  out["broadcasters"] = 0;
  out["available"] = Json(::Json::arrayValue);
  for (const auto &c : list) {
    for (const auto &suffix : controllers) {
      if (c.name != side + "_" + suffix) continue;
      out["available"].append(suffix);
      if (c.state == "active") out["active"] = suffix;
      if (c.is_chained) out["chained_by"] = "another controller";
      for (const auto &owner : list) {
        if (owner.state != "active") continue;
        for (const auto &connection : owner.chain_connections)
          if (connection.name == c.name) out["chained_by"] = owner.name;
        for (const auto &interface : owner.claimed_interfaces)
          if (interface.rfind(c.name + "/", 0) == 0) out["chained_by"] = owner.name;
      }
    }
    for (const auto &suffix : {"hand_state_broadcaster", "diagnostics_broadcaster", "controller_config_broadcaster"})
      if (c.name == side + "_" + suffix && c.state == "active")
        out["broadcasters"] = out["broadcasters"].asInt() + 1;
  }
  return out;
}
Json launch_values(const std::string &xml, const std::string &side) {
  tinyxml2::XMLDocument doc;
  Json out;
  if (doc.Parse(xml.c_str()) != tinyxml2::XML_SUCCESS) return out;
  auto *robot = doc.FirstChildElement("robot");
  if (!robot) return out;
  for (auto *control = robot->FirstChildElement("ros2_control"); control;
       control = control->NextSiblingElement("ros2_control")) {
    if (!control->Attribute("name") || control->Attribute("name") != side + "_hand_control") continue;
    auto *hardware = control->FirstChildElement("hardware");
    if (!hardware) continue;
    for (auto *param = hardware->FirstChildElement("param"); param; param = param->NextSiblingElement("param")) {
      if (!param->Attribute("name") || !param->GetText()) continue;
      const std::string name = param->Attribute("name");
      if (name == "connection_mode" || name == "auto_home" || name == "actuator_safety_policy" || name == "tactile_safety_policy")
        out[name] = param->GetText();
    }
  }
  return out;
}
bool belongs_to(const rcl_interfaces::msg::Log &log, const std::string &side) {
  const auto node = log.name.substr(log.name.find_last_of("/.") + 1);
  if (node == side + "_hand_control") return true;
  const auto ends_with = [&node](const std::string &suffix) {
    return node.size() >= suffix.size() && node.compare(node.size() - suffix.size(), suffix.size(), suffix) == 0;
  };
  if (node.rfind(side + "_", 0) == 0 && (ends_with("_controller") || ends_with("_broadcaster"))) return true;
  if (node == "controller_manager") {
    for (const auto &c : controllers) if (log.msg.find(side + "_" + c) != std::string::npos) return true;
    for (const auto *c : {"hand_state_broadcaster", "diagnostics_broadcaster", "controller_config_broadcaster"})
      if (log.msg.find(side + "_" + c) != std::string::npos) return true;
  }
  return false;
}
bool allowed(const Json &hand, const std::string &op) {
  if (!hand["present"].asBool()) return false;
  const int state = hand["lifecycle"].asInt();
  if (op == "run") return state == 1;
  if (op == "stop") return state == 2;
  if (op == "clear_fault") return state == 1 || state == 3;
  if (op == "home") return (state == 1 || state == 2) && hand["homing_state"].asInt() != 2;
  if (op == "pose") {
    const auto &control = hand["controllers"];
    return state == 2 && hand["homing_state"].asInt() == 1 && hand["model_ready"].asBool() &&
      control["fresh"].asBool() && control["chained_by"].asString().empty() &&
      (control["active"] == "joint_position_controller" || control["active"] == "joint_impedance_controller");
  }
  if (op == "switch_controller") return hand["controllers"]["fresh"].asBool() &&
    hand["controllers"]["chained_by"].asString().empty();
  return false;
}
sensor_msgs::msg::JointState pose(const Description &d, const std::string &side, const std::string &name) {
  if (name != "zero" && name != "v") throw std::invalid_argument("Unknown check pose");
  const std::map<std::string, double> degrees = {{"thumb_joint0",90},{"thumb_joint3",70},
    {"index_joint1",-15},{"middle_joint1",15},{"ring_joint2",90},{"ring_joint3",80},
    {"baby_joint2",90},{"baby_joint3",80}};
  sensor_msgs::msg::JointState out;
  for (auto i : d.active_joints) {
    const auto &joint = d.joint_names.at(i);
    out.name.push_back(side + "_" + joint);
    auto it = degrees.find(joint);
    out.position.push_back(name == "v" && it != degrees.end() ? it->second * std::acos(-1) / 180 : 0);
  }
  return out;
}
}  // namespace dashboard
