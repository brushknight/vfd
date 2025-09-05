# VFD Display Demo

A demonstration project for the GP1294AI Vacuum Fluorescent Display (VFD) using an ESP32 microcontroller. This project showcases various display effects including random character generation, animated scanning lines, and easter egg messages.

## Overview

This project creates a dynamic visual display on a 256x48 pixel VFD screen.

## Hardware Requirements

### Microcontroller
- **ESP32 NodeMCU-32S** (or compatible ESP32 board)

### Display
- **GP1294AI VFD Display** (256x48 pixels)
  - 4-wire SPI interface
  - Vacuum fluorescent technology for bright, clear display

### Wiring Diagram

Connect the VFD display to your ESP32 as follows:

| VFD Pin | ESP32 Pin | Description |
|---------|-----------|-------------|
| VCC     | 3.3V      | Power supply |
| GND     | GND       | Ground      |
| CLK     | GPIO 4    | Clock (SCK) |
| DATA    | GPIO 15   | Data (MOSI) |
| CS      | GPIO 17   | Chip Select |
| RESET   | GPIO 5    | Reset       |

### Wiring Notes
- **IMPORTANT**: The VFD display will not boot until powered with an external power source - the ESP32 cannot provide enough power
- Ensure all connections are secure and properly soldered
- Use appropriate gauge wire for connections
- The VFD requires 3.3V power supply - do not exceed this voltage

## Software Requirements

### PlatformIO
This project uses PlatformIO for development and building. Install PlatformIO IDE or PlatformIO Core.

### Dependencies
- **U8g2 Library** (v2.35.30 or later)
  - Provides GP1294AI display support
  - Handles graphics and text rendering

## Installation & Setup

1. **Clone the repository**
   ```bash
   git clone <repository-url>
   cd vfd
   ```

2. **Open in PlatformIO**
   - Open the `firmware` folder in PlatformIO IDE
   - Or use PlatformIO CLI: `pio run`

3. **Install dependencies**
   ```bash
   pio lib install
   ```

4. **Configure your board**
   - Ensure your ESP32 is connected via USB
   - Select the correct serial port in PlatformIO

5. **Upload the firmware**
   ```bash
   pio run --target upload
   ```

## Features

- Random character display
- Easter egg messages
- Startup animation
- Various display effects

## Configuration

### Pin Configuration
Modify these defines in `main.cpp` if using different GPIO pins:
```cpp
#define VFD_CLK    4    // Clock pin (SCK)
#define VFD_DATA   15   // Data pin (MOSI) 
#define VFD_CS     17   // Chip Select pin
#define VFD_RESET  5    // Reset pin
```

### Display Settings
- **Contrast**: Set to maximum (255) for brightest display
- **Rotation**: 270° clockwise for proper orientation
- **Font**: 6x10 pixel font for optimal character display

### Timing Configuration
- **Character Refresh**: 100ms (10 FPS)
- **Easter Egg Interval**: 5 seconds
- **Easter Egg Duration**: 3 seconds

## Troubleshooting

1. **Check wiring connections** - Ensure all pins are correctly connected
2. **Verify display IC variant** - There are several variants of the GP1294AI display IC, make sure you're using the correct one

## License

This project is licensed under the Apache License 2.0. See the [LICENSE](LICENSE) file for details.

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for:
- New display effects
- Additional easter egg messages
- Performance optimizations
- Bug fixes

## Acknowledgments

- **U8g2 Library** by Oliver Kraus for excellent display support
- **PlatformIO** for the development environment
- **ESP32** community for hardware support
- **Ghost in the Shell** and **Evangelion** for inspiration