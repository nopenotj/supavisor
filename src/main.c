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

static int _runcmd(int cmdno);
int run(int argc, char* argv[]) { return _runcmd(0); }
int status(int argc, char* argv[]) { return _runcmd(1); }

struct command commands[] = {
  { "daemon", daemon_ },
  { "status", status },
  { "run", run },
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
static int _runcmd(int cmdno) {
  // Get conn
  int sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
  struct sockaddr_un addr = {AF_UNIX, DAEMON_SOCK};
  int _ = connect(sockfd, (struct sockaddr *) &addr, sizeof(addr));

  // Setup buffer used for comms
  char buf[256];

  // Set command code
  buf[0] = cmdno;

  // kon-nec and get results
  write(sockfd, buf, 1);
  read(sockfd, buf, sizeof(buf));
  printf("%s\n",buf);

  return 0;
}

