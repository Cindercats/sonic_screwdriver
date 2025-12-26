#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

/*
 * Project: ESP32-S3 Sound & Touch Interface
 * Board: Adafruit QT Py ESP32-S3
 * 
 * Required Libraries (PlatformIO):
 * - adafruit/Adafruit NeoPixel
 * - driver/i2s.h (Built-in ESP-IDF)
 */

// ==========================================
// Touch Sensor Configuration
// ==========================================
// Capacitive touch inputs on IO 5-9
// Note: Readings INCREASE when touched on this hardware (e.g. 18000 -> 70000)
#define PIN_TOUCH_1     5 // also known as button 1 or pin 0
#define PIN_TOUCH_2     6 // also known as button 2 or pin 1
#define PIN_TOUCH_3     7 // also known as button 3 or pin 2
#define PIN_TOUCH_4     8 // also known as button 4 or pin 3
#define PIN_TOUCH_5     9 // also known as button 5 or pin 4
// ==========================================
// LED Configuration
// ==========================================
// Built-in NeoPixel (QT Py ESP32-S3)
// Note: PIN_NEOPIXEL is usually defined by the board variant (GPIO 39 or similar)
#define PIN_LED_INTERNAL    PIN_NEOPIXEL 
#define CNT_LED_INTERNAL    1

// External NeoPixel Strip/Ring
#define PIN_LED_EXTERNAL    18
#define CNT_LED_EXTERNAL    1  // Adjust based on strip length

// ==========================================
// Audio / I2S Configuration (MAX98357A)
// ==========================================
// I2S Pin Mapping
#define PIN_I2S_BCLK    37  // Bit Clock
#define PIN_I2S_LRC     36  // Left/Right Clock (Word Select)
#define PIN_I2S_DIN     35  // Data In
#define AUDIO_SAMPLE_RATE   44100

#endif // HARDWARE_CONFIG_H