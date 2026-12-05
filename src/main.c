#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "daemon.h"
#include <sys/socket.h>
#include <sys/un.h>

struct command {
  char* name;
  int (*fn) (int argc, char* argv[]);
};

static int _runcmd(int cmdno, int argc, char* argv[]);
static int run(int argc, char* argv[]) { return _runcmd(0, argc, argv); }
static int status(int argc, char* argv[]) { return _runcmd(1, argc, argv); }
static int load(int argc, char* argv[]) { return _runcmd(2, argc, argv); }
static int stop(int argc, char* argv[]) { return _runcmd(3, argc, argv); }

struct command commands[] = {
  { "daemon", daemon_ },
  { "status", status },
  { "load", load},
  { "run", run },
  { "stop", stop },
};


int main(int argc, char* argv[]) {
  if (argc < 2) { printf("Cmd required.\n"); return -1;}

  for(int i=0; i < sizeof(commands) / sizeof(struct command); i++)
    if (strcmp(commands[i].name, argv[1]) == 0)
        return commands[i].fn(argc - 1, argv + 1);

  printf("Unknown Command");
  return -1;

}

/* Connect to supavisor's socket and run a cmd */ 
static int _runcmd(int cmdno, int argc, char* argv[]) {
  // Get conn
  int sockfd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
  struct sockaddr_un addr = {AF_UNIX, DAEMON_SOCK};
  int _ = connect(sockfd, (struct sockaddr *) &addr, sizeof(addr));

  // Construct msg
  struct request msg = { .cmdno = cmdno, .argc = argc };
  int off = 0;
  for(int i = 0; i < argc; i++) {
    strcpy(msg.argv + off, argv[i]);
    off += strlen(argv[i]) + 1;
  }

  write(sockfd, &msg, sizeof(struct request));


  // kon-nec and get results
  char res[1024];
  read(sockfd, res, sizeof(res));
  printf("%s\n",res);

  return 0;
}

