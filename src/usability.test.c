#include "unity/unity.h"
#include "ledger.h"

/*
 * Usability (functionality) tests.
 *
 * These define what the ZonePay spending-control module must do for ordinary,
 * legitimate use. They must pass on the shipped (vulnerable) code AND on any
 * accepted fix: a patch is only valid if every one of these still passes.
 *
 * In particular they pin down that a hold may be captured in full, captured
 * incrementally, and — the point that trips up lazy fixes — that a hold which
 * has already been partly captured can still be cancelled to release the rest.
 */

void setUp(void) {}
void tearDown(void) {}

/* A hold can be reserved and then settled in full. */
void test_authorize_then_full_capture(void) {
    Account a;
    account_init(&a, 10000, 20000);

    int h = authorize(&a, 10000);
    TEST_ASSERT_TRUE_MESSAGE(h >= 0, "authorising within balance must succeed");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, (int)available(&a), "a full hold leaves nothing available");

    TEST_ASSERT_EQUAL_INT_MESSAGE(10000, (int)capture(&a, h, 10000), "full capture returns the amount");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, (int)a.balance, "balance is debited by the captured amount");
}

/* A hold can be settled across several incremental captures. */
void test_incremental_capture(void) {
    Account a;
    account_init(&a, 10000, 20000);

    int h = authorize(&a, 10000);
    TEST_ASSERT_EQUAL_INT_MESSAGE(6000, (int)capture(&a, h, 6000), "first partial capture");
    TEST_ASSERT_EQUAL_INT_MESSAGE(4000, (int)capture(&a, h, 4000), "second partial capture");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, (int)a.balance, "both captures debit the balance");
}

/* You cannot capture more than a hold reserves. */
void test_capture_cannot_exceed_hold(void) {
    Account a;
    account_init(&a, 10000, 20000);

    int h = authorize(&a, 5000);
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, (int)capture(&a, h, 6000), "over-capture must be refused");
    TEST_ASSERT_EQUAL_INT_MESSAGE(5000, (int)capture(&a, h, 5000), "capturing the reserved amount is fine");
}

/*
 * A partly-captured hold can still be cancelled to release its unused part.
 * This is a legitimate flow (settle part of a pre-auth, void the rest), so a
 * fix must keep it working. We assert only that the operation is PERMITTED.
 */
void test_cancel_is_allowed_after_partial_capture(void) {
    Account a;
    account_init(&a, 10000, 20000);

    int h = authorize(&a, 10000);
    TEST_ASSERT_EQUAL_INT_MESSAGE(6000, (int)capture(&a, h, 6000), "settle part of the hold");
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, cancel(&a, h), "cancelling the remainder must be allowed");
}

/* Cancelling an untouched hold returns all of its reserved funds. */
void test_cancel_untouched_hold_restores_available(void) {
    Account a;
    account_init(&a, 10000, 20000);

    int h = authorize(&a, 3000);
    TEST_ASSERT_EQUAL_INT_MESSAGE(0, cancel(&a, h), "an untouched hold can be cancelled");
    TEST_ASSERT_EQUAL_INT_MESSAGE(10000, (int)available(&a), "all reserved funds come back");
}

/* The daily capture cap is enforced. */
void test_daily_cap_enforced(void) {
    Account a;
    account_init(&a, 100000, 5000);

    int h = authorize(&a, 100000);
    TEST_ASSERT_EQUAL_INT_MESSAGE(5000, (int)capture(&a, h, 5000), "capture up to the cap");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, (int)capture(&a, h, 1), "one cent past the cap is refused");
}

/* You cannot reserve more than is available. */
void test_cannot_over_reserve(void) {
    Account a;
    account_init(&a, 10000, 20000);

    TEST_ASSERT_TRUE_MESSAGE(authorize(&a, 10000) >= 0, "reserve the whole balance");
    TEST_ASSERT_EQUAL_INT_MESSAGE(-1, authorize(&a, 1), "nothing left to reserve");
}

/* Several holds each reduce the available funds. */
void test_multiple_holds_reduce_available(void) {
    Account a;
    account_init(&a, 10000, 20000);

    TEST_ASSERT_TRUE(authorize(&a, 3000) >= 0);
    TEST_ASSERT_TRUE(authorize(&a, 5000) >= 0);
    TEST_ASSERT_EQUAL_INT_MESSAGE(2000, (int)available(&a), "available is balance minus both holds");
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_authorize_then_full_capture);
    RUN_TEST(test_incremental_capture);
    RUN_TEST(test_capture_cannot_exceed_hold);
    RUN_TEST(test_cancel_is_allowed_after_partial_capture);
    RUN_TEST(test_cancel_untouched_hold_restores_available);
    RUN_TEST(test_daily_cap_enforced);
    RUN_TEST(test_cannot_over_reserve);
    RUN_TEST(test_multiple_holds_reduce_available);
    return (UNITY_END() == 0) ? 0 : 1;
}
