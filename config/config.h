#ifndef NETJEEP_CONFIG_H
#define NETJEEP_CONFIG_H

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "glaze/glaze.hpp"

namespace Config {
struct Acceptor {
  std::string tag;
  std::string protocol;
  std::optional<glz::raw_json> detail; // protocol defined private field
};

struct Dialer {
  std::string tag;
  std::string protocol;
  std::optional<glz::raw_json> detail;
};

struct Config {
  std::vector<Acceptor> acceptors;
  std::vector<Dialer> dialers;
};

Config loadConfig(const std::string &filename);

inline constexpr glz::opts STRICT_JSON{
  .comments = true, // allow jsonc comment
  .error_on_unknown_keys = true,
  .error_on_missing_keys = true,
};

template<typename T>
T parseDetail(const std::optional<glz::raw_json> &detail) {
  if (!detail.has_value()) {
    throw std::runtime_error("missing required 'detail' object");
  }
  T result{};
  if (auto ec = glz::read<STRICT_JSON>(result, detail->str); ec) {
    throw std::runtime_error(
      "invalid 'detail':\n" + glz::format_error(ec, detail->str)
    );
  }
  return result;
}
}

#endif
