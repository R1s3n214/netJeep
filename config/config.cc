#include "config.h"

#include <string>

#include "glaze/glaze.hpp"

Config::Config Config::loadConfig(const std::string &filename) {
  Config cfg;
  std::string buffer;

  auto ec = glz::read_file_jsonc<STRICT_JSON>(cfg, filename, buffer);
  if (ec) {
    throw std::runtime_error(
      "failed to load config '" + filename + "':\n" + glz::format_error(ec, buffer)
    );
  }
  return cfg;
}
