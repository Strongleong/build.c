/*
 * terminal.c
 *
 * Runs a command in a pseudo-terminal and prints what it wrote, so tests can
 * see colored output. The terminal turns "\n" into "\r\n"; the "\r" is dropped.
 * ESC is printed as "^[", like cat -v, so the .tspec stays plain text.
 *
 * Usage: terminal <command> [args...]
 */

#define _XOPEN_SOURCE 600

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void print_output(const char *buffer, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (buffer[i] == '\x1b') {
      fputs("^[", stdout);
    } else if (buffer[i] != '\r') {
      putchar(buffer[i]);
    }
  }

  fflush(stdout);
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
    return 2;
  }

  int master = posix_openpt(O_RDWR | O_NOCTTY);

  if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
    perror("posix_openpt");
    return 2;
  }

  pid_t pid = fork();

  if (pid < 0) {
    perror("fork");
    return 2;
  }

  if (pid == 0) {
    int slave = -1;

    if (setsid() >= 0) {
      slave = open(ptsname(master), O_RDWR);
    }

    if (slave < 0) {
      _exit(127);
    }

    close(master);
    dup2(slave, STDIN_FILENO);
    dup2(slave, STDOUT_FILENO);
    dup2(slave, STDERR_FILENO);
    execvp(argv[1], argv + 1);
    _exit(127);
  }

  char buffer[4096];

  // NOTE: Reading the master fails with EIO once the command and its children have closed the terminal.
  for (ssize_t count = read(master, buffer, sizeof(buffer)); count > 0; count = read(master, buffer, sizeof(buffer))) {
    print_output(buffer, (size_t)count);
  }

  int status = 0;

  waitpid(pid, &status, 0);
  return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}
