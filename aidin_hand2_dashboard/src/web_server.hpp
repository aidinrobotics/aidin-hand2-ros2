// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <atomic>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace dashboard {
struct WebRequest { uint64_t client; std::string body; };
class WebServer {
 public:
  WebServer(std::string address, int port, std::string root);
  ~WebServer();
  WebServer(const WebServer &) = delete;
  WebServer &operator=(const WebServer &) = delete;
  size_t clients() const { return clients_; }
  std::vector<WebRequest> requests();
  void snapshot(std::string full, std::string update);
  void reply(uint64_t client, std::string message);
 private:
  void run(std::string address, int port, std::string root);
  std::thread thread_;
  std::mutex mutex_;
  std::deque<WebRequest> requests_;
  std::deque<std::pair<uint64_t, std::string>> replies_;
  std::string full_ = "{\"type\":\"state\",\"hands\":{}}";
  std::deque<std::string> updates_;
  std::atomic<size_t> clients_{0};
  std::atomic<bool> stopping_{false};
  std::atomic<int> ready_{0};
};
}  // namespace dashboard
