#include "config.h"
#include "ini.h"
#include "job.h"
#include <stdio.h>
#include <string.h>

#define MAX_SECTION_SIZE 256

struct parse_ctx {
  struct job* jobs;
  int max_len;
  int curr_idx;
  char cur_section[MAX_SECTION_SIZE];
};

static int _handler(void* user, const char* section, const char * key, const char * value){


  // Get our ctx
  struct parse_ctx* ctx = (struct parse_ctx*) user;

  struct job* job;

  // Check for next section
  if (strcmp(ctx->cur_section, section) != 0) {
    if (ctx->curr_idx + 1 >= ctx->max_len) {
      printf("Maximum jobs have been supavised :( Limit: %d", ctx->max_len);
      return 0;
    }

    // Read in and parse section
    char buf[MAX_SECTION_SIZE];
    strcpy(buf,section);
    char * type = strtok(buf, ".");
    char * name = strtok(NULL, ".");
    
    // Validation 
    if (name == NULL) {
      printf("The following section header does not follow <job_type>.<job_name>:\n\t'[%s]'\n", section);
      return 0;
    }
    if (strlen(name) >= LEN_JOB_NAME) {
      printf("Name > %d characters. Please shorten", LEN_JOB_NAME);
      return 0;
    }

    // Add in job
    ctx->curr_idx += 1;
    job = &ctx->jobs[ctx->curr_idx];
    if (strcmp(type, "service") == 0) job->type = SERVICE;
    if (strcmp(type, "periodic") == 0) job->type = PERIODIC;

    // Job Defaults
    job->state = INACTIVE;
    job->restart = 0;
    
    strcpy(job->name, name);

    // Update section
    strcpy(ctx->cur_section, section);
  }

  if (strcmp(key, "cmd") == 0) {
    if (strlen(value) >= LEN_JOB_CMD) {
      printf("[%s] cmd > %d characters. Please shorten", section, LEN_JOB_CMD);
      return 0;
    }
    strcpy(job->cmd, value);
  }
  if (strcmp(key, "restart") == 0) {
    job->restart = strcasecmp(value, "true") == 0;
  }

  return 1;
}

int parse(char* path, struct job* jobs, int jobs_len){
  struct parse_ctx ctx = {jobs, jobs_len, -1};


  // Returns 0 on success, line number of first error on parse error (doesn't stop on first error), -1 on file open error, -2 on memory allocation error (only when INI_USE_STACK is zero), or -3 on file read error.
  int rv = ini_parse(path, _handler, &ctx);
  switch (rv) {
    // Intentional fall through hehehehe
    case -1:
      printf("Unable to load '%s'. Please check to see if file exists.\n", path);
      return -1;
    case -2:
      printf("Memory allocation error\n");
      return -1;
    case -3:
      printf("File read error :(\n");
      return -1;

    case 0:
      return ctx.curr_idx + 1;

    default:
      return -1;
  }
}



