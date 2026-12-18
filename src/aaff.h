/**
 * aaff.h - Batman: Arkham Asylum detective mode flashbang fix
 *
 * Copyright (C) 2026 uiop <uiop@wasdhjkl.xyz>
 */

#ifndef AAFF_H
#define AAFF_H

#include <stddef.h>
#include <stdint.h>

/**
 * NOTE: web/app.js mirrors these values, keep them in sync
 */
/* Where to send a file the fix refuses (GitHub issue form) */
#define AAFF_ISSUE_URL                                                         \
  "https://github.com/wasdhjklxyz/arkham-asylum-flashbang-fix/issues/new"      \
  "?template=compatibility-report.yml"

enum aaff_status {
  AAFF_OK = 0,        // patched, *out holds the new file
  AAFF_ALREADY = 1,   // already patched, nothing to do
  AAFF_NOTPKG = 2,    // not an Unreal package at all
  AAFF_WRONGFILE = 3, // Unreal package, but not the BmGame.u we know
  AAFF_AMBIGUOUS = 4, // patch site matched more than once
  AAFF_CORRUPT = 5,   // looks like BmGame.u but fails to parse/decompress
  AAFF_NOMEM = 6,
  AAFF_BADARGS = 7,
};

/**
 * Parse, decompress and patch BmGame.u held in `in`.
 *
 * On AAFF_OK `*out` is a malloc'd buffer of `*out_len` bytes the caller
 * frees. On anything else `*out` and `*out_len` are untouched.
 */
enum aaff_status aaff_patch(const uint8_t *in, size_t len, uint8_t **out,
                            size_t *out_len);

/**
 * Human readable, single line description of a status.
 */
const char *aaff_strerror(enum aaff_status s);

#endif // AAFF_H
