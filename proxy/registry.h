#ifndef NETJEEP_REGISTRY_H
#define NETJEEP_REGISTRY_H

class AcceptorManager;
class DialerManager;

namespace proxy {
void registerBuiltinProtocol(AcceptorManager &acceptors, DialerManager &dialers);
}

#endif //NETJEEP_REGISTRY_H
