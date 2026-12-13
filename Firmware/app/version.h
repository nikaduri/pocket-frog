/**
 * @file    version.h
 * @brief   Firmware identity for the About page and the boot log.
 *
 * The version is set by hand in version.c for each release. The git
 * revision and the build date come from the build (the Makefile rebuilds
 * version.c every time), "host" in the host tests.
 */
#ifndef APP_VERSION_H
#define APP_VERSION_H

const char *fw_version(void);      /* "1.0.0" */
const char *fw_git_rev(void);      /* "c4f2c0f", "-dirty" when built from uncommitted code */
const char *fw_build_date(void);   /* "Dec 13 2026" */

#endif /* APP_VERSION_H */
