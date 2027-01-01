#ifndef NETJEEP_SERVER_H
#define NETJEEP_SERVER_H

#include "asio.hpp"

#include <memory>

#include "proxy_manager/manager.h"
#include "config/config.h"
#include "router/interface.h"
#include "common/context.h"

namespace core {
class Server {
public:
  explicit Server(Config::Config config);

  void run();
  void stop();
  asio::io_context &ctx();

private:
  Config::Config _config;

  asio::io_context _ctx;
  // todo: router?
  DialerManager _dialer_manager;
  std::unique_ptr<router::Router> _router;
  context::RuntimeContext _rt_ctx;

  AcceptorManager _accept_manager;
};
}

#endif //NETJEEP_SERVER_H
