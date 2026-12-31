#include "registry.h"

#include "proxy/proxy.h"
#include "proxy_manager/manager.h"

void proxy::registerBuiltinProtocol(AcceptorManager &acceptors, DialerManager &dialers) {
  acceptors.registerProtocol("socks", Socks::acceptFuncFromConfig);
  acceptors.registerProtocol("aes_128_cfb_test", AES128::acceptFuncFromConfig);

  dialers.registerProtocol("direct", Direct::dialBuilderFromConfig);
  dialers.registerProtocol("aes_128_cfb_test", AES128::dialBuilderFromConfig);
}
