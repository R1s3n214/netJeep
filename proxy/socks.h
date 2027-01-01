#ifndef NETJEEP_PROXY_SOCKS_H
#define NETJEEP_PROXY_SOCKS_H

#include "interface.h"

#include <cstdint>

#include <string>

#include "common/context.h"
#include "common/types.h"
#include "proxy_manager/types.h"

namespace Config {
struct Acceptor;
}

namespace context {
struct RuntimeContext;
}

namespace proxy::Socks {
/**
 * @brief AcceptSocks implements socks handshake of passive endpoints.
 *
 * @details https://en.wikipedia.org/wiki/SOCKS
 *
 */
class Acceptor : public AcceptStrategy {
public:
  ssize_t onInRead(ConnHolder *holder, InConn *in) override = 0;
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override = 0;

  static AcceptStrategyPtr startStat();

protected:
  void destroy() noexcept override;
};

class Negotiation : public Acceptor {
public:
  ssize_t onInRead(ConnHolder *holder, InConn *in) override;
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override;
  static AcceptStrategyPtr instance();

private:
  Negotiation() = default;
};

class ReqParse : public Acceptor {
public:
  ssize_t onInRead(ConnHolder *holder, InConn *in) override;
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override;
  static AcceptStrategyPtr instance();

private:
  ReqParse() = default;
};

class Established : public Acceptor {
public:
  ssize_t onInRead(ConnHolder *holder, InConn *in) override;
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override;
  static AcceptStrategyPtr instance();

private:
  Established() = default;
};

void acceptTCP(asio::ip::tcp::acceptor * ac, context::RuntimeContext & ctx);
acceptFunc acceptFuncFromConfig(context::RuntimeContext &ctx, const Config::Acceptor &a);
}

namespace Config {
struct SocksConfig {
  std::string address;
  uint16_t port{};
};
}

#endif
