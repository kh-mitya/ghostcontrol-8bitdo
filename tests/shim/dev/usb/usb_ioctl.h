/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <dev/usb/usb.h>

/* Host stand-in: the parsers only carry these structs around, they never
 * issue an ioctl themselves (sending lives in main.c). */

struct usb_fs_start { uint32_t ep_index; };
struct usb_fs_complete { uint32_t ep_index; };
struct usb_fs_stop { uint32_t ep_index; };

#define USB_FS_START     0x7001
#define USB_FS_COMPLETE  0x7002
#define USB_FS_STOP      0x7003
#define USB_FS_INIT      0x7004
#define USB_FS_UNINIT    0x7005
#define USB_FS_OPEN      0x7006
#define USB_FS_CLOSE     0x7007
