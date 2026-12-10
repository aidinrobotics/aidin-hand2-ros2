// Copyright (c) AIDIN ROBOTICS Inc.
// SPDX-License-Identifier: Apache-2.0
#include "web_server.hpp"
#include <App.h>
#include <arpa/inet.h>
#include <chrono>
#include <fstream>
#include <map>
#include <stdexcept>

namespace dashboard {
WebServer::WebServer(std::string address, int port, std::string root) {
  thread_ = std::thread([this, address, port, root] { run(address, port, root); });
  while (!ready_) std::this_thread::sleep_for(std::chrono::milliseconds(1));
  if (ready_ < 0) {
    thread_.join();
    throw std::runtime_error("Cannot listen on dashboard address/port");
  }
}
WebServer::~WebServer() {
  stopping_ = true;
  if (thread_.joinable()) thread_.join();
}
std::vector<WebRequest> WebServer::requests() {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<WebRequest> out(requests_.begin(), requests_.end());
  requests_.clear();
  return out;
}
void WebServer::snapshot(std::string full, std::string update) {
  std::lock_guard<std::mutex> lock(mutex_);
  full_ = std::move(full);
  // Bound lag without dropping a delta needed to reconstruct the current state.
  if (updates_.size() >= 16) { updates_.clear(); updates_.push_back(full_); }
  else if (!update.empty()) updates_.push_back(std::move(update));
}
void WebServer::reply(uint64_t client, std::string message) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (replies_.size() < 256) replies_.emplace_back(client, std::move(message));
}
void WebServer::run(std::string address, int port, std::string root) {
  struct Client { uint64_t id; };
  using Socket = uWS::WebSocket<false, true, Client>;
  std::map<uint64_t, Socket *> sockets;
  uint64_t next_id = 0;
  us_listen_socket_t *listener = nullptr;
  uWS::App app;
  const auto valid_host = [address](std::string host) {
    const auto colon = host.find(':');
    if (colon != std::string::npos) host.resize(colon);
    if (host == "localhost" || host == "127.0.0.1") return true;
    if (address == "127.0.0.1") return false;
    in_addr parsed{};
    return inet_pton(AF_INET, host.c_str(), &parsed) == 1 && (address == "0.0.0.0" || host == address);
  };
  uWS::App::WebSocketBehavior<Client> behavior;
  behavior.maxPayloadLength = 16384;
  behavior.idleTimeout = 32;
  behavior.maxBackpressure = 256 * 1024;
  behavior.closeOnBackpressureLimit = true;
  behavior.upgrade = [&](auto *response, auto *request, auto *context) {
    const std::string host(request->getHeader("host"));
    const std::string origin(request->getHeader("origin"));
    if (!valid_host(host) || origin != "http://" + host) {
      response->writeStatus("403 Forbidden")->end("Origin is not allowed");
      return;
    }
    response->template upgrade<Client>({++next_id}, request->getHeader("sec-websocket-key"),
      request->getHeader("sec-websocket-protocol"), request->getHeader("sec-websocket-extensions"), context);
  };
  behavior.open = [&](Socket *ws) {
    sockets[ws->getUserData()->id] = ws;
    clients_ = sockets.size();
    std::string full;
    { std::lock_guard<std::mutex> lock(mutex_); full = full_; }
    ws->send(full, uWS::OpCode::TEXT);
  };
  behavior.message = [&](Socket *ws, std::string_view body, uWS::OpCode code) {
    if (code != uWS::OpCode::TEXT) { ws->end(1003); return; }
    std::lock_guard<std::mutex> lock(mutex_);
    if (requests_.size() < 128) requests_.push_back({ws->getUserData()->id, std::string(body)});
    else ws->end(1013, "Dashboard is busy");
  };
  behavior.close = [&](Socket *ws, int, std::string_view) {
    sockets.erase(ws->getUserData()->id);
    clients_ = sockets.size();
  };
  app.ws<Client>("/ws", std::move(behavior));
  const std::map<std::string, std::string> files = {
    {"/", "text/html; charset=utf-8"}, {"/index.html", "text/html; charset=utf-8"},
    {"/dashboard.css", "text/css"}, {"/dashboard.js", "text/javascript"},
    {"/assets/logo.png", "image/png"}, {"/assets/ibm-plex-sans.woff2", "font/woff2"}};
  std::map<std::string, std::string> contents;
  for (const auto &file : files) {
    std::ifstream input(root + (file.first == "/" ? "/index.html" : file.first), std::ios::binary);
    contents[file.first] = std::string(std::istreambuf_iterator<char>(input), {});
  }
  app.get("/*", [&](auto *response, auto *request) {
    const std::string path(request->getUrl());
    if (!valid_host(std::string(request->getHeader("host")))) {
      response->writeStatus("403 Forbidden")->end(); return;
    }
    auto it = files.find(path);
    if (it == files.end() || contents[path].empty()) { response->writeStatus("404 Not Found")->end(); return; }
    response->writeHeader("Content-Type", it->second)
      ->writeHeader("X-Content-Type-Options", "nosniff")
      ->writeHeader("Content-Security-Policy", "default-src 'self'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'")
      ->writeHeader("Cache-Control", "no-cache")->end(contents[path]);
  });
  app.listen(address, port, [&](auto *socket) { listener = socket; ready_ = socket ? 1 : -1; });
  if (!listener) return;
  auto *timer = us_create_timer(reinterpret_cast<us_loop_t *>(uWS::Loop::get()), 0, sizeof(std::function<void()> *));
  std::function<void()> tick = [&] {
    if (stopping_) {
      us_listen_socket_close(0, listener);
      while (!sockets.empty()) sockets.begin()->second->close();
      us_timer_close(timer);
      return;
    }
    std::deque<std::string> updates;
    std::deque<std::pair<uint64_t, std::string>> replies;
    { std::lock_guard<std::mutex> lock(mutex_); updates.swap(updates_); replies.swap(replies_); }
    // send() may close a slow connection, so advance before calling it.
    for (const auto &update : updates) {
      for (auto it = sockets.begin(); it != sockets.end();) {
        auto *ws = (it++)->second;
        ws->send(update, uWS::OpCode::TEXT);
      }
    }
    for (const auto &reply : replies) {
      const auto found = sockets.find(reply.first);
      if (found != sockets.end()) found->second->send(reply.second, uWS::OpCode::TEXT);
    }
  };
  *static_cast<std::function<void()> **>(us_timer_ext(timer)) = &tick;
  us_timer_set(timer, [](auto *t) { (**static_cast<std::function<void()> **>(us_timer_ext(t)))(); }, 50, 50);
  app.run();

}
}  // namespace dashboard
