#pragma once

#define LEN_JOB_NAME 64
#define LEN_JOB_CMD 256

enum job_type {
  SERVICE,
  PERIODIC,
};
struct job {
  char name[LEN_JOB_NAME];
  char cmd[LEN_JOB_CMD];
  enum job_type type;
};

int parse(char* path, struct job* jobs, int jobs_len);

