/* Arkham Asylum (CUSA04601): stop detective mode's white flash.
 *
 * Send it once the game is in a map. It finds the loaded copy of
 * RViewPostProcess.SetValForScalarTwo and turns `ScalarTwoVal = Val` into
 * `ScalarTwoVal = 0.0`, like the PC fix. No file is changed.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <signal.h>

#include <ps5/kernel.h>

#include "scripts.h"

#define MAX_SETTERS 512

/* offsets inside a loaded UE3 property object */
#define OWNER 0x30
#define NAME 0x38
#define ELEMENT_SIZE 0x64
#define FIELD_OFFSET 0x70

/* RViewPostProcess's four members that have a setter: field offset and size */
static const struct {
  uint32_t offset, size;
} MEMBERS[] = {
    {0x68, 4},    /* ScalarOneVal */
    {0x74, 4},    /* ScalarTwoVal */
    {0x80, 4},    /* ScalarThreeVal */
    {0x8c, 0x10}, /* VectorOneVal */
};
#define SCALAR_TWO 1

/* Replaces everything after `Let, InstanceVar <ptr>`. Same length, padded with
 * Nothing, so the function's size stays valid. */
static const unsigned char PATCH[] = {
    0x1e, 0, 0, 0, 0,             /* FloatConst 0.0 */
    0x04, 0x0b,                   /* Return Nothing */
    0x0b, 0x0b, 0x0b, 0x0b, 0x53, /* padding, EndOfScript */
};
#define PATCH_AT 10
_Static_assert(PATCH_AT + sizeof(PATCH) == SCRIPT_SIZE, "patch must fit exactly");

static int is_member(const struct setter *s, int which) {
  return (uint32_t)u64_at(s->member_object, FIELD_OFFSET) == MEMBERS[which].offset &&
         u64_at(s->member_object, ELEMENT_SIZE - 4) >> 32 == MEMBERS[which].size;
}

/* All four setters must exist with the same owner class and parameter name. */
static int is_flash(const struct setter *all, int count, const struct setter *s) {
  if (!is_member(s, SCALAR_TWO)) {
    return 0;
  }
  for (int which = 0; which < 4; which++) {
    int seen = 0;
    for (int i = 0; i < count; i++) {
      seen += is_member(&all[i], which) &&
              u64_at(all[i].member_object, OWNER) == u64_at(s->member_object, OWNER) &&
              u64_at(all[i].param_object, NAME) == u64_at(s->param_object, NAME);
    }
    if (seen != 1) {
      return 0;
    }
  }
  return 1;
}

int main(void) {
  static struct setter setters[MAX_SETTERS];
  const struct setter *flash = NULL;
  unsigned char now[sizeof(PATCH)];
  pid_t pid = find_game();
  int matches = 0;

  signal(SIGPIPE, SIG_IGN);
  int found = pid < 0 ? -1 : find_setters(pid, setters, MAX_SETTERS);
  if (found < 0 || found > MAX_SETTERS) {
    puts("ERR could not scan the game");
    return 1;
  }
  for (int i = 0; i < found; i++) {
    if (is_flash(setters, found, &setters[i])) {
      flash = &setters[i];
      matches++;
    }
  }
  if (matches != 1) {
    printf("ERR %d matches in %d candidates, nothing changed "
           "(already patched, or not in a map yet?)\n", matches, found);
    return 1;
  }

  if (kernel_proc_copyin(pid, PATCH, flash->script + PATCH_AT, sizeof(PATCH)) ||
      kernel_proc_copyout(pid, flash->script + PATCH_AT, now, sizeof(now)) ||
      memcmp(now, PATCH, sizeof(PATCH))) {
    puts("ERR write failed");
    return 1;
  }
  printf("OK flash removed at 0x%lx\n", flash->script);
  return 0;
}
