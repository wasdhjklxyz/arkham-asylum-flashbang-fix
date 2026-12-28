/* Shared by the payloads: find the running game.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <string.h>

#include <sys/sysctl.h>
#include <sys/types.h>
#include <sys/user.h>

static inline pid_t find_game(void) {
  int mib[4] = {CTL_KERN, KERN_PROC, KERN_PROC_PROC, 0};
  static char buf[1 << 20];
  size_t len = sizeof(buf);

  if (sysctl(mib, 4, buf, &len, 0, 0)) {
    return -1;
  }
  for (char *p = buf; p < buf + len;) {
    struct kinfo_proc *ki = (struct kinfo_proc *)p;
    if (!strcmp(ki->ki_comm, "eboot.bin")) {
      return ki->ki_pid;
    }
    p += ki->ki_structsize;
  }
  return -1;
}
