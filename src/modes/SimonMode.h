#pragma once
#include "Mode.h"
#include <driver/i2s.h>
#include <vector>
#include <cmath>

extern i2s_port_t I2S_PORT;

enum SimonState {
    SIMON_MENU,
    SIMON_STARTING,
    SIMON_PLAYING_SEQUENCE,
    SIMON_WAITING_INPUT,
    SIMON_GAME_OVER
};

enum SimonGameType {
    GAME_SIMPLE,
    GAME_DURATION,
    GAME_COMPLEX
};

struct SimonStep {
    uint8_t btnIndex; // 0: Pin1/Btn2, 1: Pin2/Btn3, 2: Pin3/Btn4, 3: Pin4/Btn5
    bool isLong;
};

class SimonMode : public Mode {
private:
    SimonState state = SIMON_MENU;
    SimonGameType gameType = GAME_SIMPLE;
    std::vector<SimonStep> sequence;
    uint32_t inputIndex = 0;
    unsigned long lastInputTime = 0;
    
    // Audio generation
    void playTone(float freq, int durationMs) {
        size_t bytes_written;
        int sampleRate = 44100;
        int num_samples = (sampleRate * durationMs) / 1000;
        
        // Process in chunks to save stack
        int16_t buffer[512];
        int samplesSent = 0;
        
        while (samplesSent < num_samples) {
            int chunk = 256; 
            if (samplesSent + chunk > num_samples) chunk = num_samples - samplesSent;
            
            for (int i = 0; i < chunk; i++) {
                float t = (float)(samplesSent + i) / sampleRate;
                float v = sin(2 * PI * freq * t);
                
                // Envelope (Attack/Decay) to prevent clicking
                float env = 1.0f;
                int total = num_samples;
                int current = samplesSent + i;
                if (current < 200) env = current / 200.0f;
                else if (current > total - 200) env = (total - current) / 200.0f;
                
                int16_t val = (int16_t)(v * 10000 * env);
                buffer[i*2] = val;
                buffer[i*2+1] = val;
            }
            
            // Use portMAX_DELAY to block until written
            i2s_write(I2S_PORT, buffer, chunk * 4, &bytes_written, portMAX_DELAY);
            samplesSent += chunk;
        }
        
        // Short silence
        delay(50);
    }

    void playFart() {
        size_t bytes_written;
        int sampleRate = 44100;
        int durationMs = 800;
        int num_samples = (sampleRate * durationMs) / 1000;
        int16_t buffer[512];
        int samplesSent = 0;
        float phase = 0;
        
        while (samplesSent < num_samples) {
            int chunk = 256;
            if (samplesSent + chunk > num_samples) chunk = num_samples - samplesSent;
            
            for (int i = 0; i < chunk; i++) {
                float progress = (float)(samplesSent + i) / num_samples;
                float freq = 150.0f - (100.0f * progress); 
                
                phase += freq / sampleRate;
                if (phase > 1.0f) phase -= 1.0f;
                
                float v = (phase * 2.0f - 1.0f); // Sawtooth
                
                // Jitter/Noise
                float r = ((float)rand() / RAND_MAX) * 0.5f;
                v = v * 0.7f + r * 0.3f;
                
                int16_t val = (int16_t)(v * 15000 * (1.0f - progress));
                buffer[i*2] = val;
                buffer[i*2+1] = val;
            }
            i2s_write(I2S_PORT, buffer, chunk * 4, &bytes_written, portMAX_DELAY);
            samplesSent += chunk;
        }
    }

    void lightButton(uint8_t btnIndex, bool on) {
        if (!on) {
            externalLED.clear();
            externalLED.show();
            return;
        }
        
        uint32_t color = 0;
        switch(btnIndex) {
            case 0: color = externalLED.Color(255, 0, 0); break;   // Red
            case 1: color = externalLED.Color(0, 255, 0); break;   // Green
            case 2: color = externalLED.Color(0, 0, 255); break;   // Blue
            case 3: color = externalLED.Color(255, 255, 0); break; // Yellow
        }
        externalLED.fill(color);
        externalLED.show();
    }

