#pragma once

#define LEN_JOB_NAME 64
#define LEN_JOB_CMD 256

enum job_type {
  SERVICE,
  PERIODIC,
};
enum job_state {
  RUNNING,
  INACTIVE,

};
static inline const char* job_state_to_str(enum job_state js) {
  switch(js) {
    case RUNNING: return "RUNNING";
    case INACTIVE: return "INACTIVE";
  };
}
struct job {
  char name[LEN_JOB_NAME];
  char cmd[LEN_JOB_CMD];
  enum job_type type;
  enum job_state state;
};
