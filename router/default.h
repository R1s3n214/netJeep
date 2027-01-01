#ifndef NETJEEP_ROUTER_DEFAULT_H
#define NETJEEP_ROUTER_DEFAULT_H

#include "interface.h"

class ConnHolder;
class NetAddress;

class DialerManager;

namespace router {
class DefaultRouter : public Router {
public:
  explicit DefaultRouter(DialerManager &dm);
  out_p pickRoute(ConnHolder *holder, NetAddress &remote) override;

private:
  DialerManager &_dm;
};
}

#endif
