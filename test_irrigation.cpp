#include <cmath>
#include <cstdio>
#include <cstdint>
#include "../irrigation_firmware/irrigation_logic.h"

using namespace irrigation;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        checks++;                                                          \
        if (!(cond)) {                                                     \
            failures++;                                                    \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                  \
    } while (0)

static Config defaultConfig() {
    return Config{30.0f, 55.0f, 600000UL, 120000UL, 2.0f};
}

static void test_stays_idle_when_moist() {
    Controller c(defaultConfig());
    Output o = c.update(60.0f, 1000);
    CHECK(!o.pump);
    CHECK(o.state == State::Idle);
}

static void test_no_start_inside_hysteresis_band() {
    Controller c(defaultConfig());
    Output o = c.update(40.0f, 1000);
    CHECK(!o.pump);
}

static void test_starts_when_dry() {
    Controller c(defaultConfig());
    Output o = c.update(25.0f, 1000);
    CHECK(o.pump);
    CHECK(o.state == State::Watering);
}

static void test_keeps_pumping_inside_band() {
    Controller c(defaultConfig());
    c.update(25.0f, 1000);
    Output o = c.update(45.0f, 2000);
    CHECK(o.pump);
}

static void test_stops_at_wet_threshold() {
    Controller c(defaultConfig());
    c.update(25.0f, 1000);
    Output o = c.update(55.0f, 30000);
    CHECK(!o.pump);
    CHECK(o.state == State::Idle);
}

static void test_min_idle_time_is_enforced() {
    Controller c(defaultConfig());
    c.update(25.0f, 1000);
    c.update(56.0f, 30000);
    Output early = c.update(20.0f, 30000 + 599999UL);
    CHECK(!early.pump);
    Output later = c.update(20.0f, 30000 + 600000UL);
    CHECK(later.pump);
}

static void test_timeout_with_progress_returns_to_idle() {
    Controller c(defaultConfig());
    c.update(25.0f, 0);
    c.update(35.0f, 60000);
    Output o = c.update(40.0f, 120000);
    CHECK(!o.pump);
    CHECK(o.state == State::Idle);
    CHECK(o.fault == FaultCode::None);
}

static void test_timeout_without_progress_is_fault() {
    Controller c(defaultConfig());
    c.update(25.0f, 0);
    c.update(25.5f, 60000);
    Output o = c.update(26.0f, 120000);
    CHECK(!o.pump);
    CHECK(o.state == State::Fault);
    CHECK(o.fault == FaultCode::NoResponse);
}

static void test_fault_is_latched_until_reset() {
    Controller c(defaultConfig());
    c.update(25.0f, 0);
    c.update(25.0f, 120000);
    Output o = c.update(10.0f, 130000);
    CHECK(!o.pump);
    CHECK(o.state == State::Fault);
    c.reset();
    Output after = c.update(10.0f, 140000);
    CHECK(after.pump);
    CHECK(after.fault == FaultCode::None);
}

static void test_nan_reading_is_sensor_fault() {
    Controller c(defaultConfig());
    Output o = c.update(std::nanf(""), 1000);
    CHECK(!o.pump);
    CHECK(o.state == State::Fault);
    CHECK(o.fault == FaultCode::SensorRange);
}

static void test_out_of_range_reading_is_sensor_fault() {
    Controller low(defaultConfig());
    CHECK(low.update(-1.0f, 0).fault == FaultCode::SensorRange);
    Controller high(defaultConfig());
    CHECK(high.update(100.5f, 0).fault == FaultCode::SensorRange);
}

static void test_sensor_fault_stops_running_pump() {
    Controller c(defaultConfig());
    c.update(25.0f, 0);
    Output o = c.update(std::nanf(""), 1000);
    CHECK(!o.pump);
    CHECK(o.state == State::Fault);
}

static void test_millis_rollover() {
    Controller c(defaultConfig());
    uint32_t start = 0xFFFFFFFFUL - 10000UL;
    c.update(25.0f, start);
    c.update(56.0f, start + 5000UL);
    Output early = c.update(20.0f, start + 5000UL + 599999UL);
    CHECK(!early.pump);
    Output later = c.update(20.0f, start + 5000UL + 600000UL);
    CHECK(later.pump);
}

static void test_watering_timeout_across_rollover() {
    Controller c(defaultConfig());
    uint32_t start = 0xFFFFFFFFUL - 50000UL;
    c.update(25.0f, start);
    Output o = c.update(25.0f, start + 120000UL);
    CHECK(o.state == State::Fault);
}

int main() {
    test_stays_idle_when_moist();
    test_no_start_inside_hysteresis_band();
    test_starts_when_dry();
    test_keeps_pumping_inside_band();
    test_stops_at_wet_threshold();
    test_min_idle_time_is_enforced();
    test_timeout_with_progress_returns_to_idle();
    test_timeout_without_progress_is_fault();
    test_fault_is_latched_until_reset();
    test_nan_reading_is_sensor_fault();
    test_out_of_range_reading_is_sensor_fault();
    test_sensor_fault_stops_running_pump();
    test_millis_rollover();
    test_watering_timeout_across_rollover();

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
