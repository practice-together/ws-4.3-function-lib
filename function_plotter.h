#ifndef FUNCTION_PLOTTER_H
#define FUNCTION_PLOTTER_H

#include <Arduino.h>
#include <lvgl.h>
#include <cmath>
#include <esp_heap_caps.h>
#include <esp_display_panel.hpp>

using namespace esp_panel::drivers;

// Function pointer type for mathematical functions
typedef float (*MathFuncPtr)(float x);

// Structure to hold information about each mathematical function
struct MathFunction {
    const char* equation;      // Display text like "y = x² + 2"
    MathFuncPtr func;          // Function pointer to evaluate y = f(x)
    lv_color_t color;          // Color for plotting
};

// Graph color - red
#define GRAPH_COLOR lv_color_hex(0xFF0000)

// Mathematical function implementations
static float func_linear(float x) { return x; }                                      // Identity line
static float func_quadratic(float x) { return x * x; }                               // Basic parabola
static float func_quadratic_roots(float x) { return (x - 2) * (x + 2); }             // Shows roots at x=2,-2
static float func_cubic(float x) { return x * x * x; }                               // Cubic curve
static float func_sqrt(float x) { return (x >= 0) ? sqrt(x) : NAN; }                 // Square root
static float func_sine(float x) { return sin(x); }                                   // Sine wave
static float func_cosine(float x) { return cos(x); }                                 // Cosine wave
static float func_tangent(float x) { float t = tan(x); return (fabs(t) < 50) ? t : NAN; }  // Tangent with asymptotes
static float func_exp(float x) { return exp(x); }                                    // Exponential growth
static float func_log(float x) { return (x > 0) ? log(x) : NAN; }                    // Natural logarithm
static float func_reciprocal(float x) { return (x != 0) ? (1.0f / x) : NAN; }        // Hyperbola
static float func_absolute(float x) { return fabs(x); }                              // V-shape
static float func_gaussian(float x) { return exp(-x * x); }                          // Bell curve
static float func_step(float x) { return floor(x); }                                 // Step function

// Function library - interesting functions for graph study
static const MathFunction FUNCTION_LIBRARY[] = {
    {"y = x",              func_linear,         GRAPH_COLOR},  // Linear
    {"y = x^2",            func_quadratic,      GRAPH_COLOR},  // Parabola
    {"y = (x-2)(x+2)",     func_quadratic_roots,GRAPH_COLOR},  // Roots visible
    {"y = x^3",            func_cubic,          GRAPH_COLOR},  // Cubic
    {"y = sqrt(x)",        func_sqrt,           GRAPH_COLOR},  // Square root
    {"y = sin(x)",         func_sine,           GRAPH_COLOR},  // Sine
    {"y = cos(x)",         func_cosine,         GRAPH_COLOR},  // Cosine
    {"y = tan(x)",         func_tangent,        GRAPH_COLOR},  // Tangent
    {"y = e^x",            func_exp,            GRAPH_COLOR},  // Exponential
    {"y = ln(x)",          func_log,            GRAPH_COLOR},  // Logarithm
    {"y = 1/x",            func_reciprocal,     GRAPH_COLOR},  // Hyperbola
    {"y = |x|",            func_absolute,       GRAPH_COLOR},  // Absolute value
    {"y = e^(-x^2)",       func_gaussian,       GRAPH_COLOR},  // Gaussian/Bell curve
    {"y = floor(x)",       func_step,           GRAPH_COLOR},  // Step function
};

static const int FUNCTION_COUNT = sizeof(FUNCTION_LIBRARY) / sizeof(FUNCTION_LIBRARY[0]);

// Main UI class for the function plotter
class FunctionPlotterUI {
private:
    // UI components
    lv_obj_t* main_container;
    lv_obj_t* sidebar;
    lv_obj_t* graph_area;
    lv_obj_t* canvas;
    lv_obj_t* function_buttons[16];  // Max 16 functions

