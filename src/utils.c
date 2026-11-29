#include "utils.h"
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>

/* mkdir -p essentially, the stdlib doesnt have it */
int mkdir_p(const char* path, mode_t mode) {
  char p[PATH_MAX];
  strcpy(p, path);
  size_t len = strlen(p);
  int rv = 0;
  for(int i = 0; i < len; i++) {
    if (p[i] == '/') {
      p[i] = '\0';
      if (i != 0) rv = mkdir(p, mode);

      // Unable to mkdir_p 
      if (rv == -1 && errno != EEXIST) return -1;

      p[i] = '/';
    }
  }
  
  if(mkdir(p, mode) == -1 && errno != EEXIST) return -1;
  return 0;
};
