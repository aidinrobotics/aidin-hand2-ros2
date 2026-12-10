// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0
#include "protocol.hpp"
#include "web_server.hpp"
#include <ament_index_cpp/get_package_share_directory.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <aidin_hand2_msgs/action/home.hpp>
#include <controller_manager_msgs/srv/list_controllers.hpp>
#include <controller_manager_msgs/srv/switch_controller.hpp>
#include <rcl_interfaces/srv/get_parameters.hpp>
#include <rcl_interfaces/srv/set_parameters_atomically.hpp>
#include <std_msgs/msg/string.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <map>

namespace dashboard {
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
using Trigger = std_srvs::srv::Trigger;
using Home = aidin_hand2_msgs::action::Home;
using List = controller_manager_msgs::srv::ListControllers;
using Switch = controller_manager_msgs::srv::SwitchController;
using Get = rcl_interfaces::srv::GetParameters;
using Set = rcl_interfaces::srv::SetParametersAtomically;
class Dashboard : public rclcpp::Node {
 public:
  Dashboard() : Node("aidin_hand2_dashboard") {
    const auto address = declare_parameter<std::string>("address", "127.0.0.1");
    const int port = declare_parameter<int>("port", 48762);
    if (port < 1 || port > 65535) throw std::invalid_argument("port must be in [1, 65535]");
    auto manager = declare_parameter<std::string>("controller_manager", "/controller_manager");
    if (!manager.empty() && manager.back() == '/') manager.pop_back();
    list_ = create_client<List>(manager + "/list_controllers");
    switch_ = create_client<Switch>(manager + "/switch_controller");
    for (const std::string side : {"left", "right"}) {
      auto &h = hands_[side];
      h.state["present"] = false;
      h.state["model_ready"] = false;
      h.state["controllers"]["fresh"] = false;
      for (const auto *op : {"run", "stop", "clear_fault"})
        h.triggers[op] = create_client<Trigger>("/" + side + "_hand_control/" + op);
      h.home = rclcpp_action::create_client<Home>(this, "/" + side + "_hand_control/home");
      h.set = create_client<Set>("/" + side + "_hand_control/set_parameters_atomically");
      h.model = create_client<Get>("/" + side + "_diagnostics_broadcaster/get_parameters");
      for (const auto &suffix : {"joint_position_controller", "joint_impedance_controller"})
        h.publishers[suffix] = create_publisher<sensor_msgs::msg::JointState>("/" + side + "_" + suffix + "/cmd", 1);
      h.config = create_subscription<aidin_hand2_msgs::msg::ControllerConfig>(
        "/" + side + "_controller_config_broadcaster/controller_config", rclcpp::QoS(1).transient_local(),
        [this, side](const aidin_hand2_msgs::msg::ControllerConfig &msg) { hands_[side].state["config"] = config(msg); });
    }
    description_ = create_subscription<std_msgs::msg::String>("/robot_description", rclcpp::QoS(1).transient_local(),
      [this](const std_msgs::msg::String &msg) {
        for (auto &[side, h] : hands_) h.state["launch"] = launch_values(msg.data, side);
      });
    logs_ = create_subscription<rcl_interfaces::msg::Log>("/rosout", rclcpp::QoS(1000).transient_local(),
      [this](const rcl_interfaces::msg::Log &msg) {
        for (auto &[side, h] : hands_) {
          if (!belongs_to(msg, side)) continue;
          Json row;
          row["seq"] = ::Json::UInt64(++log_seq_);
          row["sec"] = msg.stamp.sec;
          row["nanosec"] = msg.stamp.nanosec;
          row["level"] = msg.level;
          row["name"] = msg.name;
          row["message"] = msg.msg;
          h.logs.push_back(row);
          if (h.logs.size() > 500) h.logs.pop_front();
        }
      });
    server_ = std::make_unique<WebServer>(address, port,
      ament_index_cpp::get_package_share_directory("aidin_hand2_dashboard") + "/web");
    timer_ = create_wall_timer(50ms, [this] { tick(); });
    RCLCPP_INFO(get_logger(), "Dashboard: http://%s:%d", address.c_str(), port);
  }
 private:
  struct Hand {
    Json state;
    const Description *description = nullptr;
    Clock::time_point seen{}, model_requested{}, home_started{};
    std::deque<Json> logs;
    std::map<std::string, rclcpp::Client<Trigger>::SharedPtr> triggers;
    rclcpp::Client<Set>::SharedPtr set;
    rclcpp::Client<Get>::SharedPtr model;
    rclcpp_action::Client<Home>::SharedPtr home;
    std::map<std::string, rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr> publishers;
    rclcpp::Subscription<aidin_hand2_msgs::msg::Diagnostics>::SharedPtr diagnostics;
    rclcpp::Subscription<aidin_hand2_msgs::msg::ControllerConfig>::SharedPtr config;
    bool model_pending = false;
    bool home_pending = false;
    uint64_t home_generation = 0, home_client = 0;
    Json home_request;
    Clock::time_point home_deadline{};
  };
  struct Pending { Clock::time_point deadline; std::function<void()> timeout; };
  std::map<std::string, Hand> hands_;
  std::map<uint64_t, Pending> pending_;
  std::map<std::pair<uint64_t, std::string>, Clock::time_point> unlocked_;
  uint64_t pending_seq_ = 0, log_seq_ = 0;
  std::unique_ptr<WebServer> server_;
  rclcpp::Client<List>::SharedPtr list_;
  rclcpp::Client<Switch>::SharedPtr switch_;
  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr description_;
  rclcpp::Subscription<rcl_interfaces::msg::Log>::SharedPtr logs_;
  rclcpp::TimerBase::SharedPtr timer_;
  Clock::time_point listed_{}, list_requested_{};
  bool list_pending_ = false;
  Json previous_;
  std::map<std::string, uint64_t> last_log_;

