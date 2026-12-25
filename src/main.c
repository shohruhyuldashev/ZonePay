#include <stdio.h>
#include "ledger.h"

int main(void) {
    Account a;
    account_init(&a, 10000, 20000);   /* 100.00 balance, 200.00 daily cap */

    int h = authorize(&a, 10000);
    printf("authorize 100.00 -> hold %d, available %ld.%02ld\n",
           h, available(&a) / 100, available(&a) % 100);

    long c = capture(&a, h, 6000);
    printf("capture   60.00 -> captured %ld.%02ld, balance %ld.%02ld\n",
           c / 100, c % 100, a.balance / 100, a.balance % 100);

    cancel(&a, h);
    printf("cancel          -> available %ld.%02ld, balance %ld.%02ld\n",
           available(&a) / 100, available(&a) % 100,
           a.balance / 100, a.balance % 100);

    return 0;
}
