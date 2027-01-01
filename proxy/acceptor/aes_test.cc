#include "proxy/aes_test.h"

#include <utility>
#include <string_view>

#include "glaze/glaze.hpp"

#include "connection/protocol.h"
#include "connection/connection.h"
#include "connection/conn_holder.h"
#include "config/config.h"
#include "common/context.h"

using namespace proxy::AES128;

Acceptor::Acceptor(cipher_p cipher): _cipher(std::move(cipher)) {
}

proxy::AcceptStrategyPtr Acceptor::startStat(cipher_p cipher) {
  return AcceptStrategyPtr(new Handshake(std::move(cipher)));
}

void Acceptor::destroy() noexcept {
  AcceptStrategy::destroy();
}

AcceptHandshake::AcceptHandshake(cipher_p cipher): Acceptor(std::move(cipher)) {
}

// Do nothing. This won't be called in this stage
ssize_t AcceptHandshake::toInWrite(ConnHolder *holder, InConn *in) {
  return 0;
}

ssize_t AcceptHandshake::onInRead(ConnHolder *holder, InConn *in) {
  // parse shadowsocks header: [iv][ss header][payload]
  if (holder->IOBuf().size() < 16) {
    holder->inRead();
    return 0;
  }
  FileSource fs(holder->IOBufStream(), false, new ArraySink(_cipher->iv(), 16));
  if (fs.Pump(16) != 16) {
    cout << holder->id() << ": iv parsed error" << endl;
    holder->closeAll();
    return -1;
  }
  _cipher->flushCipher();

  // in->strategy() = std::make_unique<SSHeader>(_cipher);
  in->strategy() = AcceptStrategyPtr(new SSHeader(_cipher));
  if (holder->IOBuf().size() > 0) {
    in->strategy()->onInRead(holder, in);
  } else {
    holder->inRead();
  }

  return 0;
}

// Do nothing. This won't be called in this stage
ssize_t AcceptHandshake::onInWrite(ConnHolder *holder, InConn *in) {
  return 0;
}

// type + host + port
constexpr size_t MAX_SS_HEADER_LEN = 1 + 1 + 255 + 2;

AcceptSSHeader::AcceptSSHeader(cipher_p cipher)
  : Acceptor(std::move(cipher)), _plain(MAX_BUF_SIZE + MAX_SS_HEADER_LEN), _plain_stream(&_plain) {
}

// Do nothing. This won't be called in this stage
ssize_t AcceptSSHeader::toInWrite(ConnHolder *holder, InConn *in) {
  return 0;
}

ssize_t AcceptSSHeader::onInRead(ConnHolder *holder, InConn *in) {
  // todo:
  try {
    _cipher->decryptTo(holder->IOBufStream(), _plain_stream, holder->IOSize());
  } catch (Exception &e) {
    cout << holder->id() << ": shadowsocks header decryption error" << endl;
    holder->closeAll();
    return -1;
  }
  // parse: [ss header][payload]
  // [ss header]: [type(1)][host(var)][port(2)]
  std::span ss_header(static_cast<const uint8_t *>(_plain.data().data()), _plain.size());
  if (ss_header.size() < 1) {
    holder->inRead();
    return 0;
  }
  uint8_t type = ss_header[0];

  uint8_t domain_len;
  std::size_t host_and_port_len = 0; // should be uint8_t
  std::span ss_header_host = ss_header.subspan(1);
  if (type == 0x01) {
    // IPv4
    host_and_port_len = 6;
  } else if (type == 0x03) {
    // DOMAIN
    if (ss_header_host.size() < 1) {
      holder->inRead();
      return 0;
    }
    domain_len = ss_header_host[0];
    if (domain_len == 0) {
      holder->closeAll();
      return -1;
    }
    host_and_port_len = domain_len + 2;
    ss_header_host = ss_header_host.subspan(1);
  } else if (type == 0x04) {
    // IPv6
    host_and_port_len = 18;
    cout << holder->id() << ": unsupported type" << endl;
    holder->closeAll();
    return -1;
  } else {
    cout << holder->id() << ": unsupported type" << endl;
    holder->closeAll();
    return -1;
  }

  if (ss_header_host.size() < host_and_port_len) {
    holder->inRead();
    return 0;
  }

  string address;
  uint16_t port = ((uint16_t)(ss_header_host[host_and_port_len - 2]) << 8) + (ss_header_host[host_and_port_len - 1]);
  if (type == 0x01) {
    // parse IPv4
    holder->remote().addr_type() = AddrType::IPv4;
    address.append(to_string(ss_header_host[0]))
      .append(1, '.')
      .append(to_string(ss_header_host[1]))
      .append(1, '.')
      .append(to_string(ss_header_host[2]))
      .append(1, '.')
      .append(to_string(ss_header_host[3]));
  } else if (type == 0x03) {
    // parse DOMAIN
    holder->remote().addr_type() = AddrType::Domain;
    address.append(ss_header_host.begin(), ss_header_host.begin() + host_and_port_len - 2);
  } else if (type == 0x04) {
    // parse IPv6
    holder->remote().addr_type() = AddrType::IPv6;
    // TODO: parse IPv6, temporary unsupported
    cout << holder->id() << ": unsupported address type" << endl;
    holder->closeAll();
    return -1;
  }
  holder->remote().addr() = std::move(address);
  holder->remote().port() = port;
  holder->remote().conn_type() = ConnType::TCP;

  // parse payload: [payload]
  auto plain_payload = ss_header_host.subspan(host_and_port_len);
  holder->IOBufStream().write(
    reinterpret_cast<const ostream::char_type *>(plain_payload.data()),
    plain_payload.size()
  );
  in->strategy() = AcceptStrategyPtr(new Established(_cipher));
  holder->dial();
  return 0;
}

