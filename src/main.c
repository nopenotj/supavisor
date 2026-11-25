#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "daemon.h"

int status(int argc, char* argv[]) { return -1; }
int run(int argc, char* argv[]) { return -1; }

struct command {
  char* name;
  int (*fn) (int argc, char* argv[]);
};

struct command commands[] = {
  { "daemon", daemon_ },
};


int main(int argc, char* argv[]) {
  if (argc < 2) { printf("Cmd required.\n"); return -1;}

  for(int i=0; i < sizeof(commands) / sizeof(struct command); i++)
    if (strcmp(commands[i].name, argv[1]) == 0)
        return commands[i].fn(argc - 1, argv + 1);

  printf("Unknown Command");
  return -1;

}
