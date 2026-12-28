#!/bin/sh
# Clang wrapper for Blood on Linux.
#
# pkg/ui's linux/shell_linux.c uses GNU-style inline assembly
# (__asm__ ".section .deplibs,...") to declare its shared-library deps.
# Recent Clang (23, as shipped by Arch) disables GNU inline asm by
# default, so the build dies with "GNU-style inline assembly is disabled".
# Blood does not forward CFLAGS to clang, and BLOOD_CC must be a single
# executable path, so this wrapper injects -fgnu-inline-asm instead.
# Set BLOOD_REAL_CC to use a specific clang binary.
exec "${BLOOD_REAL_CC:-clang}" -fgnu-inline-asm "$@"
