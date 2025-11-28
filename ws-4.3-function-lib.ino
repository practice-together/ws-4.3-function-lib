#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include "lvgl_v8_port.h"
#include "function_plotter.h"

using namespace esp_panel::drivers;
using namespace esp_panel::board;

// Global UI instance
FunctionPlotterUI *functionPlotterUI = nullptr;

void setup()
{
    Serial.begin(115200);
    Serial.println("ESP32-S3 Math Function Plotter Starting...");

    // Initialize board (handles LCD, touch, IO expander internally)
    Serial.println("Initializing board");
    Board *board = new Board();
    board->init();

#if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd = board->getLCD();
    // When avoid tearing function is enabled, configure frame buffer number
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    auto lcd_bus = lcd->getBus();
    // Use bounce buffer to enhance RGB data bandwidth on ESP32-S3
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB)
    {
        static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 10);
    }
#endif
#endif
    assert(board->begin());

    // Initialize LVGL
    Serial.println("Initializing LVGL");
    lvgl_port_init(board->getLCD(), board->getTouch());

    // Create Function Plotter UI
    Serial.println("Creating Function Plotter UI");
    lvgl_port_lock(-1);
    functionPlotterUI = new FunctionPlotterUI();
    functionPlotterUI->init(board->getTouch());
    lvgl_port_unlock();

    Serial.println("Math Function Plotter Ready");
}

void loop()
{
    if (functionPlotterUI)
    {
        functionPlotterUI->update();
    }
    delay(10);
}
