#include <stdint.h>
#include <stdio.h>
#include <unistd.h>
#include "./config.h"
#include "job.h"
#include <sys/socket.h>
#include <sys/un.h>
#include "daemon.h"


struct state {
  struct job jobs[10];
  pid_t pids[10];
  int no_jobs;
};

int daemon_run(struct state* state, int argc, char* argv[], char out[]) {
  for (int i = 0; i < state->no_jobs; i++) {
    struct job* j = &state->jobs[i];

    // Running the actual job
    printf("Running %s\n", j->name);
    state->pids[i] = fork();
    j->state = RUNNING;
    if (state->pids[i] == 0) execl("/bin/sh", "sh", "-c", j->cmd,NULL);
  }

  char tmp[64] = {0};
  strcpy(out, "Monitoring the following apps: [");
  for(int i=0; i < state->no_jobs; i++) {
    snprintf(tmp, 64, "%d,",state->pids[i]);
    strcat(out, tmp);
  }
  strcat(out, "]\n");
  return 0;
}

typedef int (*daemon_fn) (struct state*, int, char*[], char[]) ;

int daemon_status(struct state* state, int argc, char* argv[], char out[]) {
  char tmp[64] = {0};

  strcpy(out, "Name\tStatus\n");
  for (int i = 0; i < state->no_jobs; i++ ) {
    snprintf(tmp, 64, "%s\t%s\n",state->jobs[i].name, job_state_to_str(state->jobs[i].state));
    strcat(out, tmp);
  }

  return 0;
}
daemon_fn daemon_procs[] = {
  daemon_run,
  daemon_status,
};
#define DAEMON_PROCS_SIZE (sizeof(daemon_procs) / sizeof( void (*)()))


int daemon_(int argc, char* argv[]) {
  struct state state;

  // Parse config files
  state.no_jobs = parse("config.ini", state.jobs, 10);
  if (state.no_jobs < 0) return -1;
  printf("%d jobs parsed.\n", state.no_jobs);

  // Setup socket

  unlink(DAEMON_SOCK);
  
  int sockfd = socket(AF_UNIX, SOCK_STREAM,0);
  struct sockaddr_un addr = {AF_UNIX, DAEMON_SOCK};
  if(bind(sockfd, (struct sockaddr *) &addr, sizeof(addr)) < 0) {
    printf("Unable to bind to %s\n", DAEMON_SOCK);
    return -1;
  }
  if(listen(sockfd, 0) < 0) {
    printf("Unable to listen on %s\n", DAEMON_SOCK);
    return -1;
  }

  char buff[256];
  while(1) {
    int fd = accept(sockfd, NULL, NULL);
    if (fd < 0) continue;

    read(fd,buff,1);
    if ( buff[0] > DAEMON_PROCS_SIZE  || buff[0] < 0) {
      strcpy(buff, "Bad cmd");
    } else { 
      daemon_procs[buff[0]](&state,0, NULL, buff);
    }

    write(fd, buff, 256);
    close(fd);
  }

}
