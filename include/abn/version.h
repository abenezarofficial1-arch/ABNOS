/*
 * ABN OS - single source of truth for version information.
 *
 * Nothing else in the tree may hard-code a version string; everything must
 * come from here (including the build system, which reads these macros only
 * through the kernel, and the boot screen).
 */
#ifndef ABN_VERSION_H
#define ABN_VERSION_H

#define ABN_OS_NAME        "ABN OS"
#define ABN_VERSION_MAJOR  0
#define ABN_VERSION_MINOR  0
#define ABN_VERSION_PATCH  1
#define ABN_VERSION_STRING "0.0.1"
#define ABN_GENERATION     "v0"
#define ABN_CODENAME       "Newborn"

#endif /* ABN_VERSION_H */
