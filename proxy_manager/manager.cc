#include "manager.h"

#include <memory>
#include <functional>
#include <iostream>
#include <cstdlib>

#include "asio.hpp"

#include "connection/protocol.h"
#include "connection/conn_holder.h"
#include "config/config.h"
#include "common/context.h"

using namespace std;
using namespace asio;

AcceptorManager::AcceptorManager(context::RuntimeContext &ctx, Config::Config &cfg)
  : _ctx(ctx), _cfg(cfg) {
}

void AcceptorManager::init() {
  try {
    for (Config::Acceptor &ac: _cfg.acceptors) {
      auto h = _factories.find(ac.protocol);
      if (h == _factories.end()) {
        throw std::runtime_error("unknown protocol");
      }
      addAcceptable(ac.tag, h->second(_ctx, ac));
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
  _ctx.ctx.run();
}

DialerManager::DialerManager(Config::Config &cfg)
  : _cfg(cfg) {
}

void DialerManager::init() {
  try {
    for (Config::Dialer &d: _cfg.dialers) {
      auto h = _factories.find(d.protocol);
      if (h == _factories.end()) {
        throw std::runtime_error("unknown protocol");
      }
      addDialerBuilder(d.tag, h->second(d));
    }
    if (_cfg.dialers.size() == 0) {
      throw std::runtime_error("no dialer");
    }
    _default_builder = _tagged_dialer[_cfg.dialers[0].tag];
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
