#ifndef FROM_FLAGS_FILE
#error "src/build.flags was not applied"
#endif

int net(void);

int main(void) {
  return net();
}
