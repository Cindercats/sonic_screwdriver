#pragma once
#include "Mode.h"

class SetupMode : public Mode {
public:
    uint32_t getModeColor() override {
        return externalLED.Color(255, 191, 0); // Amber
    }
    // Phase 2 implementation pending
};