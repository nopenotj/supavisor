#pragma once
#include <stdint.h>
#define DAEMON_SOCK "/run/user/1000/supavisord.socket"
#define DAEMON_PROC_DIR "/run/user/1000/supavisord/procs/"

struct request{
  int8_t cmdno;
  int argc;
  char argv[1024];
};

int daemon_(int argc, char* argv[]);
