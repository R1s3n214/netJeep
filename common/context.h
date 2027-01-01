#ifndef NETJEEP_CONTEXT_HH
#define NETJEEP_CONTEXT_HH

#include "asio.hpp"

namespace router {
class Router;
}

namespace context {
struct RuntimeContext {
  RuntimeContext(const RuntimeContext &) = delete;
  RuntimeContext &operator=(const RuntimeContext &) = delete;

  RuntimeContext(asio::io_context &ctx, router::Router &router)
    : ctx(ctx), router(router) {
  }

  asio::io_context &ctx;
  router::Router &router;
};
}

#endif //NETJEEP_CONTEXT_HH
