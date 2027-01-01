#ifndef NETJEEP_PROXY_TYPES_H
#define NETJEEP_PROXY_TYPES_H

#include <optional>
#include <functional>

#include "asio.hpp"

#include "common/types.h"
#include "config/config.h"
#include "proxy/interface.h"

namespace context {
struct RuntimeContext;
}

using acceptFunc = std::function<void()>;
using dialCore = std::pair<proxy::DialStrategyPtr, std::optional<NetAddress>>;
using dialCoreBuilder = std::function<dialCore(ConnHolder *)>;

using AcceptorFactory = std::function<acceptFunc(context::RuntimeContext &, const Config::Acceptor &)>;
using DialerFactory = std::function<dialCoreBuilder(const Config::Dialer &)>;

#endif
