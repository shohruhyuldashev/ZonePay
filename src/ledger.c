#include "ledger.h"

void account_init(Account *a, long balance, long daily_cap) {
    a->balance = balance;
    a->held = 0;
    a->captured_today = 0;
    a->daily_cap = daily_cap;
    for (int i = 0; i < MAX_HOLDS; i++) {
        a->holds[i].active = 0;
        a->holds[i].orig = 0;
        a->holds[i].remaining = 0;
    }
}

long available(const Account *a) {
    return a->balance - a->held;
}

int authorize(Account *a, long amount) {
    if (amount <= 0) return -1;
    if (amount > available(a)) return -1;

    for (int i = 0; i < MAX_HOLDS; i++) {
        if (!a->holds[i].active) {
            a->holds[i].active = 1;
            a->holds[i].orig = amount;
            a->holds[i].remaining = amount;
            a->held += amount;
            return i;
        }
    }
    return -1;
}

long capture(Account *a, int h, long amount) {
    if (h < 0 || h >= MAX_HOLDS) return -1;

    Hold *hold = &a->holds[h];
    if (!hold->active) return -1;
    if (amount <= 0 || amount > hold->remaining) return -1;
    if (a->captured_today + amount > a->daily_cap) return -1;

    a->balance        -= amount;
    a->captured_today += amount;
    a->held           -= amount;
    hold->remaining   -= amount;
    if (hold->remaining == 0) hold->active = 0;
    return amount;
}

int cancel(Account *a, int h) {
    if (h < 0 || h >= MAX_HOLDS) return -1;

    Hold *hold = &a->holds[h];
    if (!hold->active) return -1;

    a->held        -= hold->orig;
    hold->active    = 0;
    hold->remaining = 0;
    return 0;
}
