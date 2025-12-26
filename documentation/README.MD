# Sonic Screwdriver Development Plan

This document outlines the phased development approach for the Sonic Screwdriver project.

## Mode Definitions & Color Mappings
These mappings should be configurable to allow future expansion.
- **Mode 0:** Sound Effects & Mode Selection (GeneralMode.h) - **Green**
- **Mode 1:** Timer (TimerMode.h) - **Blue**
- **Mode 2:** Stopwatch (StopwatchMode.h) - **Cyan**
- **Mode 3:** SimonSaid (SimonSaidMode.h) - **Purple**
- **Mode 4:** Setup (SetupMode.h) - **Amber**

---

## Phase 1: Core Framework & General Mode
**Focus:** Basic hardware interaction, state management, and the primary "Sonic" functionality.

### General Device Behavior
- [x] **Startup:** Default to Mode 0.
- [x] **Wake Device:** A short press on Pin 0 wakes the device.
- [x] **Indicate Mode on Wake:** Pulse the LED to show the current mode upon waking (use #ModeColour).
- [x] **Return to Mode 0:** A long press on Pin 0 sets the device to Mode 0 and Pulses the external LED Green/Yellow/Orange/Red for 1 second.

### Mode 0: Sound Effects & Mode Selection
- [x] **Mode Selection Entry:** Long press on Pin 0 enters "Mode Select" (Amber pulsing light).
    - [x] Touching Pin 1, 2, 3, or 4 will set the device to the corresponding mapped mode. LED pulses with corresponding mode colour twice.
    - [x] If no mode is mapped for the button Mode 0 will be selected.
- [x] **Sonic Functionality:**
    - [x] **Single Pin Touch (1-4):** Light the Tip LED with a unique color for each pin; Play a single-frequency sonic screwdriver sound.
    - [x] **Multiple Pin Touch (1-4):** Pulse the LED between the colors of the selected pins; Merge the sound frequencies of the selected pins.

---

## Phase 2: Connectivity & Web Interface
**Focus:** WiFi management and configuration interface.

### Web Server
- [x] **Connection Logic:** If WiFi connection fails, create an Access Point (AP) after 5 seconds.
- [x] **Status Page:** Create a status page that shows the device functionality and status.
- [x] **Configuration:**
    - [x] Add ability to input or delete SSID and passwords.
    - [ ] Add ability to map modes.

---

## Phase 3: Utility Modes
**Focus:** Implementation of specific tools (Timer, Stopwatch).

### Mode 1: Timer
- [ ] **Enter Set Mode:** Two taps on Pin 0.
- [ ] **Set Time:**
    - [ ] Tap Pin 1 to add 1 hour.
    - [ ] Tap Pin 2 to add 10 minutes.
    - [ ] Tap Pin 3 to add 1 minute.
- [ ] **Control Timer:** Tap Pin 4 to Start/Stop/Reset.
- [ ] **Timer End Alert:**
    - [ ] Pulse the LED red.
    - [ ] Sound the cloister bell every two seconds for a total of 5 seconds.

### Mode 2: Stopwatch
- [ ] **Control Stopwatch:** Tap Pin 4 to Start/Stop.
- [ ] **Display Current Time:** Tap Pin 1 to show the current elapsed time with color flashes:
    - [ ] Green flash for 10 minutes.
    - [ ] Blue flash for 1 minute.
    - [ ] Orange flash for 10 seconds.
    - [ ] Yellow flash for 1 second.
- [ ] **Running Indicator:**
    - [ ] Play a ticking sound for each second the stopwatch runs.
    - [ ] Flash Yellow LED each second.
    - [ ] Flash Orange LED every 10 seconds.
    - [ ] Flash Blue LED every minute.
    - [ ] Flash Green LED every 10 minutes.


## Future Work
