#include "default.h"

#include "common/net.h"
#include "connection/conn_holder.h"
#include "connection/protocol.h"
#include "proxy_manager/manager.h"

router::DefaultRouter::DefaultRouter(DialerManager &dm)
  : _dm(dm) {
}

out_p router::DefaultRouter::pickRoute(ConnHolder *holder, NetAddress &remote) {
  auto type = remote.conn_type();
  if (type == ConnType::TCP) {
    // auto core = holder->defaultDialer();
    auto core = _dm.getDefaultDialerForHolder(holder);
    if (!core.second.has_value()) {
      core.second = remote;
    }
    return make_shared<TCPOut>(holder, std::move(core));
  } else if (type == ConnType::UDP) {
    // TODO: UDP implementation
  }
  return nullptr;
}
