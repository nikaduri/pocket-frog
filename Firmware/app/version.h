/*
 * Version info for the About page and the boot log.
 *
 * The version number is set by hand in version.c. The git revision and build date come
 * from the build (the Makefile rebuilds version.c every time). In the PC tests they are
 * "host".
 */
#ifndef APP_VERSION_H
#define APP_VERSION_H

const char *fw_version(void);      // "1.0.0"
const char *fw_git_rev(void);      // "c4f2c0f", with "-dirty" if there were uncommitted changes
const char *fw_build_date(void);   // "Dec 13 2026"

#endif // APP_VERSION_H