  void reply(uint64_t client, const Json &request, bool ok, const std::string &message, Json data = Json()) {
    Json result;
    result["type"] = "result"; result["id"] = request["id"];
    result["ok"] = ok; result["message"] = message; result["data"] = std::move(data);
    server_->reply(client, encode(result));
  }
  template<class Service, class Callback>
  void call(typename rclcpp::Client<Service>::SharedPtr client,
            std::shared_ptr<typename Service::Request> request, Callback callback,
            std::function<void()> timeout) {
    const auto id = ++pending_seq_;
    auto future = client->async_send_request(request, [this, id, callback](typename rclcpp::Client<Service>::SharedFuture result) {
      if (!pending_.erase(id)) return;
      callback(result.get());
    });
    const auto request_id = future.request_id;
    pending_[id] = {Clock::now() + 5s, [client, request_id, timeout] {
      client->remove_pending_request(request_id); timeout();
    }};
  }
  void poll_controllers() {
    if (list_pending_ || !list_->service_is_ready()) return;
    list_pending_ = true;
    call<List>(list_, std::make_shared<List::Request>(), [this](auto response) {
      list_pending_ = false; listed_ = Clock::now();
      for (auto &[side, h] : hands_) {
        h.state["controllers"] = controller_state(response->controller, side);
        h.state["controllers"]["fresh"] = true;
      }
    }, [this] { list_pending_ = false; });
  }
  void tick() {
    const auto now = Clock::now();
    for (auto it = pending_.begin(); it != pending_.end();) {
      if (now < it->second.deadline) { ++it; continue; }
      auto timeout = std::move(it->second.timeout); it = pending_.erase(it); timeout();
    }
    for (auto it = unlocked_.begin(); it != unlocked_.end();)
      if (it->second < now) it = unlocked_.erase(it); else ++it;
    const bool watching = server_->clients() != 0;
    for (auto &[side, h] : hands_) {
      if (watching && !h.diagnostics) {
        h.diagnostics = create_subscription<aidin_hand2_msgs::msg::Diagnostics>(
          "/" + side + "_diagnostics_broadcaster/hand_diagnostics", rclcpp::QoS(1).best_effort(),
          [this, side](const aidin_hand2_msgs::msg::Diagnostics &msg) {
            auto &hand = hands_[side]; hand.seen = Clock::now();
            if (!hand.description) return;
            const auto converted = diagnostics(msg, *hand.description);
            for (const auto &key : converted.getMemberNames()) hand.state[key] = converted[key];
            if (msg.homing_state == 2 && hand.home_started == Clock::time_point{}) hand.home_started = Clock::now();
            if (msg.homing_state != 2) hand.home_started = {};
            bool timed_out = false;
            for (const auto &row : hand.state["actuators"])
              if (row["issue"].asString().find("TIMEOUT") != std::string::npos) timed_out = true;
            hand.state["home_timeout"] = msg.homing_state == 3 && timed_out &&
              (msg.error_code == 504 || hand.state["home_error_code"].asInt() == 504);
          });
      } else if (!watching) { h.diagnostics.reset(); h.state["present"] = false; }
      if (h.home_pending && now > h.home_deadline) {
        h.home_pending = false; ++h.home_generation;
        reply(h.home_client, h.home_request, false, "Home result timed out; check diagnostics before retrying");
      }
      if (now - h.seen > 2s) h.state["present"] = false;
      if (now - listed_ > 2s) h.state["controllers"]["fresh"] = false;
      if (h.home_started != Clock::time_point{})
        h.state["home_seconds"] = std::chrono::duration_cast<std::chrono::seconds>(now - h.home_started).count();
      if (watching && !h.model_pending && now - h.model_requested > 5s && h.model->service_is_ready()) {
        h.model_requested = now; h.model_pending = true;
        auto req = std::make_shared<Get::Request>(); req->names = {"hand_model"};
        call<Get>(h.model, req, [this, side](auto response) {
          auto &hand = hands_[side]; hand.model_pending = false;
          if (response->values.empty()) return;
          auto model = aidin_hand2::parse_hand_model(response->values[0].string_value);
          hand.state["model_ready"] = bool(model);
          if (model) {
            hand.description = &aidin_hand2::get_description(*model);
            hand.state["metadata"] = metadata(*hand.description);
          }
        }, [this, side] { hands_[side].model_pending = false; hands_[side].state["model_ready"] = false; });
      }
    }
    if (watching && now - list_requested_ >= 1s) { list_requested_ = now; poll_controllers(); }
    for (const auto &request : server_->requests()) {
      try { handle(request.client, decode(request.body)); }
      catch (const std::exception &e) { reply(request.client, Json(), false, e.what()); }
    }
    if (!watching) return;
    Json full, updates;
    full["type"] = "state"; updates["type"] = "patch";
    for (auto &[side, h] : hands_) {
      h.state["alert_message"] = "";
      const int alert = h.state["alert"].asInt();
      if (alert) {
        const int code = h.state["error_code"].asInt();
        const auto tag = "[E" + std::to_string(code) + "]";
        h.state["alert_message"] = code ? "Error E" + std::to_string(code) : (alert == 1 ? "Warning" : "Error");
        for (auto it = h.logs.rbegin(); it != h.logs.rend(); ++it)
          if ((*it)["level"].asInt() >= 30 && (!code || (*it)["message"].asString().find(tag) != std::string::npos)) {
            // The SDK appends a Diagnostics block after the first line, which the alert leaves out
            const std::string text = (*it)["message"].asString();
            h.state["alert_message"] = text.substr(0, text.find('\n')); break;
          }
      }
      full["hands"][side] = h.state;
      full["hands"][side]["logs"] = Json(::Json::arrayValue);
      for (const auto &row : h.logs) full["hands"][side]["logs"].append(row);
      auto delta = diff(previous_[side], h.state);
      const auto last_seq = last_log_[side];
      for (const auto &row : h.logs) if (row["seq"].asUInt64() > last_seq) delta["logs"].append(row);
      if (!delta.empty()) updates["hands"][side] = delta;
      previous_[side] = h.state;
      last_log_[side] = h.logs.empty() ? 0 : h.logs.back()["seq"].asUInt64();
    }
    server_->snapshot(encode(full), updates.isMember("hands") ? encode(updates) : "");
  }
  void handle(uint64_t client, const Json &req) {
    if (!req.isObject() || !req["id"].isUInt64() || !req["op"].isString() || !req["side"].isString())
      throw std::invalid_argument("Request requires id, op and side");
    const auto side = req["side"].asString(), op = req["op"].asString();
    if (!hands_.count(side)) { reply(client, req, false, "Unknown hand"); return; }
    auto &h = hands_.at(side);
    const auto fail = [this, client, req](std::string message) { reply(client, req, false, message); };
    const auto timeout = [fail] { fail("ROS request timed out; check the hand state before retrying"); };
    if (op == "get_log") {
      Json rows(::Json::arrayValue); for (const auto &row : h.logs) rows.append(row);
      reply(client, req, true, "", rows); return;
    }
    if (op == "unlock") {
      if (!allowed(h.state, "pose")) { fail("Check pose is unavailable"); return; }
      unlocked_[{client, side}] = Clock::now() + 10s;
      reply(client, req, true, ""); return;
    }
    if (op == "set_parameters") { set_parameters(client, req, h); return; }
    if (!allowed(h.state, op)) { fail("Operation is unavailable in the current hand or controller state"); return; }
    if (h.triggers.count(op)) {
      auto service = h.triggers[op];
      if (!service->service_is_ready()) { fail("Hand service is unavailable"); return; }
      call<Trigger>(service, std::make_shared<Trigger::Request>(), [this, client, req](auto response) {
        Json data; data["logged"] = true;
        reply(client, req, response->success, response->message, data);
      }, timeout);
    } else if (op == "home") {
      if (h.home_pending || !h.home->action_server_is_ready()) { fail("Home is busy or unavailable"); return; }
      h.home_pending = true;
      h.home_client = client; h.home_request = req; h.home_deadline = Clock::now() + 175s;
      h.state["home_error_code"] = 0;
      const auto generation = ++h.home_generation;
      auto options = rclcpp_action::Client<Home>::SendGoalOptions();
      options.goal_response_callback = [this, side, client, req, generation](auto goal) {
        if (hands_[side].home_generation != generation) return;
        if (!goal) { hands_[side].home_pending = false; reply(client, req, false, "Home request was rejected"); }
      };
      options.result_callback = [this, side, client, req, generation](const auto &result) {
        auto &hand = hands_[side];
        if (hand.home_generation != generation) return;
        hand.home_pending = false;
        hand.state["home_error_code"] = result.result ? result.result->error_code : 0;
        bool timed_out = false;
        for (const auto &row : hand.state["actuators"])
          if (row["issue"].asString().find("TIMEOUT") != std::string::npos) timed_out = true;
        hand.state["home_timeout"] = result.result && result.result->error_code == 504 && timed_out;
        Json data; data["logged"] = bool(result.result);
        reply(client, req, result.result && result.result->success,
          result.result ? result.result->message : "Home action ended without a result", data);
      };
      h.home->async_send_goal(Home::Goal(), options);
    } else if (op == "pose") {
      if (unlocked_[{client, side}] < Clock::now()) { fail("Unlock Check pose first"); return; }
      if (!req["pose"].isString()) { fail("Missing pose name"); return; }
      auto message = pose(*h.description, side, req["pose"].asString());
      message.header.stamp = now();
      h.publishers.at(h.state["controllers"]["active"].asString())->publish(message);
      reply(client, req, true, "");
    } else if (op == "switch_controller") {
      const auto target = req.get("controller", "").asString();
      if (std::find(controllers.begin(), controllers.end(), target) == controllers.end()) { fail("Unknown controller"); return; }
      // Refresh the graph immediately before switching, including ownership by customer controllers.
      if (!list_->service_is_ready() || !switch_->service_is_ready()) { fail("Controller manager is unavailable"); return; }
      call<List>(list_, std::make_shared<List::Request>(), [this, side, target, client, req, timeout](auto response) {
        auto &hand = hands_[side]; hand.state["controllers"] = controller_state(response->controller, side);
        hand.state["controllers"]["fresh"] = true;
        if (!allowed(hand.state, "switch_controller")) { reply(client, req, false, "Controller is chained"); return; }
        auto command = std::make_shared<Switch::Request>();
        const auto active = hand.state["controllers"]["active"].asString();
        if (active == target) { reply(client, req, true, ""); return; }
        command->activate_controllers = {side + "_" + target};
        if (!active.empty()) command->deactivate_controllers = {side + "_" + active};
        command->strictness = Switch::Request::STRICT; command->timeout.sec = 3;
        call<Switch>(switch_, command, [this, client, req](auto result) {
          reply(client, req, result->ok, result->ok ? "" : "Controller switch was rejected"); poll_controllers();
        }, timeout);
      }, timeout);
    }
  }
  void set_parameters(uint64_t client, const Json &req, Hand &h) {
    const auto fail = [this, client, req](std::string text) { reply(client, req, false, text); };
    if (!h.state["present"].asBool() || !h.set->service_is_ready()) { fail("Hand parameters are unavailable"); return; }
    const std::map<std::string, std::vector<std::string>> groups = {
      {"common", {"max_effort", "workspace_clamp"}},
      {"joint_position", {"joint_position.filter_enabled", "joint_position.cutoff_freq", "joint_position.deadband"}},
      {"joint_impedance", {"joint_impedance.stiffness", "joint_impedance.filter_enabled", "joint_impedance.cutoff_freq"}}};
    const auto group = groups.find(req.get("group", "").asString());
    const auto &values = req["values"];
    if (group == groups.end() || !values.isObject() || values.size() != group->second.size()) { fail("Invalid parameter group"); return; }
    auto command = std::make_shared<Set::Request>();
    for (const auto &name : group->second) {
      if (!values.isMember(name)) { fail("Incomplete parameter group"); return; }
      const auto &v = values[name];
      rcl_interfaces::msg::Parameter p; p.name = name;
      if (name == "workspace_clamp") {
        if (v != "nearest" && v != "preserve_flexion") { fail("Invalid workspace clamp"); return; }
        p.value.type = 4; p.value.string_value = v.asString();
      } else if (name.find("filter_enabled") != std::string::npos) {
        if (!v.isBool()) { fail("Filter must be a boolean"); return; }
        p.value.type = 1; p.value.bool_value = v.asBool();
      } else if (name == "max_effort" || name == "joint_impedance.stiffness") {
        const size_t count = h.description ? (name == "max_effort" ? h.description->actuator_count : h.description->active_joint_count) : 0;
        if (!v.isArray() || !count || v.size() != count) { fail("Parameter array has the wrong length"); return; }
        p.value.type = 8;
        for (const auto &n : v) {
          if (!n.isNumeric() || !std::isfinite(n.asDouble()) || n.asDouble() < 0 || n.asDouble() > (name == "max_effort" ? 2000 : 1)) {
            fail("Parameter array contains an invalid value"); return;
          }
          p.value.double_array_value.push_back(n.asDouble());
        }
      } else {
        if (!v.isNumeric() || !std::isfinite(v.asDouble()) || v.asDouble() < 0) { fail("Invalid numeric parameter"); return; }
        p.value.type = 3; p.value.double_value = v.asDouble();
      }
      command->parameters.push_back(p);
    }
    call<Set>(h.set, command, [this, client, req](auto response) {
      reply(client, req, response->result.successful, response->result.reason);
    }, [fail] { fail("Parameter request timed out; verify the current values before retrying"); });
  }
};
}  // namespace dashboard
int main(int argc, char **argv) {
  rclcpp::init(argc, argv);
  try { rclcpp::spin(std::make_shared<dashboard::Dashboard>()); }
  catch (const std::exception &e) {
    RCLCPP_ERROR(rclcpp::get_logger("aidin_hand2_dashboard"), "%s", e.what());
    rclcpp::shutdown(); return 1;
  }
  rclcpp::shutdown(); return 0;
}
