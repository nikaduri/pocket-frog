/**
 * @file    version.c
 * @brief   See version.h.
 */
#include "version.h"

#define FW_VERSION "1.0.0"

#ifndef FW_GIT_REV
#define FW_GIT_REV "host"
#endif

const char *fw_version(void)    { return FW_VERSION; }
const char *fw_git_rev(void)    { return FW_GIT_REV; }
const char *fw_build_date(void) { return __DATE__; }
