#include <sys/wait.h>
#include "poll.h"
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/poll.h>
#include <sys/stat.h>
#include <stdio.h>
#include <unistd.h>
#include "./config.h"
#include "job.h"
#include <sys/socket.h>
#include <sys/un.h>
#include "daemon.h"
#include <fcntl.h>
#include "utils.h"
#include "sys/signalfd.h"


struct state {
  struct job jobs[10];
  pid_t pids[10];
  int no_jobs;
};

typedef int (*daemon_fn) (struct state*, int, char*[], char[]) ;

/*returns 1 if s matches pat*/
int match(const char* s, const char* pat) {
  // For now, no pattern matching
  return strcmp(s,pat) == 0;
}

void stop_job(struct state* state, int i) {
  kill(state->pids[i], SIGTERM);
  state->jobs[i].state = TERMINATING;
}

void run_job(struct state* state, int i) {
    struct job* j = &state->jobs[i];
    if (j->state == RUNNING) return;
    j->state = RUNNING;
    printf("[%s] Job started\n", j->name);
    state->pids[i] = fork();

    // Child fork
    if (state->pids[i] == 0) {

      // Setup proc_dir
      char proc_dir[64];
      snprintf(proc_dir,sizeof(proc_dir), DAEMON_PROC_DIR "%d", getpid());
      if (mkdir_p(proc_dir, 0700) == -1) {
        perror("mkdir_p");
        _exit(127);
      }

      // setup all the log paths with NO ERR HANDLING :D
      char path[64];
      int stdin_ = open("/dev/null", O_RDONLY);
      snprintf(path,sizeof(path), "%s/stdout", proc_dir);
      int stdout_ = open(path, O_CREAT | O_WRONLY, 0600);
      snprintf(path,sizeof(path), "%s/stderr", proc_dir);
      int stderr_ = open(path, O_CREAT | O_WRONLY, 0600);

      // Replace std in out err
      dup2(stdin_,0);
      dup2(stdout_,1);
      dup2(stderr_,2);

      execl("/bin/sh", "sh", "-c", j->cmd,NULL);

      // If execl fails, kill the child
      _exit(127);
    }
}

/* Implementation for the run function. Args to this cmd are job names to be ran */
int daemon_run(struct state* state, int argc, char* argv[], char out[]) {
  // Setting up response
  char tmp[64] = {0};
  strcpy(out, "started the following apps: [");

  for (int i = 0; i < state->no_jobs; i++) {

    // Skip if job doesnt match args
    int match_pat = 0;
    for(int it = 0; it < argc; it++) match_pat |= match(state->jobs[i].name, argv[it]);
    if (!match_pat) continue;

    // Running the actual job
    run_job(state, i);

    // Parent fork
    snprintf(tmp, sizeof(tmp), "%s,",state->jobs[i].name);
    strcat(out, tmp);
  }

  strcat(out, "]\n");
  return 0;
}

int daemon_status(struct state* state, int argc, char* argv[], char out[]) {
  char tmp[64] = {0};

  strcpy(out, "Name\tStatus\n");
  for (int i = 0; i < state->no_jobs; i++ ) {
    snprintf(tmp, sizeof(tmp), "%s\t%s\n",state->jobs[i].name, job_state_to_str(state->jobs[i].state));
    strcat(out, tmp);
  }

  return 0;
}

int daemon_load(struct state* state, int argc, char* argv[], char out[]) {
  // Parse config files
  if (argc != 1) {
    strcpy(out, "Please pass in a config file");
    return -1;
  }
  int no_parsed = parse(argv[0], state->jobs + state->no_jobs, 10 - state->no_jobs);
  if (no_parsed < 0) {
    strcpy(out, "Max job capacity reached, unable to supavise more jobs.");
    return -1;
  }

  state->no_jobs += no_parsed;
  snprintf(out, 256,  "%d new jobs have been parsed.\n", no_parsed);
  return 0;
}

