#include <iostream>

#include "core/server.h"
#include "config/config.h"

int main(int argc, char **argv) {
  cout << "config path: " << argv[1] << endl;
  auto cfg = Config::loadConfig(argv[1]);
  core::Server server(std::move(cfg));
  server.run();
  return 0;
}