    // Canvas buffer
    static const int CANVAS_WIDTH = 640;
    static const int CANVAS_HEIGHT = 480;
    lv_color_t* canvas_buffer;

    // State
    int selected_function_index;

    // Touch panel for pinch-to-zoom
    Touch* touch_panel;

    // Dynamic graph parameters (for zoom) - X axis is reference
    float math_x_min;
    float math_x_max;

    // Cached coordinate values (updated at start of redraw)
    float cached_x_range;
    float cached_y_range;
    float cached_y_min;
    float cached_y_max;

    // Aspect ratio for square grid cells (canvas is 640x480)
    static constexpr float ASPECT_RATIO = (float)CANVAS_HEIGHT / (float)CANVAS_WIDTH;  // 0.75

    // Pinch-to-zoom state
    float last_pinch_distance;
    bool pinch_active;
    unsigned long last_redraw_time;
    static constexpr unsigned long REDRAW_INTERVAL_MS = 33;  // 30 FPS during zoom

    // Button selection tracking
    int previous_selected_index;

    // Zoom limits (for X range)
    static constexpr float MIN_RANGE = 2.0f;    // Most zoomed in
    static constexpr float MAX_RANGE = 100.0f;  // Most zoomed out

    // Update cached coordinate values
    void updateCachedValues() {
        cached_x_range = math_x_max - math_x_min;
        cached_y_range = cached_x_range * ASPECT_RATIO;
        cached_y_min = -cached_y_range / 2.0f;
        cached_y_max = cached_y_range / 2.0f;
    }

    // Coordinate transformation helpers (use cached values for performance)
    lv_coord_t mathToScreenX(float x) {
        return (lv_coord_t)((x - math_x_min) * CANVAS_WIDTH / cached_x_range);
    }

    lv_coord_t mathToScreenY(float y) {
        // Flip Y axis (screen Y increases downward)
        return (lv_coord_t)((cached_y_max - y) * CANVAS_HEIGHT / cached_y_range);
    }

    float screenToMathX(lv_coord_t screen_x) {
        return math_x_min + (screen_x * cached_x_range / CANVAS_WIDTH);
    }

    // Event handler for function button clicks
    static void function_button_event_cb(lv_event_t* e) {
        FunctionPlotterUI* ui = (FunctionPlotterUI*)lv_event_get_user_data(e);
        lv_obj_t* btn = lv_event_get_target(e);

        // Find which button was clicked
        for (int i = 0; i < FUNCTION_COUNT; i++) {
            if (ui->function_buttons[i] == btn) {
                ui->selectFunction(i);
                break;
            }
        }
    }

