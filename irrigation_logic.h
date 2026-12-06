#ifndef IRRIGATION_LOGIC_H
#define IRRIGATION_LOGIC_H

#include <stdint.h>

namespace irrigation {

enum class State : uint8_t { Idle, Watering, Fault };

enum class FaultCode : uint8_t { None, SensorRange, NoResponse };

struct Config {
    float dryThreshold;
    float wetThreshold;
    uint32_t minIdleMs;
    uint32_t maxWateringMs;
    float minRiseDuringWatering;
};

struct Output {
    bool pump;
    State state;
    FaultCode fault;
};

class Controller {
public:
    explicit Controller(const Config& config)
        : config_(config),
          state_(State::Idle),
          fault_(FaultCode::None),
          hasWatered_(false),
          lastStopMs_(0),
          wateringStartMs_(0),
          wateringStartMoisture_(0.0f) {}

    Output update(float moisture, uint32_t nowMs) {
        if (state_ == State::Fault) {
            return makeOutput();
        }

        if (!isValid(moisture)) {
            enterFault(FaultCode::SensorRange);
            return makeOutput();
        }

        if (state_ == State::Idle) {
            updateIdle(moisture, nowMs);
        } else {
            updateWatering(moisture, nowMs);
        }
        return makeOutput();
    }

    void reset() {
        state_ = State::Idle;
        fault_ = FaultCode::None;
        hasWatered_ = false;
    }

    State state() const { return state_; }
    FaultCode fault() const { return fault_; }

private:
    static bool isValid(float moisture) {
        return moisture == moisture && moisture >= 0.0f && moisture <= 100.0f;
    }

    void updateIdle(float moisture, uint32_t nowMs) {
        bool restDone = !hasWatered_ || (uint32_t)(nowMs - lastStopMs_) >= config_.minIdleMs;
        if (moisture < config_.dryThreshold && restDone) {
            state_ = State::Watering;
            wateringStartMs_ = nowMs;
            wateringStartMoisture_ = moisture;
        }
    }

    void updateWatering(float moisture, uint32_t nowMs) {
        if (moisture >= config_.wetThreshold) {
            stopWatering(nowMs);
            return;
        }
        if ((uint32_t)(nowMs - wateringStartMs_) >= config_.maxWateringMs) {
            float rise = moisture - wateringStartMoisture_;
            if (rise < config_.minRiseDuringWatering) {
                enterFault(FaultCode::NoResponse);
            } else {
                stopWatering(nowMs);
            }
        }
    }

    void stopWatering(uint32_t nowMs) {
        state_ = State::Idle;
        hasWatered_ = true;
        lastStopMs_ = nowMs;
    }

    void enterFault(FaultCode code) {
        state_ = State::Fault;
        fault_ = code;
    }

    Output makeOutput() const {
        Output out;
        out.pump = (state_ == State::Watering);
        out.state = state_;
        out.fault = fault_;
        return out;
    }

    Config config_;
    State state_;
    FaultCode fault_;
    bool hasWatered_;
    uint32_t lastStopMs_;
    uint32_t wateringStartMs_;
    float wateringStartMoisture_;
};

}

#endif
