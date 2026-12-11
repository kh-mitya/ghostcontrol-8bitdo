/* SPDX-License-Identifier: GPL-3.0-or-later
 * XInput ("Xbox 360 controller") over USB: 20-byte report, wMaxPacketSize 32.
 *
 *   0      always 0x00 (xpad refuses anything else)
 *   1      always 0x14, the report length
 *   2      d-pad 0x01 up, 0x02 down, 0x04 left, 0x08 right;
 *          start 0x10, back 0x20, L3 0x40, R3 0x80
 *   3      LB 0x01, RB 0x02, guide 0x04, A 0x10, B 0x20, X 0x40, Y 0x80
 *   4-5    LT, RT
 *   6-7    left X  (int16 LE, 0 centred, up/right positive)
 *   8-9    left Y
 *   10-11  right X
 *   12-13  right Y
 *
 * Taken from the Linux driver, not from memory: xpad360_process_packet in
 * drivers/input/joystick/xpad.c (buttons data[2]/data[3], triggers data[4]/[5],
 * sticks data[6..13], and `~` on both Y axes because XInput counts up positive
 * while the pad we fake counts up negative). The remaining 6 bytes are padding
 * and are not read. */
#include "xinput_pad.h"
#include <errno.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <dev/usb/usb.h>
#include <dev/usb/usb_ioctl.h>
#include <dev/usb/usb_endian.h>

static uint8_t stick(int16_t v) {
    return (uint8_t)(((int32_t)v + 32768) >> 8);   /* -32768..32767 -> 0..255 */
}

static int16_t axis16(const uint8_t *p) {
    return (int16_t)(uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

int xinput_handle_packet(const uint8_t *b, uint32_t len, struct gc_input *o) {
    if (!b || !o || len < 14 || b[0] != 0x00) return 0;
    uint32_t btn = 0;
    if (b[2] & 0x01) btn |= GI_BIT(GI_UP);
    if (b[2] & 0x02) btn |= GI_BIT(GI_DOWN);
    if (b[2] & 0x04) btn |= GI_BIT(GI_LEFT);
    if (b[2] & 0x08) btn |= GI_BIT(GI_RIGHT);
    if (b[2] & 0x10) btn |= GI_BIT(GI_MENU);   /* start */
    if (b[2] & 0x20) btn |= GI_BIT(GI_VIEW);   /* back */
    if (b[2] & 0x40) btn |= GI_BIT(GI_LS);
    if (b[2] & 0x80) btn |= GI_BIT(GI_RS);
    if (b[3] & 0x01) btn |= GI_BIT(GI_LB);
    if (b[3] & 0x02) btn |= GI_BIT(GI_RB);
    if (b[3] & 0x04) btn |= GI_BIT(GI_XBOX);   /* guide, the PS button */
    if (b[3] & 0x10) btn |= GI_BIT(GI_A);
    if (b[3] & 0x20) btn |= GI_BIT(GI_B);
    if (b[3] & 0x40) btn |= GI_BIT(GI_X);
    if (b[3] & 0x80) btn |= GI_BIT(GI_Y);
    o->buttons = btn;
    o->lt = b[4];
    o->rt = b[5];
    o->lx = stick(axis16(b + 6));
    o->ly = (uint8_t)(255u - stick(axis16(b + 8)));
    o->rx = stick(axis16(b + 10));
    o->ry = (uint8_t)(255u - stick(axis16(b + 12)));
    return 1;
}

/* See xinput_pad.h: the class SET_REPORT the console accepts. */
int xinput_wake(int fd) {
    struct usb_ctl_request req;
    uint8_t led[3] = { 0x01, 0x03, 0x02 };
    int r;
    memset(&req, 0, sizeof req);
    req.ucr_data = led;
    req.ucr_request.bmRequestType = 0x21;          /* host->dev, class, interface */
    req.ucr_request.bRequest = 0x09;               /* SET_REPORT */
    USETW(req.ucr_request.wValue, 0x0200);         /* output report, id 0 */
    USETW(req.ucr_request.wIndex, 0x0000);
    USETW(req.ucr_request.wLength, sizeof led);
    errno = 0;
    r = ioctl(fd, USB_DO_REQUEST, &req);
    return r == 0 ? 0 : -errno;
}