    // Draw the graph axes, grid, and labels
    void drawGraphBackground() {
        lv_canvas_fill_bg(canvas, lv_color_hex(0x1A1A1A), LV_OPA_COVER);

        lv_draw_line_dsc_t line_dsc;
        lv_draw_line_dsc_init(&line_dsc);

        // Draw grid lines
        line_dsc.color = lv_color_hex(0x333333);
        line_dsc.width = 1;

        // Calculate grid spacing based on zoom level (use cached X range)
        int grid_step = 1;
        if (cached_x_range > 50) grid_step = 10;
        else if (cached_x_range > 20) grid_step = 5;
        else if (cached_x_range > 10) grid_step = 2;

        // Draw vertical grid lines (X axis)
        int x_grid_min = (int)floor(math_x_min / grid_step) * grid_step;
        int x_grid_max = (int)ceil(math_x_max / grid_step) * grid_step;

        for (int i = x_grid_min; i <= x_grid_max; i += grid_step) {
            lv_coord_t screen_x = mathToScreenX(i);
            if (screen_x >= 0 && screen_x < CANVAS_WIDTH) {
                lv_point_t points_v[2];
                points_v[0].x = screen_x; points_v[0].y = 0;
                points_v[1].x = screen_x; points_v[1].y = CANVAS_HEIGHT;
                lv_canvas_draw_line(canvas, points_v, 2, &line_dsc);
            }
        }

        // Draw horizontal grid lines (Y axis) - same step size for square cells
        int y_grid_min = (int)floor(cached_y_min / grid_step) * grid_step;
        int y_grid_max = (int)ceil(cached_y_max / grid_step) * grid_step;

        for (int i = y_grid_min; i <= y_grid_max; i += grid_step) {
            lv_coord_t screen_y = mathToScreenY(i);
            if (screen_y >= 0 && screen_y < CANVAS_HEIGHT) {
                lv_point_t points_h[2];
                points_h[0].x = 0; points_h[0].y = screen_y;
                points_h[1].x = CANVAS_WIDTH; points_h[1].y = screen_y;
                lv_canvas_draw_line(canvas, points_h, 2, &line_dsc);
            }
        }

        // Draw main axes (thicker and brighter)
        line_dsc.color = lv_color_hex(0xFFFFFF);
        line_dsc.width = 2;

        // X-axis (y = 0)
        lv_coord_t axis_y = mathToScreenY(0);
        lv_point_t x_axis[2];
        x_axis[0].x = 0; x_axis[0].y = axis_y;
        x_axis[1].x = CANVAS_WIDTH; x_axis[1].y = axis_y;
        lv_canvas_draw_line(canvas, x_axis, 2, &line_dsc);

        // Y-axis (x = 0)
        lv_coord_t axis_x = mathToScreenX(0);
        lv_point_t y_axis[2];
        y_axis[0].x = axis_x; y_axis[0].y = 0;
        y_axis[1].x = axis_x; y_axis[1].y = CANVAS_HEIGHT;
        lv_canvas_draw_line(canvas, y_axis, 2, &line_dsc);

        // Draw axis labels
        lv_draw_label_dsc_t label_dsc;
        lv_draw_label_dsc_init(&label_dsc);
        label_dsc.color = lv_color_hex(0xCCCCCC);
        label_dsc.font = &lv_font_montserrat_12;

        // Label spacing based on zoom
        int label_step = grid_step;
        if (cached_x_range <= 10) label_step = grid_step * 2;

        // X-axis labels
        if (axis_y >= 0 && axis_y < CANVAS_HEIGHT) {
            for (int i = x_grid_min; i <= x_grid_max; i += label_step) {
                if (i == 0) continue;
                char buf[8];
                snprintf(buf, sizeof(buf), "%d", i);
                lv_coord_t label_x = mathToScreenX(i);
                if (label_x >= 0 && label_x < CANVAS_WIDTH - 20) {
                    lv_canvas_draw_text(canvas, label_x - 8, axis_y + 5, 30, &label_dsc, buf);
                }
            }
        }

        // Y-axis labels
        if (axis_x >= 0 && axis_x < CANVAS_WIDTH) {
            for (int i = y_grid_min; i <= y_grid_max; i += label_step) {
                if (i == 0) continue;
                char buf[8];
                snprintf(buf, sizeof(buf), "%d", i);
                lv_coord_t label_y = mathToScreenY(i);
                if (label_y >= 10 && label_y < CANVAS_HEIGHT - 10) {
                    lv_canvas_draw_text(canvas, axis_x + 5, label_y - 6, 30, &label_dsc, buf);
                }
            }
        }

        // Draw origin marker (circle at 0,0)
        lv_draw_rect_dsc_t rect_dsc;
        lv_draw_rect_dsc_init(&rect_dsc);
        rect_dsc.bg_color = lv_color_hex(0xFFFFFF);
        rect_dsc.radius = LV_RADIUS_CIRCLE;
        rect_dsc.bg_opa = LV_OPA_COVER;

        lv_coord_t origin_x = mathToScreenX(0);
        lv_coord_t origin_y = mathToScreenY(0);
        lv_canvas_draw_rect(canvas, origin_x - 3, origin_y - 3, 6, 6, &rect_dsc);
    }

