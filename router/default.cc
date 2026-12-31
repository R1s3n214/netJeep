#include "default.h"

#include "common/net.h"
#include "connection/conn_holder.h"
#include "connection/protocol.h"
#include "proxy_manager/manager.h"

out_p DefaultRouter::pickRoute(ConnHolder *holder, NetAddress &remote) {
  auto type = remote.conn_type();
  if (type == ConnType::TCP) {
    // auto core = DialerManager::getDefaultDialerForHolder(holder);
    auto core = holder->defaultDialer();
    if (!core.second.has_value()) {
      core.second = remote;
    }
    return make_shared<TCPOut>(holder, std::move(core));
  } else if (type == ConnType::UDP) {
    // TODO: UDP implementation
  }
  return nullptr;
}
