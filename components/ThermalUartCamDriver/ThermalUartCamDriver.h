#pragma once

#include "esp_log.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include <stdio.h>
#include "string.h"

#define TH_TAG "ThUartDriver"

#define UART_BUF_SIZE (1024)

typedef struct thermal_cam_t {
    uart_port_t uart_port;
    gpio_num_t uart_tx;
    gpio_num_t uart_rx;
} thermal_cam_t;

enum PseudoColor {
    WHOT = 0x0,
    BHOT = 0x1,
    Fusion1 = 0x2,
    Rainbow = 0x3,
    Fusion2 = 0x4,
    IronRed1 = 0x5,
    IronRed2 = 0x6,
    DarkBrown = 0x7,
    Color1 = 0x8,
    Color2 = 0x9,
    IceAndFire = 0xA,
    Rain = 0xB,
    GreenHot = 0xC,
    RedHot = 0xD,
    DarkBlue = 0xE,
};

enum ShutterBehavior {
    Disabled = 0x0,
    TimeControlled = 0x1,
    TempDifferenceControlled = 0x2,
    AutoControlled = 0x3,
};

enum CrosshairDirection {
    UP = 0x02,
    DOWN = 0x03,
    LEFT = 0x04,
    RIGHT = 0x05,
};

enum MirrorMode {
    NoMirror = 0x0,
    CenterMirror = 0x1,
    LeftRightMirror = 0x2,
    TopBottomMirror = 0x3,
};

enum ZoomLevel {
    X1 = 0x00,
    x2 = 0x01,
    x4 = 0x02,
    x8 = 0x03,
};

#define DEFAULT_VALUES {.crosshair_en = false, .crosshair_x = 128, .crosshair_y = 96, .pseudo_color = WHOT, .brightness = 50, .contrast = 50, .enhancement = 50, .zoom = X1, .shutter_behavior = AutoControlled, .shutter_interval = 10, .spatial_denoise = 50, .temporal_denoise = 50, .mirror_mode = NoMirror}

typedef struct value_preset_t{
    bool crosshair_en;
    int crosshair_x;
    int crosshair_y;
    enum PseudoColor pseudo_color;
    uint8_t brightness;
    uint8_t contrast;
    uint8_t enhancement;
    enum ZoomLevel zoom;
    enum ShutterBehavior shutter_behavior;
    uint16_t shutter_interval;
    uint8_t spatial_denoise;
    uint8_t temporal_denoise;
    enum MirrorMode mirror_mode;
} value_preset_t;

uint8_t checksum(char* buf, size_t len);
void thermal_cam_init(thermal_cam_t* cam);
esp_err_t thermal_cam_write_command(thermal_cam_t* cam, char* cmd, size_t len);
esp_err_t thermal_cam_set_color_pallet(thermal_cam_t* cam, enum PseudoColor pallet);
void thermal_cam_save_settings(thermal_cam_t* cam);
esp_err_t thermal_cam_set_brightness(thermal_cam_t* cam, uint8_t brightness);
esp_err_t thermal_cam_set_contrast(thermal_cam_t* cam, uint8_t contrast);
void thermal_cam_factory_restore(thermal_cam_t* cam);
void thermal_cam_NUC(thermal_cam_t* cam);
void thermal_cam_BG_correction(thermal_cam_t* cam);
void thermal_cam_vignetting_correction(thermal_cam_t* cam);
esp_err_t thermal_cam_set_auto_shutter_control(thermal_cam_t* cam, enum ShutterBehavior behavior);
esp_err_t thermal_cam_set_auto_shutter_time_interval(thermal_cam_t* cam, uint16_t time_in_minutes);
esp_err_t thermal_cam_show_crosshair(thermal_cam_t* cam, bool show_crosshair);
esp_err_t thermal_cam_move_crosshair(thermal_cam_t* cam, enum CrosshairDirection direction);
esp_err_t thermal_cam_move_crosshair_N_pixels(thermal_cam_t* cam, enum CrosshairDirection direction, uint8_t n_pixels);
void thermal_cam_centre_crosshair(thermal_cam_t* cam);
esp_err_t thermal_cam_set_crosshair_XY(thermal_cam_t* cam, int x, int y);
esp_err_t thermal_cam_set_image_enhancement(thermal_cam_t* cam, uint8_t enhancement_level);
esp_err_t thermal_cam_set_spatial_denoising(thermal_cam_t* cam, uint8_t denoising_intensity);
esp_err_t thermal_cam_set_temporal_denoising(thermal_cam_t* cam, uint8_t denoising_intensity);
esp_err_t thermal_cam_set_mirror_mode(thermal_cam_t* cam, enum MirrorMode mirror_mode);
esp_err_t thermal_cam_set_zoom_level(thermal_cam_t* cam, enum ZoomLevel zoom);
void thermal_cam_apply_preset(thermal_cam_t* cam, value_preset_t* preset);