    // Plot the selected function
    void plotFunction(int func_index) {
        if (func_index < 0 || func_index >= FUNCTION_COUNT) return;

        const MathFunction& math_func = FUNCTION_LIBRARY[func_index];

        lv_draw_line_dsc_t line_dsc;
        lv_draw_line_dsc_init(&line_dsc);
        line_dsc.color = math_func.color;
        line_dsc.width = 2;

        // Sample the function at each pixel column
        for (lv_coord_t screen_x = 0; screen_x < CANVAS_WIDTH - 1; screen_x++) {
            float x1 = screenToMathX(screen_x);
            float x2 = screenToMathX(screen_x + 1);

            float y1 = math_func.func(x1);
            float y2 = math_func.func(x2);

            // Skip if either point is invalid (NAN or out of bounds)
            if (isnan(y1) || isnan(y2)) continue;
            if (y1 < cached_y_min || y1 > cached_y_max) continue;
            if (y2 < cached_y_min || y2 > cached_y_max) continue;

            lv_coord_t screen_y1 = mathToScreenY(y1);
            lv_coord_t screen_y2 = mathToScreenY(y2);

            // Skip if the line is too steep (likely discontinuity)
            if (abs(screen_y2 - screen_y1) > 100) continue;

            lv_point_t points[2];
            points[0].x = screen_x; points[0].y = screen_y1;
            points[1].x = screen_x + 1; points[1].y = screen_y2;
            lv_canvas_draw_line(canvas, points, 2, &line_dsc);
        }
    }

    // Redraw the entire graph
    void redrawGraph() {
        updateCachedValues();
        drawGraphBackground();
        if (selected_function_index >= 0) {
            plotFunction(selected_function_index);
        }
    }

