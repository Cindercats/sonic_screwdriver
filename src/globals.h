#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "TouchButton.h"

// Hardware Objects
extern Adafruit_NeoPixel internalLED;
extern Adafruit_NeoPixel externalLED;

// Buttons
extern TouchButton btn1;
extern TouchButton btn2;
extern TouchButton btn3;
extern TouchButton btn4;
extern TouchButton btn5;

// Audio
void playSonicTone(int mode, int durationMs);
