/* SPDX-License-Identifier: GPL-3.0-or-later
 * Which virtual pad must follow a change of signed-in users. Pure logic, no
 * Sony calls: main.c reads the console and carries the answers out, and
 * tools/users_test.c runs the same code on the host. */
#pragma once
#include <stdint.h>

#define USERS_MAX 16          /* list slots read; Sony fills unused ones with -1 */
#define USERS_PADS 4

struct users_state {
    int ok;                   /* the login list could be read */
    int n;
    int32_t ids[USERS_MAX];   /* signed-in users */
    int32_t fg;               /* foreground user, -1 = none */
};

/* Events drained since the last look (sceUserServiceGetEvent), so that a
 * sign-out and sign-in quicker than one poll still counts as a sign-out. */
struct users_events {
    int n_out, n_in;
    int32_t out[USERS_MAX], in[USERS_MAX];
};

struct users_pad {
    int exists;               /* a virtual pad is up */
    int32_t user;             /* the user we bound it to or saw it take, -1 = unknown */
    int with_users;           /* made while someone was signed in */
};

enum users_act { USERS_KEEP, USERS_RELEASE, USERS_ADOPT };

struct users_action {
    enum users_act act;
    int32_t user;             /* ADOPT: the new owner; RELEASE: the user who left, or -1 */
    const char *why;
};

int users_has(const struct users_state *s, int32_t id);

/* What each pad must do after the change prev -> cur. */
void users_plan(const struct users_state *prev, const struct users_state *cur,
                const struct users_events *ev, const struct users_pad pads[USERS_PADS],
                struct users_action out[USERS_PADS]);

/* The user a new pad goes to: the foreground user, only when signed in and
 * no other pad is up; -1 lets the console ask. After its user signed out the
 * console always asks, as it does for a DualSense. */
int32_t users_pick(const struct users_state *cur, int32_t fg, int32_t initial, int other_pads,
                   int after_signout);