    void playStep(SimonStep step) {
        lightButton(step.btnIndex, true);
        float freqs[] = {440.0f, 554.0f, 659.0f, 880.0f}; // A4, C#5, E5, A5
        int duration = step.isLong ? 800 : 300;
        playTone(freqs[step.btnIndex], duration);
        lightButton(step.btnIndex, false);
    }

    void addToSequence() {
        SimonStep s;
        s.btnIndex = rand() % 4;
        if (gameType == GAME_DURATION || gameType == GAME_COMPLEX) {
            s.isLong = (rand() % 2) == 0;
        } else {
            s.isLong = false;
        }
        sequence.push_back(s);
    }
    
    void generateNewSequence() {
        sequence.clear();
        for(int i=0; i<3; i++) addToSequence();
    }

public:
    uint32_t getModeColor() override {
        return externalLED.Color(255, 255, 255); // White
    }

    void enter() override {
        Mode::enter();
        state = SIMON_MENU;
        sequence.clear();
        srand(millis());
    }

    void loop() override {
        switch (state) {
            case SIMON_MENU:
                // Pulse White
                {
                    int b = (millis() / 10) % 255;
                    if (b > 127) b = 255 - b;
                    externalLED.fill(externalLED.Color(b, b, b));
                    externalLED.show();
                }
                
                if (btn2.isSingleTap) {
                    gameType = GAME_SIMPLE;
                    state = SIMON_STARTING;
                } else if (btn3.isSingleTap) {
                    gameType = GAME_DURATION;
                    state = SIMON_STARTING;
                } else if (btn4.isSingleTap) {
                    gameType = GAME_COMPLEX;
                    state = SIMON_STARTING;
                }
                break;

            case SIMON_STARTING:
                externalLED.clear();
                externalLED.show();
                delay(500);
                generateNewSequence();
                state = SIMON_PLAYING_SEQUENCE;
                break;

            case SIMON_PLAYING_SEQUENCE:
                delay(500);
                for (const auto& step : sequence) {
                    playStep(step);
                    delay(100);
                }
                inputIndex = 0;
                state = SIMON_WAITING_INPUT;
                lastInputTime = millis();
                break;

            case SIMON_WAITING_INPUT: {
                if (millis() - lastInputTime > 10000) {
                    playFart();
                    state = SIMON_MENU;
                }

                int pressedBtn = -1;
                bool isLongPress = false;

                if (btn2.isSingleTap) { pressedBtn = 0; isLongPress = false; }
                else if (btn2.isLongPressed) { pressedBtn = 0; isLongPress = true; }
                
                else if (btn3.isSingleTap) { pressedBtn = 1; isLongPress = false; }
                else if (btn3.isLongPressed) { pressedBtn = 1; isLongPress = true; }
                
                else if (btn4.isSingleTap) { pressedBtn = 2; isLongPress = false; }
                else if (btn4.isLongPressed) { pressedBtn = 2; isLongPress = true; }

                else if (btn5.isSingleTap) { pressedBtn = 3; isLongPress = false; }
                else if (btn5.isLongPressed) { pressedBtn = 3; isLongPress = true; }

                if (pressedBtn != -1) {
                    lastInputTime = millis();
                    
                    // Feedback
                    SimonStep feedback;
                    feedback.btnIndex = pressedBtn;
                    feedback.isLong = isLongPress;
                    playStep(feedback);

                    // Validate
                    SimonStep target = sequence[inputIndex];
                    bool correct = (target.btnIndex == pressedBtn);
                    if (gameType != GAME_SIMPLE && target.isLong != isLongPress) {
                        correct = false;
                    }

                    if (correct) {
                        inputIndex++;
                        if (inputIndex >= sequence.size()) {
                            // Success
                            delay(500);
                            if (gameType == GAME_COMPLEX) {
                                int newLen = sequence.size() + 1;
                                sequence.clear();
                                for(int i=0; i<newLen; i++) addToSequence();
                            } else {
                                addToSequence();
                            }
                            state = SIMON_PLAYING_SEQUENCE;
                        }
                    } else {
                        // Fail
                        playFart();
                        state = SIMON_MENU;
                    }
                }
                break;
            }
                
            case SIMON_GAME_OVER:
                break;
        }
    }
};