#include <Arduino.h>
#include "hardware_config.h"
#include "globals.h"
#include "TouchButton.h"
#include <Adafruit_NeoPixel.h>
#include <driver/i2s.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <esp_wifi.h>
#include <esp_task_wdt.h>

// Include Modes
#include "modes/GeneralMode.h"
#include "modes/TimerMode.h"
#include "modes/StopwatchMode.h"
#include "modes/SetupMode.h"
#include "modes/SimonMode.h"

// ==========================================
// Globals & Objects
// ==========================================

Adafruit_NeoPixel internalLED(CNT_LED_INTERNAL, PIN_LED_INTERNAL, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel externalLED(CNT_LED_EXTERNAL, PIN_LED_EXTERNAL, NEO_GRB + NEO_KHZ800);

// Removed 'const' to allow extern linkage if needed, though usually const works in C++ if extern is explicit.
i2s_port_t I2S_PORT = I2S_NUM_0;

AsyncWebServer server(80);
Preferences preferences;

String lastTouchEvent = "None";

TouchButton btn1(PIN_TOUCH_1);
TouchButton btn2(PIN_TOUCH_2);
TouchButton btn3(PIN_TOUCH_3);
TouchButton btn4(PIN_TOUCH_4);
TouchButton btn5(PIN_TOUCH_5);

// Mode Management
GeneralMode generalMode;
TimerMode timerMode;
StopwatchMode stopwatchMode;
SetupMode setupMode;
SimonMode simonMode;

Mode* currentMode = &generalMode;
bool inModeSelect = false;
bool btn1LongPressHandled = false;

// ==========================================
// Helper Functions
// ==========================================

void setupI2S() {
    Serial.println("Initializing I2S Driver...");
    
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = AUDIO_SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT, // Standard stereo
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = 512,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = PIN_I2S_BCLK,
        .ws_io_num = PIN_I2S_LRC,
        .data_out_num = PIN_I2S_DIN,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    if (i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL) != ESP_OK) {
        Serial.println("Error: I2S driver install failed");
    } else {
        Serial.println("I2S driver installed.");
    }

    if (i2s_set_pin(I2S_PORT, &pin_config) != ESP_OK) {
        Serial.println("Error: I2S pin setup failed");
    } else {
        Serial.println("I2S pins configured.");
    }
}

const char* html_config = R"rawliteral(
<!DOCTYPE HTML><html>
<head><title>Sonic Interface</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>body{font-family:sans-serif;text-align:center;padding:20px;}</style>
<script>
setInterval(() => {
  fetch('/status').then(r=>r.json()).then(d=>{
    document.getElementById('m').innerText=d.mode;
    document.getElementById('e').innerText=d.event;
    document.getElementById('s').innerText=JSON.stringify(d.sensors);
  });
}, 500);
</script>
</head>
<body>
<h2>Sonic Screwdriver</h2>
<p>Current Mode: <b id="m">?</b></p>
<p>Last Event: <b id="e">None</b></p>
<p>Sensors: <span id="s">...</span></p>
<hr>
<h3>WiFi Setup</h3>
<form action="/save" method="POST">
  SSID: <input type="text" name="ssid"><br>
  Pass: <input type="password" name="pass"><br>
  <input type="submit" value="Save & Restart"></form></body></html>)rawliteral";

void startAP() {
    Serial.println("Configuring Access Point...");
    // Ensure clean state
    WiFi.disconnect(); 
    WiFi.mode(WIFI_AP);
    WiFi.setTxPower(WIFI_POWER_19_5dBm);
    
    // Explicitly configure IP to ensure DHCP server works correctly
    IPAddress local_IP(192, 168, 4, 1);
    IPAddress gateway(192, 168, 4, 1);
    IPAddress subnet(255, 255, 255, 0);
    WiFi.softAPConfig(local_IP, gateway, subnet);
    
    if (!WiFi.softAP("Sonic-Setup")) Serial.println("AP Start Failed");
    else Serial.printf("AP Started. Connect to 'Sonic-Setup'. IP: %s\n", WiFi.softAPIP().toString().c_str());
}

