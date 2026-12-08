/* SPDX-License-Identifier: GPL-3.0-or-later
 * As ps5upload's vinput companion (payload/src/vinput_mbus.c) and
 * ProsperoSunshine (profile_seat.c, measured on FW 10.20): functions by NID,
 * sceMbusInit(0, 0) before any of them, sceMbusGetDeviceInfo_ takes exactly
 * 0x100 bytes with the owner at +0xC8. Only the owner and the "turned off"
 * byte are read here: nothing is ever bound, the console's own dialog does. */
#include "mbus.h"
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <ps5/kernel.h>
#include <ps5/nid.h>

extern int sceKernelLoadStartModule(const char *path, size_t args, const void *argp, uint32_t flags,
                                    const void *option, int *result);

#define INFO_SIZE  0x100
#define INFO_OWNER 0xC8
#define INFO_OFF   0x11    /* 0 -> 1 when "Turn off" is chosen in the controller menu
                              (seen on 12.60; the device stays on the bus) */
#define INIT_WAIT  15000   /* Init retries its connect 50 x 100 ms: 5 s, plus margin */

typedef int (*init_fn)(uint64_t, uint64_t);
typedef int (*info_fn)(uint64_t device, void *info, uint32_t size);

static void (*g_log)(const char *fmt, ...);
static init_fn g_init;
static info_fn g_info;
static volatile int g_state;   /* 0 starting, 1 ready, -1 unavailable */
static volatile int g_rc;
static long g_since = -1;

static void *resolve(uint32_t lib, const char *sym) {
    char nid[12];
    intptr_t p = kernel_dynlib_resolve(getpid(), lib, nid_encode(sym, nid));
    /* A failed lookup is 0 or a small number: calling it would end the process. */
    if (p <= 0x10000 || (uint64_t)p >= 0x0000800000000000ull) {
        g_log("console bus: %s not found", sym);
        return NULL;
    }
    return (void *)p;
}

static void *init_thread(void *arg) {
    (void)arg;
    syscall(SYS_thr_set_name, -1, "gc-8bitdo.elf");
    int rc = g_init(0, 0);
    g_rc = rc;
    g_state = rc == 0 ? 1 : -1;
    return NULL;
}

void mbus_start(void (*log)(const char *fmt, ...)) {
    uint32_t lib = 0;
    int start = 0;
    pthread_t t;
    g_log = log;
    if (kernel_dynlib_handle(getpid(), "libSceMbus.sprx", &lib) != 0) {
        int h = sceKernelLoadStartModule("/system/common/lib/libSceMbus.sprx", 0, NULL, 0, NULL, &start);
        if (h < 0) { g_log("console bus: libSceMbus not loaded (0x%08x)", (unsigned)h); g_state = -1; return; }
        lib = (uint32_t)h;
    }
    g_init = (init_fn)resolve(lib, "sceMbusInit");
    g_info = (info_fn)resolve(lib, "sceMbusGetDeviceInfo_");
    if (!g_init || !g_info || pthread_create(&t, NULL, init_thread, NULL) != 0) { g_state = -1; return; }
    pthread_detach(t);
    g_since = 0;   /* set by the first mbus_state call */
}

int mbus_state(long now) {
    static int said;
    if (g_state == 0 && g_since >= 0) {
        if (!g_since) g_since = now;
        if (now - g_since < INIT_WAIT) return 0;
        g_state = -1;   /* the thread may never return; it is left alone */
    }
    if (!said && g_state != 0) {
        said = 1;
        if (g_state == 1) g_log("console bus: ready");
        else g_log("console bus unavailable (Init 0x%08x): a pad turned off in the console's menu is not seen",
                   (unsigned)g_rc);
    }
    return g_state;
}

int mbus_owner(uint64_t device, uint32_t *owner, int *off) {
    uint8_t info[INFO_SIZE];
    memset(info, 0, sizeof(info));
    int rc = g_info(device, info, sizeof(info));
    if (rc == 0) { memcpy(owner, info + INFO_OWNER, sizeof(*owner)); *off = info[INFO_OFF] != 0; }
    return rc;
}
