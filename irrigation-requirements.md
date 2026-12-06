# Requirements: Irrigation controller

Each requirement is linked to the tests that check it.

| ID | Topic | Requirement | Tests |
| --- | --- | --- | --- |
| R01 | Power-up | The pump is off while the soil is wetter than the dry threshold (30 %). | `test_stays_idle_when_moist`<br>`test_no_start_inside_hysteresis_band` |
| R02 | Start | The pump starts when the moisture falls below 30 %. | `test_starts_when_dry` |
| R03 | Hysteresis | The pump keeps running between 30 % and 55 % and stops at 55 %. | `test_keeps_pumping_inside_band`<br>`test_stops_at_wet_threshold` |
| R04 | Rest time | At least 10 minutes pass between two watering cycles. | `test_min_idle_time_is_enforced` |
| R05 | Time limit | One watering cycle lasts at most 120 s. If the moisture has risen by 2 percentage points or more, the controller returns to idle. | `test_timeout_with_progress_returns_to_idle` |
| R06 | No response | If the moisture rose by less than 2 percentage points after 120 s, the pump is switched off and a fault is set. | `test_timeout_without_progress_is_fault` |
| R07 | Latched fault | A fault stays active, with the pump off, until the reset is used. | `test_fault_is_latched_until_reset` |
| R08 | Invalid sensor | A missing or out-of-range sensor value switches the pump off and sets a fault, also while the pump is running. | `test_nan_reading_is_sensor_fault`<br>`test_out_of_range_reading_is_sensor_fault`<br>`test_sensor_fault_stops_running_pump` |
| R09 | Counter rollover | All timers keep working when the 32 bit millisecond counter wraps around. | `test_millis_rollover`<br>`test_watering_timeout_across_rollover` |

## Other properties

- The controller class does not use any Arduino function, so it can be compiled and tested on a computer.
- The code compiles with `-std=c++11 -Wall -Wextra -Werror`.
