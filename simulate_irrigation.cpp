#include <cstdio>
#include <cstdint>
#include "../irrigation_firmware/irrigation_logic.h"

using namespace irrigation;

int main() {
    Config config{30.0f, 55.0f, 600000UL, 120000UL, 2.0f};
    Controller controller(config);

    const uint32_t stepMs = 1000;
    const uint32_t totalSeconds = 6 * 3600;
    const uint32_t reservoirEmptyAtSeconds = 4 * 3600 + 1800;
    const float evaporationPerSecond = 0.006f;
    const float pumpRisePerSecond = 0.45f;

    float moisture = 62.0f;

    std::printf("time_s,moisture,pump,state\n");
    for (uint32_t second = 0; second <= totalSeconds; second++) {
        uint32_t nowMs = second * stepMs;
        Output out = controller.update(moisture, nowMs);

        if (second % 10 == 0) {
            std::printf("%u,%.3f,%d,%d\n", (unsigned)second, moisture,
                        out.pump ? 1 : 0, (int)out.state);
        }

        moisture -= evaporationPerSecond;
        if (out.pump && second < reservoirEmptyAtSeconds) {
            moisture += pumpRisePerSecond;
        }
        if (moisture < 0.0f) moisture = 0.0f;
        if (moisture > 100.0f) moisture = 100.0f;
    }
    return 0;
}