    // Update button styles to show selection (optimized: only update changed buttons)
    void updateButtonStyles() {
        // Deselect previous button
        if (previous_selected_index >= 0 && previous_selected_index != selected_function_index) {
            lv_obj_set_style_bg_color(function_buttons[previous_selected_index],
                lv_color_hex(0x2A2A2A), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(function_buttons[previous_selected_index],
                LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        // Select new button
        lv_obj_set_style_bg_color(function_buttons[selected_function_index],
            lv_color_hex(0x4A90E2), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(function_buttons[selected_function_index],
            LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

        previous_selected_index = selected_function_index;
    }

public:
    FunctionPlotterUI() :
        main_container(nullptr),
        sidebar(nullptr),
        graph_area(nullptr),
        canvas(nullptr),
        canvas_buffer(nullptr),
        selected_function_index(0),
        touch_panel(nullptr),
        math_x_min(-10.0f),
        math_x_max(10.0f),
        cached_x_range(20.0f),
        cached_y_range(15.0f),
        cached_y_min(-7.5f),
        cached_y_max(7.5f),
        last_pinch_distance(0),
        pinch_active(false),
        last_redraw_time(0),
        previous_selected_index(-1) {

        for (int i = 0; i < 16; i++) {
            function_buttons[i] = nullptr;
        }
    }

    ~FunctionPlotterUI() {
        if (canvas_buffer) {
            heap_caps_free(canvas_buffer);
        }
    }

    void init(Touch* tp = nullptr) {
        touch_panel = tp;

        // Create main container
        main_container = lv_obj_create(lv_scr_act());
        lv_obj_set_size(main_container, 800, 480);
        lv_obj_set_pos(main_container, 0, 0);
        lv_obj_set_flex_flow(main_container, LV_FLEX_FLOW_ROW);
        lv_obj_set_style_pad_all(main_container, 0, 0);
        lv_obj_clear_flag(main_container, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(main_container, lv_color_hex(0x000000), LV_PART_MAIN);

        // Create left sidebar (20% width = 160px)
        sidebar = lv_obj_create(main_container);
        lv_obj_set_size(sidebar, 160, 480);
        lv_obj_set_flex_flow(sidebar, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(sidebar, 5, 0);
        lv_obj_set_style_pad_row(sidebar, 5, 0);
        lv_obj_set_style_bg_color(sidebar, lv_color_hex(0x1E1E1E), LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(sidebar, LV_SCROLLBAR_MODE_AUTO);

        // Create function buttons in sidebar
        for (int i = 0; i < FUNCTION_COUNT; i++) {
            function_buttons[i] = lv_btn_create(sidebar);
            lv_obj_set_size(function_buttons[i], 145, 50);

            // Set default (unselected) style immediately
            lv_obj_set_style_bg_color(function_buttons[i],
                lv_color_hex(0x2A2A2A), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(function_buttons[i],
                LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

            lv_obj_add_event_cb(function_buttons[i], function_button_event_cb,
                              LV_EVENT_CLICKED, this);

            lv_obj_t* label = lv_label_create(function_buttons[i]);
            lv_label_set_text(label, FUNCTION_LIBRARY[i].equation);
            lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
            lv_obj_center(label);
        }

        // Create right graph area (80% width = 640px)
        graph_area = lv_obj_create(main_container);
        lv_obj_set_size(graph_area, 640, 480);
        lv_obj_set_style_pad_all(graph_area, 0, 0);
        lv_obj_clear_flag(graph_area, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_bg_color(graph_area, lv_color_hex(0x000000), LV_PART_MAIN);

        // Allocate canvas buffer in PSRAM (614KB)
        canvas_buffer = (lv_color_t*)heap_caps_malloc(
            CANVAS_WIDTH * CANVAS_HEIGHT * sizeof(lv_color_t),
            MALLOC_CAP_SPIRAM
        );
        if (!canvas_buffer) {
            Serial.println("Failed to allocate canvas buffer in PSRAM!");
            return;
        }

        // Create canvas for drawing
        canvas = lv_canvas_create(graph_area);
        lv_canvas_set_buffer(canvas, canvas_buffer, CANVAS_WIDTH, CANVAS_HEIGHT, LV_IMG_CF_TRUE_COLOR);
        lv_obj_set_pos(canvas, 0, 0);

        // Set initial selection and draw
        selectFunction(0);
    }

    void selectFunction(int index) {
        if (index < 0 || index >= FUNCTION_COUNT) return;

        selected_function_index = index;
        updateButtonStyles();
        redrawGraph();

        Serial.printf("Selected function: %s\n", FUNCTION_LIBRARY[index].equation);
    }

    void update() {
        // Handle pinch-to-zoom
        if (!touch_panel) return;

        TouchPoint points[2];
        int num_points = touch_panel->readPoints(points, 2, 0);

        if (num_points == 2) {
            // Calculate distance between two fingers
            float dx = points[1].x - points[0].x;
            float dy = points[1].y - points[0].y;
            float distance = sqrt(dx * dx + dy * dy);

            if (pinch_active && last_pinch_distance > 0) {
                float scale = last_pinch_distance / distance;

                // Only apply if scale change is significant
                if (fabs(scale - 1.0f) > 0.01f) {
                    // Apply zoom centered on current view (X axis)
                    float center = (math_x_min + math_x_max) / 2.0f;
                    float half_range = (math_x_max - math_x_min) / 2.0f * scale;

                    // Apply with limits
                    float new_range = half_range * 2;
                    if (new_range >= MIN_RANGE && new_range <= MAX_RANGE) {
                        math_x_min = center - half_range;
                        math_x_max = center + half_range;

                        // Debounce: only redraw at 30 FPS max
                        unsigned long now = millis();
                        if (now - last_redraw_time >= REDRAW_INTERVAL_MS) {
                            lvgl_port_lock(-1);
                            redrawGraph();
                            lvgl_port_unlock();
                            last_redraw_time = now;
                        }
                    }
                }
            }

            last_pinch_distance = distance;
            pinch_active = true;
        } else {
            // Reset pinch state when less than 2 fingers
            pinch_active = false;
            last_pinch_distance = 0;
        }
    }

    // Reset zoom to default
    void resetZoom() {
        math_x_min = -10.0f;
        math_x_max = 10.0f;
        redrawGraph();
    }
};

#endif // FUNCTION_PLOTTER_H
