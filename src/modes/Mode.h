#pragma once
#include "../globals.h"
#include <Arduino.h>

class Mode {
public:
    virtual void enter() {
        Serial.println("Mode Entered");
        // Default: Pulse the mode color once on entry
        externalLED.fill(getModeColor());
        externalLED.show();
        delay(200);
        externalLED.clear();
        externalLED.show();
    }
    
    virtual void loop() {
        // Default behavior: do nothing
    }
    
    virtual void exit() {
        Serial.println("Mode Exited");
    }

    virtual uint32_t getModeColor() {
        return 0; // Default off
    }
};
