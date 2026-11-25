#include <stdio.h>
#include <unistd.h>
#include "./config.h"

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
