/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdint.h>
#include "input.h"

/* XInput, the "Xbox 360 controller" protocol: interface ff/5d/01, a 20-byte
 * report on a 32-byte interrupt IN. Input only — rumble is the separate 8-byte
 * output packet. A pad that says XInput but never streams (the 8BitDo adapter in
 * X-input mode does exactly that on a PS5) is handed back by slot_poll. */

/* The one handshake the console accepts on such a pad: a class SET_REPORT on EP0 —
 * 0x21 / bRequest 0x09, wValue 0x0200, wIndex 0, 3 bytes 01 03 02 (the Xbox 360
 * player-1 LED). The vendor wake-up (0xc1/0x01) is refused here with errno 5 and is
 * not sent any more. 0 when accepted, otherwise a negative errno. */
int xinput_wake(int fd);

/* 1: out was filled with controller state; 0: not an input report */
int xinput_handle_packet(const uint8_t *buf, uint32_t len, struct gc_input *out);
