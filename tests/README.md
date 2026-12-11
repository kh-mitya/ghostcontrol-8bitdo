# Host tests

No PS5 SDK, no docker, no console. Everything here runs on any Linux box with a
C compiler:

```
bash tests/run.sh
```

The script compiles each test into `tests/build/`, runs it, prints `ok`/`FAIL`
per test, and exits non-zero if anything failed. Compiler flags:
`cc -O1 -Wall -Wextra -I src -I tests/shim`.

## What is covered

| test | what it checks |
|---|---|
| `test_xinput.c` | `xinput_handle_packet`: A/B/X/Y, LB/RB, Guide, Start (`GI_MENU`), View, L3/R3, all eight d-pad directions, LT/RT 0..255, sticks (centre, ±32767, Y inverted so up is 0), and that a short or malformed report is refused without touching the caller's state |
| `test_ds4.c` | `ds4_handle_packet`: face buttons by position, L1/R1, share/options, L3/R3, guide, touchpad click, all eight hat directions, analog L2/R2, sticks (0x80 centre, 0x00/0xFF ends), and that a report of the wrong length or the Bluetooth layout returns 0 and changes nothing |
| `test_guard.c` | `gc_usb_parse_config` on synthetic configuration descriptors: HID 03/00/00 with a 64-byte IN (Switch and DualShock 4), ff/5d/01 with a 32-byte IN (XInput), ff/47/d0 (GIP); refusals for storage, hub, audio, GIP without an OUT endpoint, a wrong interface count, a truncated descriptor, an endpoint count that does not match, and `alt != 0` |
| `test_mapper.c` | `mapper_defaults`/`mapper_apply` (buttons by position, analog triggers and their threshold, sticks, dead zone), a `mapper_format` → `mapper_parse` round trip, a bad profile line reported by number without touching the target, and the profile-name lookup |

## What is not covered, and why

- **`switch_pad.c`, `gip_pad.c`** — they include `usb_io.h`, which pulls the SDK's
  `dev/usb/usb_ioctl.h` and issues `USB_FS_*` ioctls inside the parsers
  themselves. On the host there is no such kernel, so a test would only exercise a
  stub. (They also need the Switch handshake state machine, which talks to the
  device mid-parse.)
- **`main.c`** — the slot loop, pad creation and the console dialogs are tied to
  `ScePad*`, `SceUserService*` and `sceKernel*`; nothing of that exists off the
  console.
- **`usb_guard.c`'s descriptor reading** (`gc_usb_inspect`) — it ioctls a real fd;
  only the pure parser from the header is tested here.

## `tests/shim`

Minimal stand-ins for `dev/usb/usb.h`, `usb_ioctl.h` and `usb_endian.h`, enough to
compile the two report parsers on a host: endpoint struct, the `USB_FS_*` request
ids, `USETW`/`UGETW`. Nothing there talks to hardware and nothing in `src/` was
changed for the tests.
