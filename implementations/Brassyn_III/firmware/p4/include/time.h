#pragma once
#include_next <time.h>
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#ifdef __cplusplus
extern "C" {
#endif
int clock_gettime(clockid_t,struct timespec *);
#ifdef __cplusplus
}
#endif
#endif
