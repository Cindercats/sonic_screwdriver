#pragma once
#include <Arduino.h>

class TouchButton {
  public:
    int pin;
    bool isPressed = false;
    bool isLongPressed = false;
    bool isSingleTap = false;
    bool isDoubleTap = false;
    
    // Internal state
    unsigned long pressStartTime = 0;
    unsigned long releaseTime = 0;
    int tapCount = 0;

    TouchButton(int p) : pin(p) {}

    void update() {
        // Reset one-shot events
        isSingleTap = false;
        isDoubleTap = false;

        int reading = touchRead(pin);
        bool currentlyPressed = (reading > 40000); // Threshold

        unsigned long now = millis();

        if (currentlyPressed && !isPressed) {
            // Press Start
            isPressed = true;
            pressStartTime = now;
        } 
        else if (!currentlyPressed && isPressed) {
            // Release
            isPressed = false;
            releaseTime = now;
            isLongPressed = false; // Reset long press flag

            if (now - pressStartTime < 500) { // Short press (< 500ms)
                tapCount++;
            }
        }

        // Long Press Detection (> 1000ms)
        if (isPressed && !isLongPressed && (now - pressStartTime > 1000)) {
            isLongPressed = true;
        }

        // Tap Timeout (300ms after release to distinguish single vs double)
        if (tapCount > 0 && (now - releaseTime > 300)) {
            if (tapCount == 1) isSingleTap = true;
            else if (tapCount >= 2) isDoubleTap = true;
            tapCount = 0;
        }
    }
};