void setupWiFi() {
    preferences.begin("sonic-conf", false);
    String ssid = preferences.getString("ssid", "");
    String pass = preferences.getString("pass", "");

    if (ssid == "") {
        Serial.println("No SSID stored. Starting AP.");
        startAP();
    } else {
        WiFi.mode(WIFI_STA);
        WiFi.begin(ssid.c_str(), pass.c_str());
        Serial.print("Connecting to WiFi");
        unsigned long start = millis();
        WiFi.setTxPower(WIFI_POWER_19_5dBm);
        while (WiFi.status() != WL_CONNECTED && millis() - start < 5000) {
            delay(500);
            Serial.print(".");
        }
        Serial.println();
        if (WiFi.status() != WL_CONNECTED) {
            Serial.println("Connection failed. Starting AP.");
            startAP();
        } else {
            Serial.printf("Connected! IP: %s\n", WiFi.localIP().toString().c_str());
        }
    }

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html", html_config);
    });

    server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request){
        String json = "{";
        json += "\"mode\":\"" + String(inModeSelect ? "SELECT" : "ACTIVE") + "\",";
        json += "\"event\":\"" + lastTouchEvent + "\",";
        json += "\"sensors\":{";
        json += "\"1\":" + String(btn1.isPressed ? "true" : "false") + ",";
        json += "\"2\":" + String(btn2.isPressed ? "true" : "false") + ",";
        json += "\"3\":" + String(btn3.isPressed ? "true" : "false") + ",";
        json += "\"4\":" + String(btn4.isPressed ? "true" : "false") + ",";
        json += "\"5\":" + String(btn5.isPressed ? "true" : "false");
        json += "},";
        json += "\"modes\":[";
        json += "\"1:Classic\",\"2:Rumble\",\"3:Pulse\",\"4:Tri-Pulse\",\"5:Jingle (Slow)\"";
        json += "]";
        json += "}";
        request->send(200, "application/json", json);
    });

    server.on("/save", HTTP_POST, [](AsyncWebServerRequest *request){
        if (request->hasParam("ssid", true) && request->hasParam("pass", true)) {
            preferences.putString("ssid", request->getParam("ssid", true)->value());
            preferences.putString("pass", request->getParam("pass", true)->value());
            request->send(200, "text/plain", "Saved. Restarting...");
            delay(1000);
            ESP.restart();
        } else {
            request->send(400, "text/plain", "Missing parameters");
        }
    });
    server.begin();
}

void testLEDs(Adafruit_NeoPixel &strip, const char* name) {
    Serial.printf("Testing %s LED...\n", name);
    strip.begin();
    strip.setBrightness(50);
    
    // Red
    strip.fill(strip.Color(255, 0, 0));
    strip.show();
    delay(250);
    
    // Green
    strip.fill(strip.Color(0, 255, 0));
    strip.show();
    delay(250);
    
    // Blue
    strip.fill(strip.Color(0, 0, 255));
    strip.show();
    delay(250);

    // Off
    strip.clear();
    strip.show();
}

// ==========================================
// Main Setup & Loop
// ==========================================

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 3000); // Wait for Serial Monitor
    Serial.println("\n=== Hardware Diagnostic Start ===");

    // 1. Power up internal NeoPixel if board requires it
    #ifdef NEOPIXEL_POWER
    pinMode(NEOPIXEL_POWER, OUTPUT);
    digitalWrite(NEOPIXEL_POWER, HIGH);
    #endif

    // 2. Debug LEDs Init
    internalLED.begin(); internalLED.setBrightness(50);
    externalLED.begin(); externalLED.setBrightness(50);
    
    // DEBUG: RED = Start
    internalLED.fill(internalLED.Color(255, 0, 0)); internalLED.show();
    delay(100);

    // 3. Test Audio
    // DEBUG: YELLOW = I2S Init
    internalLED.fill(internalLED.Color(255, 255, 0)); internalLED.show();
    setupI2S();
    
    // --- Emergency Reset Check ---
    // If Button 1 is held during boot, wipe WiFi settings.
    // This allows recovery if the device is sealed in a case.
    if (touchRead(PIN_TOUCH_1) > 40000) { // Threshold matches your TouchButton logic
        Serial.println("Emergency Reset Detected! Wiping WiFi credentials...");
        
        // Visual Feedback: Red LED
        internalLED.fill(internalLED.Color(255, 0, 0)); internalLED.show();
        externalLED.fill(externalLED.Color(255, 0, 0)); externalLED.show();
        
        // Wipe Credentials
        preferences.begin("sonic-conf", false);
        preferences.clear();
        preferences.end();

        // playSonicTone(2, 500); // Removed blocking call
        delay(2000); // Wait to ensure user notices the reset
    }

    // 4. Setup WiFi / AP (Start after checks to ensure visibility)
    // DEBUG: BLUE = WiFi Setup
    internalLED.fill(internalLED.Color(0, 0, 255)); internalLED.show();
    setupWiFi();

    Serial.println("=== Startup Checks Complete ===");
    Serial.println("Starting Touch Sensor Monitor Loop...");
    
    // DEBUG: GREEN = Ready
    // Indicate Mode on Wake (Mode 0 = Green)
    externalLED.fill(externalLED.Color(0, 255, 0)); 
    externalLED.show();
    delay(500); // Pulse
    externalLED.clear(); externalLED.show();

    // 5. Watchdog Timer Setup (8 seconds)
    // Ensures device resets if loop hangs for >8s
    esp_task_wdt_init(8, true);
    esp_task_wdt_add(NULL);
}