int daemon_stop(struct state* state, int argc, char* argv[], char out[]) {
  // Setting up response
  char tmp[64] = {0};
  strcpy(out, "stop signal sent to the following apps: [");

  for (int i = 0; i < state->no_jobs; i++) {

    // Skip if job doesnt match args
    int match_pat = 0;
    for(int it = 0; it < argc; it++) match_pat |= match(state->jobs[i].name, argv[it]);
    if (!match_pat) continue;

    // Running the actual job
    stop_job(state, i);

    // Parent fork
    snprintf(tmp, sizeof(tmp), "%s,",state->jobs[i].name);
    strcat(out, tmp);
  }

  strcat(out, "]\n");
  return 0;
}

daemon_fn daemon_procs[] = {
  daemon_run,
  daemon_status,
  daemon_load,
  daemon_stop,
};
#define DAEMON_PROCS_SIZE (sizeof(daemon_procs) / sizeof( void (*)()))



int daemon_(int argc, char* argv[]) {
  // Instantiate state
  struct state state = {.no_jobs = 0 };

  // Setup socket
  // Clear leftover socket from old app
  unlink(DAEMON_SOCK);
  // hehehe i'll implement rmrf later on
  system("rm -rf " DAEMON_PROC_DIR);
  
  // Start up new socket
  int sockfd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
  struct sockaddr_un addr = {AF_UNIX, DAEMON_SOCK};
  if(bind(sockfd, (struct sockaddr *) &addr, sizeof(addr)) < 0) {
    printf("Unable to bind to %s\n", DAEMON_SOCK);
    return -1;
  }
  if(listen(sockfd, 0) < 0) {
    printf("Unable to listen on %s\n", DAEMON_SOCK);
    return -1;
  }

  // Setup signal fd
  sigset_t ss;
  sigemptyset(&ss);
  sigaddset(&ss, SIGCHLD);
  sigprocmask(SIG_SETMASK, &ss, NULL);
  int sigfd = signalfd(-1, &ss, SFD_CLOEXEC);


  // setup polling structs
  struct pollfd fds[2];
  fds[0].events = POLLIN;
  fds[1].events = POLLIN;
  fds[0].fd = sigfd;
  fds[1].fd = sockfd;

  // actual daemon loop 
  char resp[256];
  struct request req;
  while(1) {
    int ready = poll(fds, sizeof(fds) / sizeof(struct pollfd),-1);

    // Handle signal events
    if (fds[0].revents & POLLIN) {
      struct signalfd_siginfo sinfo;
      read(sigfd, &sinfo, sizeof(sinfo));
      if (sinfo.ssi_signo == SIGCHLD) {
        int child_exit_code;
        for(int i = 0; i < state.no_jobs; i++) {

          // If child died
          if (
              (state.jobs[i].state == RUNNING || state.jobs[i].state == TERMINATING)
              && state.pids[i] == waitpid(state.pids[i], &child_exit_code, WNOHANG)
            ) {

            int restart = state.jobs[i].restart && state.jobs[i].state != TERMINATING;

            state.jobs[i].state = DEAD;
            printf("[%s] Job exited with code %d\n", state.jobs[i].name, child_exit_code);

            if (restart) run_job(&state, i);
          }
        }
      }
    }

    // Handle socket events
    if (fds[1].revents & POLLIN) {
      int fd = accept(sockfd, NULL, NULL);
      if (fd < 0) continue;

      read(fd,&req,sizeof(req));
      if ( req.cmdno > DAEMON_PROCS_SIZE  || req.cmdno < 0) {
        strcpy(resp, "Bad cmd");
      } else { 
        char *argv[10];
        // prepare the args
        if (req.argc > 0) {
          int idx = 0;
          argv[0] = req.argv;
          for (int i = 1; i < req.argc; i ++) {
            while( req.argv[idx] != '\0') idx++;
            argv[i] = &req.argv[++idx];
          }
        }
        daemon_procs[req.cmdno](&state, req.argc - 1, argv + 1, resp);
      }

      write(fd, resp, 256);
      close(fd);
    }
  }

}
