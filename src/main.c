#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "./config.h"


struct command {
  char* name;
  int (*fn) (int argc, char* argv[]);
};

int daemon_(int argc, char* argv[]) {
  // Allocate some memory
  struct job jobs[10];
  pid_t pids[10];

  // Parse config files
  int no_parsed = parse("config.ini", jobs, 10);
  if (no_parsed < 0) return -1;


  // Run config
  printf("%d jobs parsed.\n", no_parsed);
  for (int i = 0; i < no_parsed; i++) {
    struct job* j = &jobs[i];

    // Running the actual job
    printf("Running %s\n", j->name);
    pids[i] = fork();
    if (pids[i] == 0) execl("/bin/sh", "sh", "-c", j->cmd,NULL);
  }

  printf("Monitoring the following apps: [");
  for(int i=0; i < no_parsed; i++) printf("%d,",pids[i]);
  printf("]\n");

  while(1) sleep(10);
}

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
