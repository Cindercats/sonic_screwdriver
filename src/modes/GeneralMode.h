#pragma once
#include "Mode.h"
#include <driver/i2s.h>

// Access I2S_PORT from main (needs to be non-const in main or externed properly)
extern i2s_port_t I2S_PORT; 

class GeneralMode : public Mode {
private:
    unsigned long audioPhase = 0;

public:
    uint32_t getModeColor() override {
        return externalLED.Color(0, 255, 0); // Green
    }

    void loop() override {
        // Button 1 (Pin 0) is reserved for Mode Select (Long Press)
        bool p2 = btn2.isPressed;
        bool p3 = btn3.isPressed;
        bool p4 = btn4.isPressed;
        bool p5 = btn5.isPressed;

        int activeCount = (p2?1:0) + (p3?1:0) + (p4?1:0) + (p5?1:0);

        if (activeCount == 0) {
            externalLED.clear();
            externalLED.show();
            audioPhase = 0; // Reset phase
            return;
        }

        // --- LED Logic ---
        if (activeCount == 1) {
            // Single Pin: Unique Color
            if (p2) externalLED.fill(externalLED.Color(0, 255, 0));       // Green (Classic)
            else if (p3) externalLED.fill(externalLED.Color(0, 0, 255));  // Blue
            else if (p4) externalLED.fill(externalLED.Color(255, 0, 0));  // Red
            else if (p5) externalLED.fill(externalLED.Color(255, 255, 0));// Yellow
        } else {
            // Multi Pin: Pulse between colors (simplified to White/Mixed pulse for now)
            // Or cycle through active colors. Let's do a rapid pulse.
            uint8_t brightness = (millis() / 5) % 255;
            if (brightness > 127) brightness = 255 - brightness;
            brightness = map(brightness, 0, 127, 50, 255);
            
            // Mix colors?
            uint16_t r=0, g=0, b=0;
            if (p2) g += 255;
            if (p3) b += 255;
            if (p4) r += 255;
            if (p5) { r += 255; g += 255; } // Yellow mix
            
            // Normalize roughly
            r = (r / activeCount);
            g = (g / activeCount);
            b = (b / activeCount);
            
            // Apply pulse
            r = (r * brightness) / 255;
            g = (g * brightness) / 255;
            b = (b * brightness) / 255;

            externalLED.fill(externalLED.Color(r, g, b));
        }
        externalLED.show();

        // --- Audio Logic (Non-blocking) ---
        // Generate a small chunk of audio (e.g., 10ms)
        // Sample Rate 44100 -> ~441 samples
        size_t bytes_written;
        const int num_samples = 441; 
        int16_t buffer[num_samples * 2]; // Stereo

        for (int i = 0; i < num_samples; i++) {
            double t = (double)(audioPhase + i) / 44100.0;
            double sampleVal = 0;

            // Frequencies
            if (p2) sampleVal += sin(2 * PI * 800 * t);  // Classic (Green)
            if (p3) sampleVal += sin(2 * PI * 1000 * t); // Mid Pitch (Blue)
            if (p4) sampleVal += sin(2 * PI * 1200 * t); // High Pitch (Red)
            if (p5) sampleVal += sin(2 * PI * 600 * t);  // Low Rumble (Yellow)

            // Normalize volume based on count to prevent clipping
            // Max amplitude ~10000 per channel is safe
            if (activeCount > 0) {
                sampleVal = (sampleVal / activeCount) * 10000.0;
            }

            // Add interference/buzz for "Sonic" feel
            if (activeCount > 1) {
                sampleVal *= (1.0 + 0.2 * sin(2 * PI * 50 * t)); // 50Hz buzz
            }

            buffer[i*2] = (int16_t)sampleVal;
            buffer[i*2+1] = (int16_t)sampleVal;
        }
        
        // Write non-blocking (timeout 0) or very short timeout
        i2s_write(I2S_PORT, buffer, sizeof(buffer), &bytes_written, 0);
        audioPhase += num_samples;
    }
};
