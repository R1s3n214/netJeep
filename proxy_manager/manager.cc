#include "manager.h"

#include <memory>
#include <functional>
#include <iostream>
#include <cstdlib>

#include "asio.hpp"

#include "connection/protocol.h"
#include "connection/conn_holder.h"
#include "config/config.h"

using namespace std;
using namespace asio;

extern Config::Config global_config;

// asio::io_context *AcceptorManager::_ctx = new io_context;
// vector<acceptFunc> AcceptorManager::_acceptor_holder;
// unordered_map<string, dialCoreBuilder> DialerManager::_tagged_dialer;
// dialCoreBuilder DialerManager::_default_builder;
//
// unordered_map<std::string, AcceptorFactory> AcceptorManager::_factories;
// unordered_map<std::string, DialerFactory> DialerManager::_factories;

AcceptorManager::AcceptorManager(asio::io_context &ctx) {
  _ctx = &ctx;
}

void AcceptorManager::init() {
  try {
    for (Config::Acceptor &ac: global_config.acceptors) {
      auto h = _factories.find(ac.protocol);
      if (h == _factories.end()) {
        throw std::runtime_error("unknown protocol");
      }
      addAcceptable(ac.tag, h->second(*_ctx, ac));
    }
  } catch (exception &e) {
    cerr << "init config file error: in acceptors" << endl;
    cerr << e.what() << endl;
    exit(1);
  }
}

void AcceptorManager::addAcceptable(const string &tag, acceptFunc ac) {
  cout << "acceptor: " << tag << " added" << endl;
  _acceptor_holder.emplace_back(std::move(ac));
}

AcceptorManager *AcceptorManager::getAcceptor() {
  return nullptr;
}

std::error_code AcceptorManager::registerProtocol(const std::string &name, AcceptorFactory factory) {
  // todo:
  _factories[name] = std::move(factory);
  return {};
}

void AcceptorManager::acceptAll() {
  for (auto &accept: _acceptor_holder)
    accept();
  _ctx->run();
}

DialerManager::DialerManager() = default;

void DialerManager::init() {
  global_dialer_manager = this;
  try {
    for (Config::Dialer &d: global_config.dialers) {
      auto h = _factories.find(d.protocol);
      if (h == _factories.end()) {
        throw std::runtime_error("unknown protocol");
      }
      addDialerBuilder(d.tag, h->second(d));
    }
    if (global_config.dialers.size() == 0) {
      throw std::runtime_error("no dialer");
    }
    _default_builder = _tagged_dialer[global_config.dialers[0].tag];
  } catch (exception &e) {
    cerr << "init config file error: in dialers" << endl;
    cerr << e.what() << endl;
    exit(1);
  }
}

void DialerManager::addDialerBuilder(string tag, dialCoreBuilder builder) {
  cout << "dialer: " << tag << " added" << endl;
  _tagged_dialer[std::move(tag)] = std::move(builder);
}

dialCore DialerManager::getDialCoreForHolder(const string &tag, ConnHolder *holder) {
  if (_tagged_dialer.count(tag))
    return _tagged_dialer[tag](holder);
  return getDefaultDialerForHolder(holder);
}

dialCore DialerManager::getDefaultDialerForHolder(ConnHolder *holder) {
  return _default_builder(holder);
}

std::error_code DialerManager::registerProtocol(const std::string &name, DialerFactory factory) {
  // todo:
  _factories[name] = std::move(factory);
  return {};
}
