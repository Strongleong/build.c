#define MYLIB_IMPLEMENTATION
#include "mylib.h"

#include <cstdio>

int main() {
  mylib_hello();
  std::puts(MYLIB_VERSION_STRING);
  return 0;
}
