/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <stdint.h>

/* Host stand-in for the PS5 / FreeBSD USB headers, only as far as the pad
 * parsers need them. Real headers live in the payload SDK; tests never touch
 * a device. */

typedef uint8_t uByte;
typedef uint16_t uWord;

struct usb_fs_endpoint {
    void **ppBuffer;
    uint32_t *pLength;
    uint32_t nFrames;
    uint16_t timeout;
    uint16_t flags;
    uint32_t aFrames;
    uint32_t status;
};

#define USB_FS_FLAG_SINGLE_SHORT_OK 0x0001
#define USB_FS_FLAG_MULTI_SHORT_OK  0x0002
#define USB_FS_FLAG_CLEAR_STALL     0x0008

#define USETW(x, v) do { (x)[0] = (uint8_t)((v) & 0xff); (x)[1] = (uint8_t)(((v) >> 8) & 0xff); } while (0)
#define UGETW(x) ((uint16_t)((x)[0] | ((uint16_t)(x)[1] << 8)))
