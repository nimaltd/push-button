/**
 * @file        pb_version.h
 * @brief       The version of pb, written by libNIMA from libnima.yml.
 *
 * Change version: in libnima.yml, not this file. libNIMA writes it again on every
 * install, and its editor whenever it saves libnima.yml.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef PB_VERSION_H
#define PB_VERSION_H

#define PB_VERSION_MAJOR      2
#define PB_VERSION_MINOR      0
#define PB_VERSION_PATCH      0

/** The version as one number, for #if PB_VERSION >= PB_VERSION_OF(1, 2, 0). */
#define PB_VERSION_OF(major, minor, patch)  ((major) * 65536UL + (minor) * 256UL + (patch))
#define PB_VERSION            PB_VERSION_OF(PB_VERSION_MAJOR, PB_VERSION_MINOR, PB_VERSION_PATCH)

/** The version as text, such as "1.2.0", made from the three numbers. */
#define PB_VERSION_STRING     PB_VERSION_TEXT(PB_VERSION_MAJOR) "." \
                              PB_VERSION_TEXT(PB_VERSION_MINOR) "." \
                              PB_VERSION_TEXT(PB_VERSION_PATCH)
#define PB_VERSION_TEXT(x)    PB_VERSION_TEXT_(x)
#define PB_VERSION_TEXT_(x)   #x

#endif /* PB_VERSION_H */
