# Irrigation controller

Control software for an automatic plant watering system, written for an Arduino Uno. The decision logic is kept in a separate header file without any Arduino dependency, so it can be unit tested and simulated on a normal computer.

## What it does

- Reads a soil moisture sensor and converts the value to percent.
- Starts the pump when the soil is drier than 30 % and stops it when the soil reaches 55 %. The gap between the two thresholds prevents the pump from switching on and off around a single value (hysteresis).
- Waits at least 10 minutes between two watering cycles so the water can soak into the soil before the next reading.
- Limits one watering cycle to 2 minutes.
- Goes into a latched fault state, with the pump off, in two cases:
  - The sensor value is missing or outside 0 to 100 percent (for example a loose wire).
  - The pump ran for the full 2 minutes and the moisture rose by less than 2 percentage points (empty reservoir, blocked hose, broken pump).
- A reset button clears the fault.

## State machine

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Watering: moisture < 30 and idle time elapsed
    Watering --> Idle: moisture >= 55
    Watering --> Idle: 120 s elapsed and moisture rose >= 2
    Watering --> Fault: 120 s elapsed and moisture rose < 2
    Idle --> Fault: invalid sensor value
    Watering --> Fault: invalid sensor value
    Fault --> Idle: reset button
```

## Project layout

```
irrigation_firmware/
    irrigation_firmware.ino      Arduino sketch (sensor, relay, LCD, button)
    irrigation_logic.h           Controller class, no hardware access
test/
    test_irrigation.cpp          Unit tests, run on the computer
sim/
    simulate_irrigation.cpp      Six hour simulation with a simple soil model
    plot_irrigation.py           Creates the plot from the simulation output
results/
    irrigation_simulation.csv
    irrigation_simulation.png
docs/
    irrigation-requirements.md   Requirements and the tests that check them
.github/workflows/
    ci.yml                       Runs the tests on every push
```

## Run the tests and the simulation

Requirements: g++ with C++11, Python 3 with matplotlib.

```
make test
make sim
```

`make test` runs 14 test cases (30 checks). They cover the hysteresis band, the minimum idle time, the watering time limit, the fault conditions, the reset, and the rollover of the 32 bit millisecond counter that happens after about 49 days of running.

## Simulation result

The simulation runs six hours with a soil that dries by 0.006 percentage points per second and a pump that adds 0.45 percentage points per second. After 4.5 hours the reservoir is empty, which means the pump runs but the moisture no longer rises.

![Simulation](results/irrigation_simulation.png)

- Three normal watering cycles take place, each ending at the 55 % threshold.
- The fourth cycle starts at 30 % but the moisture does not rise. After 120 seconds the controller switches the pump off and enters the fault state.
- Without the fault detection the pump would run until someone noticed.

## Hardware

The sketch can be run without hardware in the Wokwi or Tinkercad Circuits simulators. A potentiometer on A0 can stand in for the soil sensor.

| Part | Arduino pin |
| --- | --- |
| Soil moisture sensor (analog output) | A0 |
| Relay module input | 7 |
| Fault LED | 8 |
| Reset button to GND (internal pull-up) | 2 |
| LCD 16x2 RS, E | 12, 11 |
| LCD D4, D5, D6, D7 | 5, 4, 3, 6 |

Calibration values are at the top of `irrigation_firmware.ino`. `RAW_DRY` and `RAW_WET` are the raw readings of the sensor in dry air and in water. Capacitive sensors give lower readings when wet, which the conversion expects. `RELAY_ACTIVE_LOW` is set for the common relay boards that switch on with a low input signal.

The time and threshold values are set in the `Config` structure at the top of `irrigation_firmware.ino`.

## Limits

The firmware was not compiled against the Arduino core in this repository setup. The controller logic is tested on the computer, and the sketch around it is a thin layer for the hardware access.

## Requirements and CI

`docs/irrigation-requirements.md` links every requirement to the tests that check it. The workflow in `.github/workflows/ci.yml` runs the tests on every push.
