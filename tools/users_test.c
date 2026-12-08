/* SPDX-License-Identifier: GPL-3.0-or-later
 * Host test of src/users.c: every sign-in/out case of the scenario table in
 * bugreports/2026-12-08-logout-ghost-pad/SCENARIOS.md. `make test`. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "users.h"

#define A 0x18dae7d5    /* Mitya */
#define B 0x18dae7d6    /* Sofi */
#define G 0x10000042    /* a guest */

static int fails, runs;

static struct users_state st(int ok, int fg, int n, ...) {
    struct users_state s;
    va_list ap;
    memset(&s, 0, sizeof(s));
    s.ok = ok; s.fg = fg; s.n = n;
    va_start(ap, n);
    for (int i = 0; i < n; i++) s.ids[i] = va_arg(ap, int);
    va_end(ap);
    return s;
}

static struct users_pad pad(int user, int with_users) {
    struct users_pad p = { 1, user, with_users };
    return p;
}

static const struct users_pad NONE = { 0, -1, 0 };

static void expect(const char *name, struct users_state prev, struct users_state cur,
                   const struct users_events *ev, struct users_pad p0, struct users_pad p1,
                   enum users_act a0, int u0, enum users_act a1, int u1) {
    struct users_pad pads[USERS_PADS] = { p0, p1, NONE, NONE };
    struct users_action out[USERS_PADS];
    users_plan(&prev, &cur, ev, pads, out);
    runs++;
    int ok = out[0].act == a0 && out[1].act == a1 &&
             (a0 == USERS_KEEP || out[0].user == u0) && (a1 == USERS_KEEP || out[1].user == u1) &&
             out[2].act == USERS_KEEP && out[3].act == USERS_KEEP;
    static const char *names[] = { "KEEP", "RELEASE", "ADOPT" };
    printf("%s %-62s pad1 %-7s 0x%08x  pad2 %-7s 0x%08x %s%s\n", ok ? "ok  " : "FAIL", name,
           names[out[0].act], (unsigned)out[0].user, names[out[1].act], (unsigned)out[1].user,
           out[0].why, out[1].why[0] ? " / " : "");
    if (!ok) fails++;
}

static void pick(const char *name, struct users_state cur, int fg, int initial, int others, int want) {
    int got = users_pick(&cur, fg, initial, others, 0);
    runs++;
    printf("%s %-62s -> 0x%08x\n", got == want ? "ok  " : "FAIL", name, (unsigned)got);
    if (got != want) fails++;
}

