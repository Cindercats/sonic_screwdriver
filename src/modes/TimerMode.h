#pragma once
#include "Mode.h"
#include <driver/i2s.h>

extern i2s_port_t I2S_PORT;

enum TimerState {
    TIMER_IDLE,
    TIMER_SETTING,
    TIMER_RUNNING,
    TIMER_PAUSED,
    TIMER_ALARM
};

class TimerMode : public Mode {
private:
    TimerState state = TIMER_IDLE;
    unsigned long remainingTimeMs = 0;
    unsigned long lastUpdate = 0;
    unsigned long alarmStartTime = 0;
    unsigned long audioPhase = 0;

    void pulseColor(uint32_t c) {
        externalLED.fill(c);
        externalLED.show();
        delay(100);
        externalLED.clear();
        externalLED.show();
    }

    void playBellSound() {
        size_t bytes_written;
        const int num_samples = 441; // ~10ms at 44.1kHz
        int16_t buffer[num_samples * 2];
        
        // Calculate envelope based on 2-second cycle
        unsigned long alarmElapsed = millis() - alarmStartTime;
        unsigned long cycleTime = alarmElapsed % 2000;
        
        float envelope = 0.0;
        if (cycleTime < 50) {
            envelope = (float)cycleTime / 50.0; // Attack
        } else {
            envelope = exp(-(float)(cycleTime - 50) / 300.0); // Decay
        }
        
        for (int i = 0; i < num_samples; i++) {
            double t = (double)(audioPhase + i) / 44100.0;
            double sample = 0;
            
            // Cloister Bell-ish harmonics (Deep, slightly dissonant)
            // Fundamental shifted up for audibility
            sample += sin(2 * PI * 1046 * t) * 0.6; // C6 (Octave up)
            sample += sin(2 * PI * 1460 * t) * 0.3; // Dissonant
            sample += sin(2 * PI * 3120 * t) * 0.1;
            
            sample *= envelope * 15000.0; // Amplitude
            
            buffer[i*2] = (int16_t)sample;
            buffer[i*2+1] = (int16_t)sample;
        }
        
        i2s_write(I2S_PORT, buffer, sizeof(buffer), &bytes_written, 0);
        audioPhase += num_samples;
    }

public:
    uint32_t getModeColor() override {
        return externalLED.Color(0, 0, 255); // Blue
    }

    void enter() override {
        Mode::enter();
        state = TIMER_IDLE;
        remainingTimeMs = 0;
    }

    void loop() override {
        // 1. Enter Set Mode (Double Tap Pin 0 / btn1)
        if (btn1.isDoubleTap) {
            state = TIMER_SETTING;
            // Visual confirmation: Flash Amber
            pulseColor(externalLED.Color(255, 191, 0));
        }

        switch (state) {
            case TIMER_IDLE:
                // Idle behavior
                break;

            case TIMER_SETTING:
                // Pin 1 (btn2): +1 Hour
                if (btn2.isSingleTap) {
                    remainingTimeMs += 3600000;
                    pulseColor(externalLED.Color(0, 255, 0)); // Green flash
                }
                // Pin 2 (btn3): +10 Minutes
                if (btn3.isSingleTap) {
                    remainingTimeMs += 600000;
                    pulseColor(externalLED.Color(0, 0, 255)); // Blue flash
                }
                // Pin 3 (btn4): +1 Minute
                if (btn4.isSingleTap) {
                    remainingTimeMs += 60000;
                    pulseColor(externalLED.Color(0, 255, 255)); // Cyan flash
                }
                // Pin 4 (btn5): Start
                if (btn5.isSingleTap) {
                    if (remainingTimeMs > 0) {
                        state = TIMER_RUNNING;
                        lastUpdate = millis();
                    } else {
                        // Error/Empty indication
                        pulseColor(externalLED.Color(255, 0, 0));
                    }
                }
                break;

            case TIMER_RUNNING:
                // Time tracking
                if (millis() - lastUpdate >= 100) {
                    unsigned long diff = millis() - lastUpdate;
                    lastUpdate = millis();
                    if (remainingTimeMs > diff) {
                        remainingTimeMs -= diff;
                    } else {
                        remainingTimeMs = 0;
                        state = TIMER_ALARM;
                        alarmStartTime = millis();
                        audioPhase = 0;
                    }
                }
                
                // Pin 4 (btn5): Pause
                if (btn5.isSingleTap) {
                    state = TIMER_PAUSED;
                }
                
                // Running Indicator: Slow Blue Pulse
                {
                    int b = (millis() / 10) % 255;
                    if (b > 127) b = 255 - b;
                    externalLED.fill(externalLED.Color(0, 0, b));
                    externalLED.show();
                }
                break;

            case TIMER_PAUSED:
                // Pin 4 (btn5): Resume (Tap) or Reset (Long Press)
                if (btn5.isSingleTap) {
                    state = TIMER_RUNNING;
                    lastUpdate = millis();
                }
                if (btn5.isLongPressed) {
                    state = TIMER_IDLE;
                    remainingTimeMs = 0;
                    pulseColor(externalLED.Color(255, 0, 0));
                }
                break;

            case TIMER_ALARM:
                // Visual: Pulse Red
                {
                    int b = (millis() / 5) % 255;
                    if (b > 127) b = 255 - b;
                    externalLED.fill(externalLED.Color(b * 2, 0, 0));
                    externalLED.show();
                }
                
                // Audio: Cloister Bell
                playBellSound();

                // Timeout (5 seconds)
                if (millis() - alarmStartTime > 5000) {
                    state = TIMER_IDLE;
                    remainingTimeMs = 0;
                    externalLED.clear();
                    externalLED.show();
                }
                
                // Cancel
                if (btn5.isSingleTap) {
                    state = TIMER_IDLE;
                    remainingTimeMs = 0;
                    externalLED.clear();
                    externalLED.show();
                }
                break;
        }
    }
};