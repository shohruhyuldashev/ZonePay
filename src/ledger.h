#ifndef LEDGER_H
#define LEDGER_H

/* ZonePay spending controls: pre-authorisation holds over a prepaid wallet. */

#define MAX_HOLDS 8

typedef struct {
    int  active;
    long orig;        /* amount originally authorised */
    long remaining;   /* part of the hold not yet captured */
} Hold;

typedef struct {
    long balance;         /* settled funds, in cents */
    long held;            /* funds reserved by active holds, in cents */
    long captured_today;  /* total captured today, in cents */
    long daily_cap;       /* maximum that may be captured per day, in cents */
    Hold holds[MAX_HOLDS];
} Account;

void account_init(Account *a, long balance, long daily_cap);
long available(const Account *a);
int  authorize(Account *a, long amount);
long capture(Account *a, int h, long amount);
int  cancel(Account *a, int h);

#endif /* LEDGER_H */
