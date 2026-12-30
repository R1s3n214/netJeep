#ifndef NETJEEP_PROXY_TYPES_H
#define NETJEEP_PROXY_TYPES_H

#include <functional>

#include "common/types.h"
#include "proxy/interface.h"

using acceptFunc = std::function<void()>;
using dialCore = std::pair<proxy::DialStrategyPtr, NetAddress *>;
using dialCoreBuilder = std::function<dialCore(ConnHolder *)>;

#endif
