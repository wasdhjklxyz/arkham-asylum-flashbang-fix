/* Shared by the flash payloads: find loaded script functions shaped like
 * `Member = Param`, which in memory are  0f 01 <ptr> 00 <ptr> 04 0b 53.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ps5/mdbg.h>

#include "game.h"

#define SCRIPT_SIZE 22
#define OBJECT_SIZE 192
#define SCAN_CHUNK (4u << 20)

struct setter {
  uint64_t script, member, param;
  unsigned char member_object[OBJECT_SIZE], param_object[OBJECT_SIZE];
};

static inline uint64_t u64_at(const unsigned char *object, size_t offset) {
  uint64_t value;
  memcpy(&value, object + offset, sizeof(value));
  return value;
}

/* Returns how many were found (storing at most max), or -1. */
static inline int find_setters(pid_t pid, struct setter *out, int max) {
  static unsigned char buf[SCAN_CHUNK + SCRIPT_SIZE - 1];
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_VMMAP, pid};
  size_t len = 0;
  int found = 0;
  char *map;

  if (sysctl(mib, 4, NULL, &len, NULL, 0) || !(map = malloc(len * 2))) {
    return -1;
  }
  len *= 2; /* the map can grow between the two calls */
  if (sysctl(mib, 4, map, &len, NULL, 0)) {
    free(map);
    return -1;
  }

  for (char *p = map; p < map + len;) {
    struct kinfo_vmentry *e = (struct kinfo_vmentry *)p;
    const int rw = KVME_PROT_READ | KVME_PROT_WRITE;

    if (e->kve_structsize <= 0) {
      break;
    }
    p += e->kve_structsize;
    if ((e->kve_protection & rw) != rw) {
      continue; /* scripts live in ordinary read-write memory */
    }
    for (uint64_t at = e->kve_start; at < e->kve_end; at += SCAN_CHUNK) {
      size_t n = e->kve_end - at;

      if (n > sizeof(buf)) {
        n = sizeof(buf); /* overlaps the next chunk, so no match is split */
      }
      if (mdbg_copyout(pid, at, buf, n)) {
        continue;
      }
      for (size_t i = 0; i + SCRIPT_SIZE <= n; i++) {
        const unsigned char *s = buf + i;
        struct setter hit;

        if (s[0] != 0x0f || s[1] != 0x01 || s[10] != 0x00 || s[19] != 0x04 ||
            s[20] != 0x0b || s[21] != 0x53) {
          continue;
        }
        hit.script = at + i;
        hit.member = u64_at(s, 2);
        hit.param = u64_at(s, 11);
        if ((hit.member | hit.param) & 7 ||
            mdbg_copyout(pid, hit.member, hit.member_object, OBJECT_SIZE) ||
            mdbg_copyout(pid, hit.param, hit.param_object, OBJECT_SIZE)) {
          continue;
        }
        if (found < max) {
          out[found] = hit;
        }
        found++;
      }
    }
  }
  free(map);
  return found;
}
