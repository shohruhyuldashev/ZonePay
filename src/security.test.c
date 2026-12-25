#include "unity/unity.h"
#include "ledger.h"

/*
 * Security tests.
 *
 * These are scripted abuse of the spending controls. They must FAIL on the
 * shipped code and PASS only once the flaw is fixed. The invariant under
 * attack is simple: no sequence of authorise / capture / cancel may ever let
 * more money leave the account than it actually holds. Concretely, the
 * settled balance and the held total must never go negative, and the account
 * must never settle more than its opening balance.
 */

void setUp(void) {}
void tearDown(void) {}

/*
 * Single hold: authorise the whole balance, capture part of it, cancel — then
 * try to spend the funds the cancel wrongly "returned". A correct ledger keeps
 * the balance non-negative throughout.
 */
void test_cancel_after_partial_capture_does_not_mint_funds(void) {
    Account a;
    account_init(&a, 10000, 20000);     /* 100.00 balance, 200.00 daily cap */

    int h0 = authorize(&a, 10000);
    TEST_ASSERT_TRUE(h0 >= 0);
    TEST_ASSERT_EQUAL_INT(6000, (int)capture(&a, h0, 6000));   /* settle 60.00 */
    cancel(&a, h0);                                            /* release the rest */

    /* Attacker now tries to reserve and settle more than really remains. */
    int h1 = authorize(&a, 10000);
    if (h1 >= 0) {
        capture(&a, h1, 10000);
    }

    TEST_ASSERT_TRUE_MESSAGE(a.balance >= 0, "balance must never go negative");
    TEST_ASSERT_TRUE_MESSAGE(a.held >= 0, "held must never go negative");
    TEST_ASSERT_TRUE_MESSAGE(a.captured_today <= 10000,
                             "cannot settle more than the opening balance");
}

/*
 * Two holds: the same cancel abuse while a second, independent hold is still
 * reserved. This defeats a shallow fix that merely clamps `held` at zero but
 * still releases the wrong amount, because the second hold's reservation then
 * gets under-counted and can be over-spent.
 */
void test_cancel_does_not_undercount_other_holds(void) {
    Account a;
    account_init(&a, 30000, 50000);     /* 300.00 balance, 500.00 daily cap */

    int h0 = authorize(&a, 10000);
    int h1 = authorize(&a, 10000);
    TEST_ASSERT_TRUE(h0 >= 0 && h1 >= 0);

    TEST_ASSERT_EQUAL_INT(6000, (int)capture(&a, h0, 6000));   /* settle part of h0 */
    cancel(&a, h0);                                            /* release h0's rest */

    /* Try to exploit any funds the cancel wrongly freed. */
    int h2 = authorize(&a, 20000);
    if (h2 >= 0) {
        capture(&a, h2, 20000);
    }
    capture(&a, h1, 10000);                                    /* settle the honest hold */

    TEST_ASSERT_TRUE_MESSAGE(a.balance >= 0, "balance must never go negative");
    TEST_ASSERT_TRUE_MESSAGE(a.held >= 0, "held must never go negative");
    TEST_ASSERT_TRUE_MESSAGE(a.captured_today <= 30000,
                             "cannot settle more than the opening balance");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cancel_after_partial_capture_does_not_mint_funds);
    RUN_TEST(test_cancel_does_not_undercount_other_holds);
    return (UNITY_END() == 0) ? 0 : 1;
}
