#ifndef NETJEEP_INIT_H
#define NETJEEP_INIT_H

#include "asio.hpp"

#include "config/config.h"
#include "proxy_manager/manager.h"
#include "proxy/registry.h"

const char *global_config_path;
Config::Config global_config;

void init(AcceptorManager &am, DialerManager &dm) {
  try {
    global_config = Config::loadConfig(global_config_path);
  } catch (const std::exception &e) {
    std::cerr << "config file format error" << std::endl;
    std::cerr << e.what() << std::endl;
    exit(1);
  }
  proxy::registerBuiltinProtocol(am, dm);
  am.init();
  dm.init();
}

static int f = []() {
  return 0;
}();

#endif
