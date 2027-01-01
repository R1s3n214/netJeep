#ifndef NETJEEP_PROXY_AES_TEST_H
#define NETJEEP_PROXY_AES_TEST_H

#include "interface.h"

#include "asio.hpp"

#include <string>
#include <memory>
#include <span>

#include "proxy_manager/types.h"
#include "cipher/cipher.h"
#include "common/context.h"

using namespace std;

namespace Config {
struct Acceptor;
struct Dialer;
}

namespace context {
struct RuntimeContext;
}

namespace proxy::AES128 {
using cipher_p = shared_ptr<cipher::AES::Cipher<128>>;
class AcceptHandshake;
class AcceptSSHeader;
class AcceptEstablished;
class DialHandshake;
class DialEstablished;

class Acceptor : public AcceptStrategy {
public:
  using Handshake = AcceptHandshake;
  using SSHeader = AcceptSSHeader;
  using Established = AcceptEstablished;

public:
  explicit Acceptor(cipher_p cipher);

  static AcceptStrategyPtr startStat(cipher_p cipher);

protected:
  ~Acceptor() override = default;

  void destroy() noexcept override;

  cipher_p _cipher;
};

class AcceptHandshake : public Acceptor {
public:
  explicit AcceptHandshake(cipher_p cipher);
  ssize_t toInWrite(ConnHolder *holder, InConn *in) override; // encrypt before write
  ssize_t onInRead(ConnHolder *holder, InConn *in) override;  // decrypt after read
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override;
};

class AcceptSSHeader : public Acceptor {
public:
  explicit AcceptSSHeader(cipher_p cipher);
  ssize_t toInWrite(ConnHolder *holder, InConn *in) override; // encrypt before write
  ssize_t onInRead(ConnHolder *holder, InConn *in) override;  // decrypt after read
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override;

private:
  asio::streambuf _plain;
  std::iostream _plain_stream;
};

class AcceptEstablished : public Acceptor {
public:
  explicit AcceptEstablished(cipher_p cipher);
  ssize_t toInWrite(ConnHolder *holder, InConn *in) override; // encrypt before write
  ssize_t onInRead(ConnHolder *holder, InConn *in) override;  // decrypt after read
  ssize_t onInWrite(ConnHolder *holder, InConn *in) override;
};

class Dialer : public DialStrategy {
public:
  using Handshake = DialHandshake;
  using Established = DialEstablished;

public:
  explicit Dialer(cipher_p cipher);

  static DialStrategyPtr startStat(const std::string &passwd, ConnHolder *holder);

protected:
  ~Dialer() override = default;

  void destroy() noexcept override;

  cipher_p _cipher;
};

class DialHandshake : public Dialer {
public:
  DialHandshake(cipher_p cipher, ConnHolder *holder);
  ssize_t toOutWrite(ConnHolder *holder, OutConn *out) override; // encrypt before write
  ssize_t onOutRead(ConnHolder *holder, OutConn *out) override;  // decrypt after read
  ssize_t onOutWrite(ConnHolder *holder, OutConn *out) override;
};

class DialEstablished : public Dialer {
public:
  DialEstablished(cipher_p cipher, ConnHolder *holder);
  ssize_t toOutWrite(ConnHolder *holder, OutConn *out) override; // encrypt before write
  ssize_t onOutRead(ConnHolder *holder, OutConn *out) override;  // decrypt after read
  ssize_t onOutWrite(ConnHolder *holder, OutConn *out) override;
};

void acceptTCP(asio::ip::tcp::acceptor *ac, context::RuntimeContext &ctx, std::string passwd);
acceptFunc acceptFuncFromConfig(context::RuntimeContext &ctx, const Config::Acceptor &a);
dialCoreBuilder dialBuilderFromConfig(const Config::Dialer &d);
}

namespace Config {
struct AESDetail {
  std::string address;
  std::optional<std::string> type;
  std::string password;
  uint16_t port{};
};
}

#endif
