/*
 * terminal.c
 *
 * Runs a command in a pseudo-terminal and prints what it wrote, so tests can
 * see colored output. The terminal turns "\n" into "\r\n"; the "\r" is dropped.
 * ESC is printed as "^[", like cat -v, so the .tspec stays plain text.
 *
 * On Windows the pseudo-terminal is a ConPTY (Windows 10 1809 or newer). Its
 * console draws the output and sends it again with escape sequences of its own
 * anywhere, even inside a word, and with cursor moves for spaces. So only the
 * text is printed there: escape sequences are dropped and a cursor move right
 * becomes spaces. If the console did not take the escape sequences of the
 * command, they show up in the text as plain characters.
 *
 * Usage: terminal <command> [args...]
 */

#ifdef _WIN32
#define _WIN32_WINNT 0x0A00
#include <windows.h>

#include <fcntl.h>
#include <io.h>
#else
#define _XOPEN_SOURCE 600

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
static void print_text(const char *buffer, size_t count) {
  // NOTE: A sequence may be split between two reads, so the state lives across calls.
  static enum { TEXT, ESCAPE, CSI, OSC, OSC_ESCAPE } state = TEXT;
  static unsigned number = 0;

  for (size_t i = 0; i < count; i++) {
    unsigned char c = (unsigned char)buffer[i];

    switch (state) {
      case TEXT:
        if (c == '\x1b') {
          state = ESCAPE;
        } else if (c != '\r') {
          putchar(c);
        }
        break;
      case ESCAPE:
        state  = c == '[' ? CSI : c == ']' ? OSC : TEXT;
        number = 0;
        break;
      case CSI:
        if (c >= '0' && c <= '9') {
          number = number * 10 + (c - '0');
        } else if (c >= 0x40 && c <= 0x7e) {
          for (unsigned n = c == 'C' ? (number == 0 ? 1 : number) : 0; n > 0; n--) {
            putchar(' ');
          }

          state = TEXT;
        }
        break;
      case OSC:
        state = c == '\a' ? TEXT : c == '\x1b' ? OSC_ESCAPE : OSC;
        break;
      case OSC_ESCAPE:
        state = c == '\\' ? TEXT : OSC;
        break;
    }
  }

  fflush(stdout);
}

// NOTE: Quotes an argument the way the C runtime splits a command line: backslashes are doubled only before a quote.
static void append_arg(char *line, size_t cap, const char *arg) {
  size_t len = strlen(line);

  if (len > 0 && len + 1 < cap) {
    line[len++] = ' ';
  }

  if (arg[0] != '\0' && strpbrk(arg, " \t\"") == NULL) {
    snprintf(line + len, cap - len, "%s", arg);
    return;
  }

  if (len + 1 < cap) {
    line[len++] = '"';
  }

  for (const char *p = arg;; p++) {
    size_t slashes = 0;

    while (*p == '\\') {
      slashes++;
      p++;
    }

    size_t copies = *p == '"' || *p == '\0' ? slashes * 2 : slashes;

    for (size_t i = 0; i < copies && len + 1 < cap; i++) {
      line[len++] = '\\';
    }

    if (*p == '\0') {
      break;
    }

    if (*p == '"' && len + 1 < cap) {
      line[len++] = '\\';
    }

    if (len + 1 < cap) {
      line[len++] = *p;
    }
  }

  if (len + 1 < cap) {
    line[len++] = '"';
  }

  line[len] = '\0';
}

static DWORD WINAPI read_output(LPVOID pipe) {
  char  buffer[4096];
  DWORD count = 0;

  while (ReadFile((HANDLE)pipe, buffer, sizeof(buffer), &count, NULL) && count > 0) {
    print_text(buffer, count);
  }

  return 0;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    fprintf(stderr, "Usage: %s <command> [args...]\n", argv[0]);
    return 2;
  }

  _setmode(_fileno(stdout), _O_BINARY);

  static char line[32768];

  for (int i = 1; i < argc; i++) {
    append_arg(line, sizeof(line), argv[i]);
  }

  HANDLE input_read = NULL, input_write = NULL, output_read = NULL, output_write = NULL;
  HPCON  console    = NULL;

  // NOTE: Wide enough that no line wraps: a wrapped line comes back with cursor moves in it.
  COORD size = {512, 64};

  if (!CreatePipe(&input_read, &input_write, NULL, 0) || !CreatePipe(&output_read, &output_write, NULL, 0) ||
      FAILED(CreatePseudoConsole(size, input_read, output_write, 0, &console))) {
    fprintf(stderr, "Could not create a pseudo console (error %lu)\n", GetLastError());
    return 2;
  }

  // NOTE: The console keeps its own copies of these.
  CloseHandle(input_read);
  CloseHandle(output_write);

  SIZE_T attributes_size = 0;
  InitializeProcThreadAttributeList(NULL, 1, 0, &attributes_size);

  // NOTE: Without STARTF_USESTDHANDLES the command gets this program's standard handles (pipes under a test runner)
  // instead of the pseudo console. Invalid ones make it open the pseudo console, as Vim's terminal does.
  STARTUPINFOEXA startup = {0};
  startup.StartupInfo.cb         = sizeof(startup);
  startup.StartupInfo.dwFlags    = STARTF_USESTDHANDLES;
  startup.StartupInfo.hStdInput  = INVALID_HANDLE_VALUE;
  startup.StartupInfo.hStdOutput = INVALID_HANDLE_VALUE;
  startup.StartupInfo.hStdError  = INVALID_HANDLE_VALUE;
  startup.lpAttributeList        = malloc(attributes_size);

  PROCESS_INFORMATION process = {0};

  if (startup.lpAttributeList == NULL ||
      !InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &attributes_size) ||
      !UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_PSEUDOCONSOLE, console, sizeof(console), NULL, NULL) ||
      !CreateProcessA(NULL, line, NULL, NULL, FALSE, EXTENDED_STARTUPINFO_PRESENT, NULL, NULL, &startup.StartupInfo, &process)) {
    fprintf(stderr, "Could not run %s (error %lu)\n", argv[1], GetLastError());
    return 127;
  }

  // NOTE: The console only ends the output once it is closed, and it may not close while nobody reads the output.
  HANDLE reader = CreateThread(NULL, 0, read_output, output_read, 0, NULL);
  DWORD  status = 0;

  WaitForSingleObject(process.hProcess, INFINITE);
  GetExitCodeProcess(process.hProcess, &status);
  ClosePseudoConsole(console);
  WaitForSingleObject(reader, INFINITE);
  return (int)status;
}
#else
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
#endif