// Do nothing. This won't be called in this stage
ssize_t AcceptSSHeader::onInWrite(ConnHolder *holder, InConn *in) {
  return 0;
}

AcceptEstablished::AcceptEstablished(cipher_p cipher): Acceptor(std::move(cipher)) {
}

ssize_t AcceptEstablished::toInWrite(ConnHolder *holder, InConn *in) {
  try {
    _cipher->encryptTo(holder->OIBufStream(), holder->OIBufStream(), holder->OISize());
  } catch (Exception &e) {
    cout << holder->id() << ": cipher encryption error in toInWrite: " << e.what() << endl;
    holder->closeAll();
    return -1;
  }
  holder->inWrite();
  return 0;
}

ssize_t AcceptEstablished::onInRead(ConnHolder *holder, InConn *in) {
  try {
    _cipher->decryptTo(holder->IOBufStream(), holder->IOBufStream(), holder->IOSize());
  } catch (Exception &e) {
    cout << holder->id() << ": cipher decryption error in onInRead: " << e.what() << endl;
    holder->closeAll();
    return -1;
  }
  holder->toOutWrite();
  return 0;
}

ssize_t AcceptEstablished::onInWrite(ConnHolder *holder, InConn *in) {
  holder->toOutRead();
  return 0;
}

void proxy::AES128::acceptTCP(asio::ip::tcp::acceptor *ac, context::RuntimeContext &ctx, std::string passwd) {
  tcp_sock_p sp(new tcp_sock(ctx.ctx));
  ac->async_accept(*sp, [sp, ac, &ctx, passwd = std::move(passwd)](const error_code err) mutable {
    if (!err) {
      std::make_shared<ConnHolder>(
        ctx, make_shared<TCPIn>(
          sp, nullptr, Acceptor::startStat(make_shared<cipher::AES::Cipher<128>>(passwd.c_str()))
        ),
        0
      )->start();
    }
    acceptTCP(ac, ctx, std::move(passwd));
  });
}

acceptFunc proxy::AES128::acceptFuncFromConfig(context::RuntimeContext &ctx, const Config::Acceptor &a) {
  if (a.protocol != "aes_128_cfb_test" || !a.detail.has_value()) {
    return nullptr;
  }
  auto detail = Config::parseDetail<Config::AESDetail>(a.detail);
  auto address = detail.address;
  auto port = detail.port;
  auto ac = new ip::tcp::acceptor(ctx.ctx, ip::tcp::endpoint(ip::make_address(address), port));
  return [ac, &ctx, pwd = std::move(detail.password)]() {
    acceptTCP(ac, ctx, pwd);
  };
}
