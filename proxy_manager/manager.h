#ifndef NETJEEP_PROXY_MANAGER_H
#define NETJEEP_PROXY_MANAGER_H

#include <vector>
#include <unordered_map>
#include <utility>
#include <system_error>

#include "types.h"

using namespace std;

namespace asio {
class io_context;
}

namespace context {
struct RuntimeContext;
}

namespace Config {
struct Config;
}

class AcceptorManager {
public:
  explicit AcceptorManager(context::RuntimeContext &ctx, Config::Config &cfg);
  void init();

  void addAcceptable(const string &tag, acceptFunc ac);
  AcceptorManager *getAcceptor();
  void acceptAll();

  std::error_code registerProtocol(const std::string &name, AcceptorFactory factory);

private:
  context::RuntimeContext &_ctx;
  Config::Config &_cfg;

  vector<acceptFunc> _acceptor_holder;
  unordered_map<std::string, AcceptorFactory> _factories;
};

class DialerManager {
public:
  explicit DialerManager(Config::Config &cfg);
  void init();

  void addDialerBuilder(string tag, dialCoreBuilder builder);
  dialCore getDialCoreForHolder(const string &tag, ConnHolder *holder);
  dialCore getDefaultDialerForHolder(ConnHolder *holder);

  std::error_code registerProtocol(const std::string &name, DialerFactory factory);

private:
  Config::Config &_cfg;

  unordered_map<string, dialCoreBuilder> _tagged_dialer;
  dialCoreBuilder _default_builder;
  unordered_map<std::string, DialerFactory> _factories;
};

#endif
