#include "proxy/socks.h"

#include <memory>
#include <span>
#include <algorithm>

#include "connection/conn_holder.h"
#include "connection/connection.h"
#include "connection/protocol.h"

#include "config/config.h"

using namespace proxy::Socks;

proxy::AcceptStrategy *Negotiation::_self;
proxy::AcceptStrategy *ReqParse::_self;
proxy::AcceptStrategy *Established::_self;

void Acceptor::init() {
  Negotiation::init();
  ReqParse::init();
  Established::init();
}

proxy::AcceptStrategyPtr Acceptor::startStat() {
  return AcceptStrategyPtr(Negotiation::instance());
}

void Acceptor::destroy() noexcept {
}

ssize_t Negotiation::onInRead(ConnHolder *holder, InConn *in) {
  auto data = holder->IOBuf().data();
  std::span buffer(static_cast<const uint8_t *>(data.data()), data.size());
  if (buffer.size() < 2) {
    holder->inRead(); // read again
    return 0;
  }
  uint8_t n_method = buffer[1];

  if (buffer[0] != 0x05 || n_method == 0) {
    std::cout << "invalid socks5 request" << std::endl;
    holder->closeAll();
    return -1;
  }

  size_t total = 2 + n_method; // VER(1) + NMETHODS(1) + METHODS
  if (buffer.size() < total) {
    holder->inRead(); // read again
    return 0;
  }
  auto methods = buffer.subspan(2, n_method);

  // todo: more methods
  if (std::find(methods.begin(), methods.end(), 0x00) == methods.end()) {
    cout << holder->id() << ": unsupported socks5" << endl;
    holder->closeAll();
    return -1;
  }
  holder->IOBuf().consume(total);

  holder->OIBufStream().write("\x05\x00", 2);
  holder->inWrite();
  return 0;
}

ssize_t Negotiation::onInWrite(ConnHolder *holder, InConn *in) {
  if (holder->OIBuf().size() != 0) {
    holder->inWrite();
  } else {
    in->strategy() = AcceptStrategyPtr(ReqParse::instance());
    if (holder->IOSize() > 0) {
      in->strategy()->onInRead(holder, in);
    } else {
      holder->inRead();
    }
  }
  return 0;
}

void Negotiation::init() {
  if (_self == nullptr)
    _self = new Negotiation();
}

proxy::AcceptStrategy *Negotiation::instance() {
  return _self;
}

ssize_t ReqParse::onInRead(ConnHolder *holder, InConn *in) {
  auto data = holder->IOBuf().data();
  std::span buffer(static_cast<const uint8_t *>(data.data()), data.size());
  if (buffer.size() < 5) {
    holder->inRead(); // read again
    return 0;
  }
  if (buffer[0] != 0x05) {
    std::cout << "invalid socks5 reqParse" << std::endl;
    holder->closeAll();
    return -1;
  }
  uint16_t expected_len;
  uint8_t type = buffer[3];
  if (type == 0x01) {
    // IPv4
    expected_len = 10;
  } else if (type == 0x03) {
    // Domain
    expected_len = buffer[4] + 7;
  } else if (type == 0x04) {
    // IPv6
    expected_len = 22;
  } else {
    cout << holder->id() << ": unsupported address type" << endl;
    holder->closeAll();
    return -1;
  }

  if (buffer.size() < expected_len) {
    holder->inRead();
    return 0;
  }

  if (buffer[1] == 0x01) {
    holder->remote().conn_type() = ConnType::TCP;
  } else if (buffer[1] == 0x03) {
    holder->remote().conn_type() = ConnType::UDP;
    // todo:
    holder->closeAll();
    return -1;
  } else {
    // todo:
    holder->closeAll();
    return -1;
  }

  string address;
  uint16_t port = (uint16_t) (buffer[expected_len - 2] << 8) + buffer[expected_len - 1];
  if (type == 0x01) {
    // parse IPv4
    holder->remote().addr_type() = AddrType::IPv4;
    address.append(to_string(buffer[4]))
      .append(1, '.')
      .append(to_string(buffer[5]))
      .append(1, '.')
      .append(to_string(buffer[6]))
      .append(1, '.')
      .append(to_string(buffer[7]));
  } else if (type == 0x03) {
    // parse DOMAIN
    holder->remote().addr_type() = AddrType::Domain;
    auto host = buffer.subspan(5, buffer[4]);
    address.append(host.begin(), host.end());
  } else if (type == 0x04) {
    // parse IPv6
    holder->remote().addr_type() = AddrType::IPv6;
    // TODO: parse IPv6, temporary unsupported
    cout << holder->id() << ": unsupported address type" << endl;
    holder->closeAll();
    return -1;
  }
  holder->IOBuf().consume(expected_len);

  holder->remote().addr() = std::move(address);
  holder->remote().port() = port;

  holder->OIBufStream().write("\x05\x00\x00\x01\x00\x00\x00\x00\x00\x00", 10);
  holder->inWrite();
  return 0;
}

ssize_t ReqParse::onInWrite(ConnHolder *holder, InConn *in) {
  if (holder->OIBuf().size() != 0) {
    holder->inWrite();
  } else {
    in->strategy() = AcceptStrategyPtr(Established::instance());
    holder->dial();
  }
  return 0;
}

void ReqParse::init() {
  if (_self == nullptr)
    _self = new ReqParse();
}

proxy::AcceptStrategy *ReqParse::instance() {
  return _self;
}

ssize_t Established::onInRead(ConnHolder *holder, InConn *in) {
  holder->toOutWrite();
  return 0;
}

ssize_t Established::onInWrite(ConnHolder *holder, InConn *in) {
  holder->toOutRead();
  return 0;
}

void Established::init() {
  if (_self == nullptr)
    _self = new Established();
}

proxy::AcceptStrategy *Established::instance() {
  return _self;
}

void proxy::Socks::acceptTCP(asio::ip::tcp::acceptor *ac, asio::io_context &ctx) {
  tcp_sock_p sp(new tcp_sock(ctx));
  ac->async_accept(*sp, [sp, ac, &ctx](const error_code err) {
    if (!err) {
      std::make_shared<ConnHolder>(
        ctx, make_shared<TCPIn>(sp, nullptr, Acceptor::startStat()),
        0
      )->start();
    }
    acceptTCP(ac, ctx);
  });
}

acceptFunc proxy::Socks::acceptFuncFromConfig(io_context &ctx, Config::Acceptor &a) {
  Acceptor::init();
  if (a.protocol != "socks" || a.detail == nullptr)
    return nullptr;
  auto address = a.detail->address;
  auto port = a.detail->port;
  auto ac = new ip::tcp::acceptor(ctx, ip::tcp::endpoint(ip::make_address(address), port));
  return [ac, &ctx]() {
    acceptTCP(ac, ctx);
  };
}