int main(void) {
    const enum users_act K = USERS_KEEP, R = USERS_RELEASE, D = USERS_ADOPT;
    struct users_events none = {0}, out_in_a = {0}, out_a = {0};
    out_in_a.n_out = 1; out_in_a.out[0] = A; out_in_a.n_in = 1; out_in_a.in[0] = A;
    out_a.n_out = 1; out_a.out[0] = A;

    puts("-- sign-out");
    expect("S1 A signs out (from the pad or another controller), nobody left",
           st(1, A, 1, A), st(1, -1, 0), &none, pad(A, 1), NONE, R, A, K, 0);
    expect("S1 same, the sign-out event alone (list not updated yet)",
           st(1, A, 1, A), st(1, A, 1, A), &out_a, pad(A, 1), NONE, R, A, K, 0);
    expect("S2 quick: A out and in again within one poll",
           st(1, A, 1, A), st(1, A, 1, A), &out_in_a, pad(A, 1), NONE, R, A, K, 0);
    expect("S3 two users, pad with B, A (DualSense) signs out",
           st(1, A, 2, A, B), st(1, B, 1, B), &none, pad(B, 1), NONE, K, 0, K, 0);
    expect("S3 two users, pad with B, B signs out",
           st(1, A, 2, A, B), st(1, A, 1, A), &none, pad(B, 1), NONE, R, B, K, 0);
    expect("S3 two users, pad with A, A signs out, B stays",
           st(1, A, 2, A, B), st(1, B, 1, B), &none, pad(A, 1), NONE, R, A, K, 0);
    expect("S4 two GC pads (A, B), A signs out",
           st(1, A, 2, A, B), st(1, B, 1, B), &none, pad(A, 1), pad(B, 1), R, A, K, 0);
    expect("S4 two GC pads (A, B), everyone signs out",
           st(1, A, 2, A, B), st(1, -1, 0), &none, pad(A, 1), pad(B, 1), R, A, R, B);

    puts("-- switch user");
    expect("S5 Switch User A->B from the pad, A stays signed in",
           st(1, A, 1, A), st(1, B, 2, A, B), &none, pad(A, 1), NONE, D, B, K, 0);
    expect("S5 Switch User A->B, A is signed out by it",
           st(1, A, 1, A), st(1, B, 1, B), &none, pad(A, 1), NONE, R, A, K, 0);
    expect("S5 Switch User A->guest from the pad",
           st(1, A, 1, A), st(1, G, 2, A, G), &none, pad(A, 1), NONE, D, G, K, 0);
    expect("S6 B signs in on a DualSense, foreground stays A: pad stays with A",
           st(1, A, 1, A), st(1, A, 2, A, B), &none, pad(A, 1), NONE, K, 0, K, 0);
    expect("S6 foreground A->B, both already signed in: pad not taken",
           st(1, A, 2, A, B), st(1, B, 2, A, B), &none, pad(A, 1), NONE, K, 0, K, 0);
    expect("S6 two GC pads (A, unbound), B signs in: the unbound one is B's",
           st(1, A, 1, A), st(1, B, 2, A, B), &none, pad(A, 1), pad(-1, 1), K, 0, D, B);

    puts("-- sign-in screen and unbound pads");
    expect("S7 nobody signed in, pad made on the sign-in screen stays",
           st(1, -1, 0), st(1, -1, 0), &none, pad(-1, 0), NONE, K, 0, K, 0);
    expect("S7 that pad signs A in: the pad is A's",
           st(1, -1, 0), st(1, A, 1, A), &none, pad(-1, 0), NONE, D, A, K, 0);
    expect("S7 the sign-in event alone also counts",
           st(1, A, 1, A), st(1, A, 1, A), &(struct users_events){ .n_in = 1, .in = { A } },
           pad(-1, 0), NONE, D, A, K, 0);
    expect("S8 unbound pad (dialog), everyone signs out",
           st(1, A, 1, A), st(1, -1, 0), &none, pad(-1, 1), NONE, R, -1, K, 0);
    expect("S8 unbound pad (dialog), B signs in: B took it",
           st(1, A, 1, A), st(1, A, 2, A, B), &none, pad(-1, 1), NONE, D, B, K, 0);
    expect("S8 unbound pad (dialog, owner B already signed in), B signs out",
           st(1, A, 2, A, B), st(1, A, 1, A), &none, pad(A, 1), pad(-1, 1), K, 0, R, -1);
    expect("S8 unbound pad (dialog), A signs out, B stays: released too (owner unknown)",
           st(1, A, 2, A, B), st(1, B, 1, B), &none, pad(-1, 1), NONE, R, -1, K, 0);
    expect("S8 two unbound pads, one new user: no guess",
           st(1, -1, 0), st(1, A, 1, A), &none, pad(-1, 0), pad(-1, 0), K, 0, K, 0);

    puts("-- unknown state");
    expect("S9 login list unreadable: nothing changes",
           st(1, A, 1, A), st(0, -1, 0), &none, pad(A, 1), pad(-1, 1), K, 0, K, 0);
    expect("S9 list readable again after a failure, A still in: kept",
           st(0, -1, 0), st(1, A, 1, A), &none, pad(A, 1), NONE, K, 0, K, 0);
    expect("S9 no pads: nothing to do",
           st(1, A, 1, A), st(1, -1, 0), &none, NONE, NONE, K, 0, K, 0);

    puts("-- which user a new pad gets");
    pick("P1 foreground A signed in", st(1, A, 1, A), A, A, 0, A);
    pick("P2 another pad is up: the console asks", st(1, A, 1, A), A, A, 1, -1);
    pick("P3 sign-in screen, initial user A signed out: unbound", st(1, -1, 0), -1, A, 0, -1);
    pick("P4 no foreground, initial A the only one signed in", st(1, -1, 1, A), -1, A, 0, A);
    pick("P5 no foreground, two signed in: the console asks", st(1, -1, 2, A, B), -1, A, 0, -1);
    pick("P6 foreground B signed in", st(1, B, 2, A, B), B, A, 0, B);
    pick("P7 list unreadable: foreground as before", st(0, -1, 0), A, B, 0, A);
    pick("P8 list unreadable, no foreground: initial as before", st(0, -1, 0), -1, B, 0, B);

    {   /* after a sign-out the console asks, as for a DualSense */
        struct users_state cur = st(1, B, 1, B);
        int got = users_pick(&cur, B, B, 0, 1);
        runs++;
        printf("%s %-62s -> 0x%08x\n", got == -1 ? "ok  " : "FAIL", "P9 pad released by a sign-out, B on screen: the console asks", (unsigned)got);
        if (got != -1) fails++;
    }
    printf("%d/%d passed\n", runs - fails, runs);
    return fails != 0;
}
