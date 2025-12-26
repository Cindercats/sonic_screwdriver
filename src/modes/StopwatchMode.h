#pragma once
#include "Mode.h"

class StopwatchMode : public Mode {
public:
    uint32_t getModeColor() override {
        return externalLED.Color(0, 255, 255); // Cyan
    }
    // Phase 3 implementation pending
};