# ESP32-S3 Math Function Plotter

An interactive mathematical function plotter for the Waveshare ESP32-S3-Touch-LCD-4.3 board. Features a touch-enabled UI with function selection and pinch-to-zoom capability.

## Hardware

**Board:** [Waveshare ESP32-S3-Touch-LCD-4.3](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3)

| Specification | Value |
|---------------|-------|
| MCU | ESP32-S3 (Dual-core, 240MHz) |
| Display | 4.3" IPS LCD (800x480) |
| Touch | GT911 Capacitive (5-point multi-touch) |
| Interface | RGB565 parallel |
| Memory | 16MB Flash, 8MB PSRAM |

## Features

- **14 Mathematical Functions**: Linear, quadratic, cubic, trigonometric, exponential, logarithmic, and more
- **Touch Selection**: Tap buttons in the sidebar to switch functions
- **Pinch-to-Zoom**: Two-finger gesture to zoom in/out on the graph
- **Square Grid**: Properly scaled axes for accurate visualization
- **Scrollable Sidebar**: Scroll through all available functions

### Available Functions

| Function | Description |
|----------|-------------|
| `y = x` | Linear (identity) |
| `y = x^2` | Quadratic (parabola) |
| `y = (x-2)(x+2)` | Quadratic with visible roots |
| `y = x^3` | Cubic |
| `y = sqrt(x)` | Square root |
| `y = sin(x)` | Sine wave |
| `y = cos(x)` | Cosine wave |
| `y = tan(x)` | Tangent with asymptotes |
| `y = e^x` | Exponential |
| `y = ln(x)` | Natural logarithm |
| `y = 1/x` | Hyperbola (reciprocal) |
| `y = \|x\|` | Absolute value |
| `y = e^(-x^2)` | Gaussian (bell curve) |
| `y = floor(x)` | Step function |

## Required Libraries

Install these libraries via Arduino Library Manager:

| Library | Version | Author |
|---------|---------|--------|
| **ESP32_Display_Panel** | >= 1.0.0 | Espressif |
| **lvgl** | 8.3.x | LVGL |

### Installation Steps

1. Open Arduino IDE
2. Go to **Sketch > Include Library > Manage Libraries**
3. Search for and install:
   - `ESP32_Display_Panel`
   - `lvgl` (version 8.3.x - NOT version 9.x)

## Arduino IDE Setup

### Board Configuration

1. **Install ESP32 Board Package**:
   - Go to **File > Preferences**
   - Add to "Additional Board Manager URLs":
     ```
     https://espressif.github.io/arduino-esp32/package_esp32_index.json
     ```
   - Go to **Tools > Board > Boards Manager**
   - Search for "esp32" and install **ESP32 by Espressif Systems**

2. **Select Board**:
   - **Tools > Board > ESP32S3 Dev Module**

3. **Board Settings**:
   | Setting | Value |
   |---------|-------|
   | Board | ESP32S3 Dev Module |
   | USB CDC On Boot | Enabled |
   | CPU Frequency | 240MHz |
   | Flash Mode | QIO 80MHz |
   | Flash Size | 16MB |
   | Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
   | PSRAM | OPI PSRAM |
   | Upload Speed | 921600 |

## LVGL Configuration

The project uses LVGL v8 with the following key settings in `lvgl_v8_port.h`:

- **Avoid Tearing Mode**: Direct mode with double buffering
- **Tick Period**: 2ms
- **Task Stack Size**: 6KB
- **Rotation**: 0 degrees (landscape)

## Project Structure

```
ws-4.3-function-lib/
├── ws-4.3-function-lib.ino      # Main Arduino sketch
├── function_plotter.h            # UI and plotting implementation
├── lvgl_v8_port.h               # LVGL port configuration
├── lvgl_v8_port.cpp             # LVGL port implementation
├── esp_panel_board_custom_conf.h # Board configuration
└── README.md                     # This file
```

## UI Layout

```
+------------------+----------------------------------------+
|                  |                                        |
|  y = x           |                                        |
|  y = x^2         |              GRAPH AREA                |
|  y = (x-2)(x+2)  |              (640x480)                 |
|  y = x^3         |                                        |
|  y = sqrt(x)     |         X-Y Coordinate System          |
|  y = sin(x)      |         with Grid Lines                |
|  ...             |                                        |
|                  |                                        |
|  SIDEBAR         |         Selected function              |
|  (160px)         |         plotted in red                 |
|  Scrollable      |                                        |
|                  |                                        |
+------------------+----------------------------------------+
```

## Usage

1. **Select Function**: Tap a function button in the left sidebar
2. **Zoom**: Use two-finger pinch gesture on the graph
   - Pinch out: Zoom in
   - Pinch in: Zoom out
3. **Scroll Functions**: Swipe up/down on the sidebar to see more functions

## Customization

### Adding New Functions

Edit `function_plotter.h`:

```cpp
// 1. Add function implementation
static float func_custom(float x) {
    return x * sin(x);  // Your custom function
}

// 2. Add to FUNCTION_LIBRARY array
static const MathFunction FUNCTION_LIBRARY[] = {
    // ... existing functions ...
    {"y = x*sin(x)", func_custom, GRAPH_COLOR},
};
```

### Changing Graph Color

In `function_plotter.h`:
```cpp
#define GRAPH_COLOR lv_color_hex(0xFF0000)  // Red
// Change to:
#define GRAPH_COLOR lv_color_hex(0x00FF00)  // Green
```

### Adjusting Zoom Limits

In `function_plotter.h`:
```cpp
static constexpr float MIN_RANGE = 2.0f;    // Most zoomed in
static constexpr float MAX_RANGE = 100.0f;  // Most zoomed out
```

## Troubleshooting

| Issue | Solution |
|-------|----------|
| Blank screen | Check PSRAM is enabled in board settings |
| Touch not working | Verify `ESP_OPEN_TOUCH 1` in config |
| Compile errors | Ensure LVGL 8.3.x (not 9.x) is installed |
| Linker errors | Clear Arduino build cache |

### Clear Build Cache

If you encounter strange linker errors:
```bash
# macOS
rm -rf ~/Library/Caches/arduino/sketches/*

# Windows
rd /s /q %LOCALAPPDATA%\Arduino15\staging
```

## License

MIT License

## Acknowledgments

- [Waveshare](https://www.waveshare.com/) for the ESP32-S3-Touch-LCD-4.3 board
- [LVGL](https://lvgl.io/) for the graphics library
- [Espressif](https://www.espressif.com/) for ESP32_Display_Panel
