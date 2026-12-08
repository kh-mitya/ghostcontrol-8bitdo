/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "users.h"

static int valid(int32_t u) { return u != -1 && u != 0; }

int users_has(const struct users_state *s, int32_t id) {
    if (!valid(id)) return 0;
    for (int i = 0; i < s->n; i++)
        if (s->ids[i] == id) return 1;
    return 0;
}

static int in_list(const int32_t *list, int n, int32_t id) {
    for (int i = 0; i < n; i++)
        if (list[i] == id) return 1;
    return 0;
}

/* Users signed in now who were not before, or who signed in again in between. */
static int newcomers(const struct users_state *prev, const struct users_state *cur,
                     const struct users_events *ev, int32_t *out) {
    int n = 0;
    for (int i = 0; i < cur->n; i++) {
        int32_t u = cur->ids[i];
        if (!valid(u)) continue;
        if (!prev->ok || !users_has(prev, u) || (ev && in_list(ev->in, ev->n_in, u)))
            out[n++] = u;
    }
    return n;
}

void users_plan(const struct users_state *prev, const struct users_state *cur,
                const struct users_events *ev, const struct users_pad pads[USERS_PADS],
                struct users_action out[USERS_PADS]) {
    int32_t fresh[USERS_MAX];
    int n_fresh = cur->ok ? newcomers(prev, cur, ev, fresh) : 0;
    int up = 0, unbound = 0, left = cur->ok && ev && ev->n_out > 0;
    for (int i = 0; cur->ok && prev->ok && i < prev->n; i++)
        if (!users_has(cur, prev->ids[i])) left = 1;
    for (int i = 0; i < USERS_PADS; i++) {
        out[i].act = USERS_KEEP; out[i].user = -1; out[i].why = "";
        if (!pads[i].exists) continue;
        up++;
        if (pads[i].user == -1) unbound++;
    }
    if (!cur->ok) return;   /* no telling who is signed in: leave every pad as it is */

    for (int i = 0; i < USERS_PADS; i++) {
        const struct users_pad *p = &pads[i];
        struct users_action *a = &out[i];
        if (!p->exists) continue;
        int32_t u = p->user;
        if (u != -1) {
            if (!users_has(cur, u)) {
                a->act = USERS_RELEASE; a->user = u; a->why = "user signed out";
            } else if (ev && in_list(ev->out, ev->n_out, u)) {
                a->act = USERS_RELEASE; a->user = u;
                a->why = in_list(ev->in, ev->n_in, u) ? "user signed out and in again" : "user signed out (event)";
            } else if (up == 1 && n_fresh == 1 && cur->fg == fresh[0] && prev->ok && prev->fg == u) {
                /* Switch User from this pad: the console hands the pad to the new user. */
                a->act = USERS_ADOPT; a->user = fresh[0]; a->why = "switched user";
            }
            continue;
        }
        if (cur->n == 0) {
            /* Nobody left: a pad made for a user goes; one made on the sign-in
             * screen stays, it is how the next user signs in. */
            if (p->with_users) { a->act = USERS_RELEASE; a->why = "everyone signed out"; }
        } else if (left && p->with_users) {
            /* Its owner was picked in the console's dialog, so it is not known:
             * the one who left may be it. Made again on the next press. */
            a->act = USERS_RELEASE; a->why = "a user signed out, owner unknown";
        } else if (n_fresh == 1 && unbound == 1) {
            a->act = USERS_ADOPT; a->user = fresh[0]; a->why = "user signed in";
        }
    }
}

int32_t users_pick(const struct users_state *cur, int32_t fg, int32_t initial, int other_pads,
                   int after_signout) {
    if (other_pads || after_signout) return -1;
    if (!cur->ok) return valid(fg) ? fg : valid(initial) ? initial : -1;
    /* The initial user can be one who already signed out: never bind to that. */
    if (users_has(cur, fg)) return fg;
    if (cur->n == 1 && users_has(cur, initial)) return initial;
    return -1;
}
