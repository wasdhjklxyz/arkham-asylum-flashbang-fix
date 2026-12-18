/**
 * sha256.h - SHA-256 (FIPS 180-4)
 *
 * Copyright (C) 2026 uiop <uiop@wasdhjkl.xyz>
 */

#ifndef AAFF_SHA256_H
#define AAFF_SHA256_H

#include <stddef.h>
#include <stdint.h>

/**
 * Write the lowercase hex SHA-256 of `data[0..len)` to `out`, NUL-terminated.
 * `data` may be NULL only when `len` is 0.
 */
void aaff_sha256_hex(const uint8_t *data, size_t len, char out[65]);

#endif // AAFF_SHA256_H
