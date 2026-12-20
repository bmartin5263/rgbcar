//
// Created by Brandon on 8/17/26.
//

#if RGB_NATIVE

#include "../examples/ELM/src/ELMApplication.h"
auto app = ELMApplication{};

auto main() -> int {
  app.run();
  return 0;
}

#endif //defined(RGB_NATIVE)
