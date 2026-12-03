
#include "../src/config.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void test_parse() {
  struct job jobs[10];
  int parsed = parse("./tests/config.ini", jobs, 10);

  assert(parsed > 0 && "Did not parse any jobs from the yaml");
  assert(strcmp(jobs[0].name, "job1") == 0);
  assert(strcmp(jobs[1].name, "service1") == 0);
  assert(jobs[0].restart == 0);
  assert(jobs[1].restart == 1);
}

int main() { test_parse(); printf("Test passed!\n"); }
