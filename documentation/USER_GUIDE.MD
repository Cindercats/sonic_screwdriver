# Sonic Screwdriver User Guide

Welcome, Time Lord! This guide will help you operate your very own Sonic Screwdriver.

## Getting Started: First Use

1.  **Power On:** Connect your Sonic Screwdriver to a power source.
2.  **Initial Flash:** Upon booting, the LED tip will flash **Green** to indicate it is ready in **Mode 0**.
3.  **Emergency Reset:** To wipe internal settings, hold **Pin 0** while powering on until the LED turns Red.
4.  **Panic Reboot:** If the device becomes unresponsive, hold **Pin 0** and **Pin 4** simultaneously for 5 seconds to force a restart.

## Basic Operation

### Waking the Device
A short press on **Pin 0** will wake the device from sleep. Upon waking, the LED tip will flash to indicate its current operational mode.

### Default Mode (Mode 0)
The device always starts in **Mode 0**. This mode is for generating classic sonic screwdriver sounds and for selecting other device modes.

### Switching Modes
1.  **Enter Selection:** Long press **Pin 0** (approx. 1 second) until the LED pulses **Amber**.
2.  **Select Mode:** Tap a pin to select:
    *   **Pin 1:** Timer Mode (Blue)
    *   **Pin 2:** Stopwatch Mode (Cyan)
    *   **Pin 3:** Simon Says Mode (White)
    *   **Pin 4:** Setup Mode (Amber)
3.  **Confirm:** The LED will flash the new mode's color twice.

### Return to Mode 0
A **long press on Pin 0** from any mode will return the device to **Mode 0**. The LED will cycle colors (Green/Yellow/Orange/Red) to confirm.

---

## Modes

### Mode 0: General (Sonic Screwdriver)

*   **Pin 1:** Green LED / Classic Sonic Sound (800Hz).
*   **Pin 2:** Blue LED / Mid Pitch Sound (1000Hz).
*   **Pin 3:** Red LED / High Pitch Sound (1200Hz).
*   **Pin 4:** Yellow LED / Low Rumble Sound (600Hz).
*   **Multi-Touch:** Touching multiple pins mixes the colors and sound frequencies.

### Mode 1: Timer (Blue)

*   **Enter Set Mode:** Double-tap **Pin 0**. LED flashes Amber.
*   **Set Time:**
    *   **Pin 1:** Add 1 Hour (Green flash).
    *   **Pin 2:** Add 10 Minutes (Blue flash).
    *   **Pin 3:** Add 1 Minute (Cyan flash).
*   **Control (Pin 4):**
    *   **Tap:** Start / Pause / Resume.
    *   **Long Press (while paused):** Reset timer.
*   **Running:** LED pulses Blue slowly.
*   **Alert:** LED pulses Red and plays "Cloister Bell" sound. Tap **Pin 4** to stop.

### Mode 2: Stopwatch (Cyan)
*   *Functionality currently in development.*

### Mode 3: Simon Says (White)
Test your memory with a sequence of lights and sounds.

*   **Game Selection (Menu):**
    *   **Pin 1:** Simple Mode (Standard sequence).
    *   **Pin 2:** Duration Mode (Includes long and short notes).
    *   **Pin 3:** Complex Mode (Random patterns every round).
*   **Gameplay:**
    *   Watch the pattern of lights and sounds.
    *   Repeat the pattern using **Pins 1-4**.
    *   **Pin 1:** Red / Low
    *   **Pin 2:** Green / Mid
    *   **Pin 3:** Blue / High
    *   **Pin 4:** Yellow / Very High
*   **Failure:** Incorrect input results in a "fart" noise and returns to the menu.

### Mode 4: Setup (Amber)
*   *Functionality currently in development.*

## WiFi & Configuration

The Sonic Screwdriver hosts a web interface for status monitoring and configuration.

1.  **Connect:** If no WiFi is configured, connect to the Access Point named **"Sonic-Setup"**.
2.  **Access:** Open a browser and navigate to `http://192.168.4.1`.
3.  **Configure:** Enter your local WiFi SSID and Password to connect the device to your network.
4.  **Status:** View real-time sensor data and current mode information.

*Note: To reset WiFi credentials, perform an Emergency Reset (Hold Pin 0 during boot).*

All code can be found at https://github.com/Cindercats/sonic_screwdriver
