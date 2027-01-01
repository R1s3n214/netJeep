#include "server.h"

#include "asio.hpp"

#include "config/config.h"
#include "proxy/registry.h"
#include "router/router.h"

core::Server::Server(Config::Config config)
  : _config(std::move(config)),
    _dialer_manager(_config),
    _router(new router::DefaultRouter(_dialer_manager) /* todo: config router from cfg */),
    _rt_ctx(_ctx, *_router),
    _accept_manager(_rt_ctx, _config) {
  proxy::registerBuiltinProtocol(_accept_manager, _dialer_manager);
  _dialer_manager.init();
  _accept_manager.init();
}

void core::Server::run() {
  asio::signal_set signal_set(_ctx);
  signal_set.add(SIGINT);
  signal_set.add(SIGTERM);
  signal_set.async_wait([&](const error_code error, int signum) {
    stop();
  });
  _accept_manager.acceptAll();
}

void core::Server::stop() {
  _ctx.stop();
}

asio::io_context &core::Server::ctx() {
  return _ctx;
}
