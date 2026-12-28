# Needs prospero-clang from https://github.com/ps5-payload-dev/sdk in PATH.

flashfix.elf: flashfix.c scripts.h game.h
	prospero-clang -std=gnu11 -O2 -Wall -Wextra -Werror -o $@ $< -lkernel_sys

clean:
	$(RM) flashfix.elf

.PHONY: clean
