#include "proxy/direct.h"

#include "connection/conn_holder.h"

using namespace proxy::Direct;

ssize_t Dialer::onOutRead(ConnHolder *holder, OutConn *out) {
  holder->toInWrite();
  return 0;
}

ssize_t Dialer::onOutWrite(ConnHolder *holder, OutConn *out) {
  holder->toInRead();
  return 0;
}

proxy::DialStrategyPtr Dialer::startStat() {
  static Dialer inst;
  return DialStrategyPtr(&inst);
}

// do nothing
void Dialer::destroy() noexcept {
}

dialCoreBuilder proxy::Direct::dialBuilderFromConfig(const Config::Dialer &d) {
  return [](ConnHolder *holder) -> dialCore {
    return {Dialer::startStat(), std::nullopt};
  };
}
