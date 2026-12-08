/* SPDX-License-Identifier: GPL-3.0-or-later
 * The console's controller bus (libSceMbus), read-only: who owns a pad, and
 * whether the console still has it at all ("Turn off" in the controller
 * menu removes it there, while the virtual pad itself lives on). */
#pragma once
#include <stdint.h>

/* Loads libSceMbus and runs its Init on a thread of its own: Init has no
 * time limit and once hung another payload. */
void mbus_start(void (*log)(const char *fmt, ...));

/* 1 ready, 0 still starting, -1 unavailable (the reason is logged once). */
int mbus_state(long now_ms);

/* 0 with the owner (a user id, 0 = nobody) and whether the console turned
 * the pad off, or the bus's error code: the device is no longer on the bus. */
int mbus_owner(uint64_t device, uint32_t *owner, int *off);
