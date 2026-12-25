#include <unity.h>
#include <telemetry_scheduler.h>

void setUp() {}
void tearDown() {}

void test_initial_state_at_zero() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    TEST_ASSERT_FALSE(scheduler.hasPublished());
    TEST_ASSERT_TRUE(scheduler.shouldRead(0));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(0, false));
}

void test_read_interval_boundary() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    scheduler.markRead(1000);
    TEST_ASSERT_FALSE(scheduler.shouldRead(1499));
    TEST_ASSERT_TRUE(scheduler.shouldRead(1500));
}

void test_publish_interval_boundary_when_unchanged() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    scheduler.markPublished(1000);
    TEST_ASSERT_FALSE(scheduler.shouldPublish(5999, false));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(6000, false));
}

void test_publish_early_on_change_shifts_periodic_baseline() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    scheduler.markPublished(1000);
    TEST_ASSERT_TRUE(scheduler.shouldPublish(1500, true));
    scheduler.markPublished(1500);
    TEST_ASSERT_FALSE(scheduler.shouldPublish(6499, false));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(6500, false));
}

void test_failed_publish_does_not_bypass_read_interval() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    scheduler.markRead(1000);
    TEST_ASSERT_FALSE(scheduler.shouldRead(1100));
    TEST_ASSERT_TRUE(scheduler.shouldRead(1500));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(1500, false));
}

void test_reset_clears_read_and_publish_state() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    scheduler.markRead(1000);
    scheduler.markPublished(1000);
    TEST_ASSERT_TRUE(scheduler.hasPublished());
    scheduler.reset();

    TEST_ASSERT_FALSE(scheduler.hasPublished());
    TEST_ASSERT_TRUE(scheduler.shouldRead(1001));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(1001, false));
}

void test_zero_intervals() {
    TelemetryScheduler::Config config{0, 0};
    TelemetryScheduler scheduler(config);

    scheduler.markRead(100);
    scheduler.markPublished(100);

    TEST_ASSERT_TRUE(scheduler.shouldRead(100));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(100, false));
}

void test_millis_rollover() {
    TelemetryScheduler::Config config{500, 5000};
    TelemetryScheduler scheduler(config);

    scheduler.markRead(0xFFFFFF00u);
    TEST_ASSERT_FALSE(scheduler.shouldRead(0x000000F3u));
    TEST_ASSERT_TRUE(scheduler.shouldRead(0x000000F4u));

    scheduler.markPublished(0xFFFFFF00u);
    TEST_ASSERT_FALSE(scheduler.shouldPublish(0x00001287u, false));
    TEST_ASSERT_TRUE(scheduler.shouldPublish(0x00001288u, false));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_initial_state_at_zero);
    RUN_TEST(test_read_interval_boundary);
    RUN_TEST(test_publish_interval_boundary_when_unchanged);
    RUN_TEST(test_publish_early_on_change_shifts_periodic_baseline);
    RUN_TEST(test_failed_publish_does_not_bypass_read_interval);
    RUN_TEST(test_reset_clears_read_and_publish_state);
    RUN_TEST(test_zero_intervals);
    RUN_TEST(test_millis_rollover);
    return UNITY_END();
}