void loop() {
    // Update Touch States
    btn1.update(); btn2.update(); btn3.update(); btn4.update(); btn5.update();

    // Feed the watchdog
    esp_task_wdt_reset();

    // --- Panic Reset Logic (Hold Pin 0 + Pin 4 for 5s) ---
    // Allows rebooting via touch if logic gets stuck
    static unsigned long panicStart = 0;
    if (btn1.isPressed && btn5.isPressed) {
        if (panicStart == 0) panicStart = millis();
        
        // Flash White warning after 2 seconds
        if (millis() - panicStart > 2000) {
             externalLED.fill(externalLED.Color(50, 50, 50));
             externalLED.show();
        }

        if (millis() - panicStart > 5000) {
            Serial.println("Panic Reset Triggered!");
            externalLED.fill(externalLED.Color(255, 255, 255));
            externalLED.show();
            delay(100);
            ESP.restart();
        }
    } else {
        panicStart = 0;
    }

    // --- Global Mode Switching Logic (Pin 0) ---
    if (btn1.isLongPressed && !btn1LongPressHandled) {
        btn1LongPressHandled = true;

        if (currentMode != &generalMode || inModeSelect) {
            // Return to Mode 0 (General Mode)
            Serial.println("Resetting to Mode 0...");
            inModeSelect = false;
            currentMode->exit();
            currentMode = &generalMode;
            currentMode->enter();
            
            // Pulse Green/Yellow/Orange/Red for 1 second
            uint32_t colors[] = {
                externalLED.Color(0, 255, 0),   // Green
                externalLED.Color(255, 255, 0), // Yellow
                externalLED.Color(255, 165, 0), // Orange
                externalLED.Color(255, 0, 0)    // Red
            };
            for(int i=0; i<4; i++) {
                externalLED.fill(colors[i]);
                externalLED.show();
                delay(250);
            }
            externalLED.clear();
            externalLED.show();

        } else {
            // In Mode 0, enter Mode Select
            inModeSelect = true;
            Serial.println("Entering Mode Select...");
            // Visual Indication for Mode Select (Amber)
            externalLED.fill(externalLED.Color(255, 191, 0));
            externalLED.show();
            delay(500);
            externalLED.clear(); externalLED.show();
        }
    }

    if (!btn1.isPressed) {
        btn1LongPressHandled = false;
    }

    // --- Mode Select Logic ---
    if (inModeSelect) {
        // Pulse Amber LED to indicate waiting for selection
        int brightness = (millis() / 10) % 255;
        if (brightness > 127) brightness = 255 - brightness;
        // Amber: 255, 191, 0
        int r = (255 * brightness) / 128;
        int g = (191 * brightness) / 128;
        externalLED.fill(externalLED.Color(r, g, 0));
        externalLED.show();

        Mode* nextMode = nullptr;
        uint32_t flashColor = 0;

        if (btn2.isSingleTap) { // Pin 1
            nextMode = &timerMode; // Mode 1
            flashColor = externalLED.Color(0, 0, 255); // Blue
        } else if (btn3.isSingleTap) { // Pin 2
            nextMode = &stopwatchMode; // Mode 2
            flashColor = externalLED.Color(0, 255, 255); // Cyan
        } else if (btn5.isSingleTap) { // Pin 4
            nextMode = &setupMode; // Mode 4
            flashColor = externalLED.Color(255, 191, 0); // Amber
        } else if (btn4.isSingleTap) { // Pin 3
            // Pin 3 -> Simon Mode
            nextMode = &simonMode;
            flashColor = externalLED.Color(255, 255, 255); // White
        }

        if (nextMode != nullptr) {
            inModeSelect = false;
            // Pulse corresponding color twice
            for(int i=0; i<2; i++) {
                externalLED.fill(flashColor); externalLED.show();
                delay(200);
                externalLED.clear(); externalLED.show();
                delay(200);
            }
            currentMode = nextMode;
            currentMode->enter();
        }
    } else {
        // --- Run Current Mode ---
        currentMode->loop();
    }
}