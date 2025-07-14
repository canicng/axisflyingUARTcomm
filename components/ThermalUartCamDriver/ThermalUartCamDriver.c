#include <stdio.h>
#include "ThermalUartCamDriver.h"

uint8_t checksum(char* buf, size_t len) {
    int accumulator = 0;
    for (int i=0; i < len; i++) {
        accumulator += buf[i];
    }

    return (uint8_t)(accumulator & 0xFF);
}

void thermal_cam_init(thermal_cam_t* cam) {
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(cam->uart_port, UART_BUF_SIZE * 2, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(cam->uart_port, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(cam->uart_port, cam->uart_tx, cam->uart_rx, -1, -1));
}

esp_err_t thermal_cam_write_command(thermal_cam_t* cam, char* cmd, size_t len) {
    int bytes_written;

    ESP_LOG_BUFFER_HEXDUMP(TH_TAG, cmd, len, ESP_LOG_INFO);
    
    for (int i=0; i < len; i++) {
        bytes_written = uart_write_bytes(cam->uart_port, cmd + i, 1);
        if (bytes_written == -1) {
            ESP_LOGE(TH_TAG, "Failed to write byte%d of %*s command to UART", i, len, cmd);
            return ESP_FAIL;
        }   
    }

    return ESP_OK;
}

/**
 * @brief Set color pallet of output-image
*/
esp_err_t thermal_cam_set_color_pallet(thermal_cam_t* cam, enum PseudoColor pallet) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x20, 0x00, (uint8_t)pallet, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Save settings, documentation claims this works for saving the selected color pallet, unsure what else is saved alog with it
*/
void thermal_cam_save_settings(thermal_cam_t* cam) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x74, 0x10, 0x00, 0x00, 0xBA /*CHK*/, 0xFF /*EOL*/};

    (void)thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Sets brightness of the output-image, values from 0 to 100 
*/
esp_err_t thermal_cam_set_brightness(thermal_cam_t* cam, uint8_t brightness) {
    if (!(brightness <= 100)) {
        ESP_LOGE(TH_TAG, "Brightness (%d) must be between 0 and 100", brightness);
        return ESP_FAIL;
    }

    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x02, 0x00, brightness, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Sets contrast of the output-image, values from 0 to 100 
*/
esp_err_t thermal_cam_set_contrast(thermal_cam_t* cam, uint8_t contrast) {
    if (!(contrast <= 100)) {
        ESP_LOGE(TH_TAG, "Contrast (%d) must be between 0 and 100", contrast);
        return ESP_FAIL;
    }

    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x03, 0x00, contrast, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Restores camera modules to factory settings
*/
void thermal_cam_factory_restore(thermal_cam_t* cam) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x74, 0x0F, 0x00, 0x00, 0xB9 /*CHK*/, 0xFF /*EOL*/};

    (void)thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Manual shutter correction for FFC and NUC calibration (will freze image temporarily)
*/
void thermal_cam_NUC(thermal_cam_t* cam) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x7C, 0x02, 0x00, 0x00, 0xB4 /*CHK*/, 0xFF /*EOL*/};

    (void)thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Manual background correction
*/
void thermal_cam_BG_correction(thermal_cam_t* cam) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x7C, 0x03, 0x00, 0x00, 0xB5 /*CHK*/, 0xFF /*EOL*/};

    (void)thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Manual vignetting correction
*/
void thermal_cam_vignetting_correction(thermal_cam_t* cam) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x7C, 0x0C, 0x00, 0x02, 0xC0 /*CHK*/, 0xFF /*EOL*/};

    (void)thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

/**
 * @brief Set behaviour of the auto shutter
*/
esp_err_t thermal_cam_set_auto_shutter_control(thermal_cam_t* cam, enum ShutterBehavior behavior) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x7C, 0x04, 0x00, (uint8_t)behavior, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_set_auto_shutter_time_interval(thermal_cam_t* cam, uint16_t time_in_minutes) {
    uint8_t* data_bytes = (uint8_t*)&time_in_minutes;

    char cmd[] = {0xF0/*BEGIN*/, 0x06 /*Size*/, 0x36, 0x7C, 0x00, 0x00, data_bytes[0], data_bytes[1], 0x00 /*CHK*/, 0xFF /*EOL*/};
    cmd[8] = checksum(cmd + 2, 6);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_show_crosshair(thermal_cam_t* cam, bool show_crosshair) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x1A, 0x00, show_crosshair ? 0x0F : 0x00, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_move_crosshair(thermal_cam_t* cam, enum CrosshairDirection direction) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x1A, 0x00, (uint8_t)direction, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_move_crosshair_N_pixels(thermal_cam_t* cam, enum CrosshairDirection direction, uint8_t n_pixels) {
    if (n_pixels > 15) {
        ESP_LOGW(TH_TAG, "Only lower 4bits of the `n_pixels` value are used, but more were given.");
    }
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x1A, 0x00, (((uint8_t)direction) << 4) | (n_pixels & 0x0F), 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

void thermal_cam_centre_crosshair(thermal_cam_t* cam) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x1A, 0x00, 0x06, 0xCE /*CHK*/, 0xFF /*EOL*/};
    (void)thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_set_crosshair_XY(thermal_cam_t* cam, int x, int y) {
    uint8_t remanider;
    esp_err_t err;

    thermal_cam_centre_crosshair(cam);

    enum CrosshairDirection x_dir = x < 128 ? LEFT : RIGHT;
    int x_dif = abs(128 - x);
    for (int i=0; i < x_dif / 15; i++) {
        err = thermal_cam_move_crosshair_N_pixels(cam, x_dir, 15);
        if (err != ESP_OK) {
            return err;
        }
    }
    remanider = x_dif % 15;
    if (remanider != 0) {
        err = thermal_cam_move_crosshair_N_pixels(cam, x_dir, remanider);
        if (err != ESP_OK) {
            return err;
        }
    }

    enum CrosshairDirection y_dir = y < 96 ? DOWN : UP;
    int y_dif = abs(96 - x);
    for (int i=0; i < x_dif / 15; i++) {
        err = thermal_cam_move_crosshair_N_pixels(cam, y_dir, 15);
        if (err != ESP_OK) {
            return err;
        }
    }
    remanider = y_dif % 15;
    if (remanider != 0) {
        err = thermal_cam_move_crosshair_N_pixels(cam, y_dir, remanider);
        if (err != ESP_OK) {
            return err;
        }
    }
    return ESP_OK;
}

esp_err_t thermal_cam_set_image_enhancement(thermal_cam_t* cam, uint8_t enhancement_level) {
        if (!(enhancement_level <= 100)) {
        ESP_LOGE(TH_TAG, "enhancement_level (%d) must be between 0 and 100", enhancement_level);
        return ESP_FAIL;
    }

    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x10, 0x00, enhancement_level, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_set_spatial_denoising(thermal_cam_t* cam, uint8_t denoising_intensity) {
        if (!(denoising_intensity <= 100)) {
        ESP_LOGE(TH_TAG, "denoising_intensity (%d) must be between 0 and 100", denoising_intensity);
        return ESP_FAIL;
    }

    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x15, 0x00, denoising_intensity, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_set_temporal_denoising(thermal_cam_t* cam, uint8_t denoising_intensity) {
        if (!(denoising_intensity <= 100)) {
        ESP_LOGE(TH_TAG, "denoising_intensity (%d) must be between 0 and 100", denoising_intensity);
        return ESP_FAIL;
    }

    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x78, 0x16, 0x00, denoising_intensity, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}


esp_err_t thermal_cam_set_mirror_mode(thermal_cam_t* cam, enum MirrorMode mirror_mode) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x70, 0x11, 0x00, (uint8_t)mirror_mode, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

esp_err_t thermal_cam_set_zoom_level(thermal_cam_t* cam, enum ZoomLevel zoom) {
    char cmd[] = {0xF0/*BEGIN*/, 0x05 /*Size*/, 0x36, 0x70, 0x12, 0x00, (uint8_t)zoom, 0x00 /*CHK*/, 0xFF /*EOL*/};

    cmd[7] = checksum(cmd + 2, 5);

    return thermal_cam_write_command(cam, cmd, sizeof(cmd));
}

void thermal_cam_apply_preset(thermal_cam_t* cam, value_preset_t* preset) {
    thermal_cam_show_crosshair(cam, preset->crosshair_en);
    thermal_cam_set_crosshair_XY(cam, preset->crosshair_x, preset->crosshair_y);
    thermal_cam_set_color_pallet(cam, preset->pseudo_color);
    thermal_cam_set_brightness(cam, preset->brightness);
    thermal_cam_set_contrast(cam, preset->contrast);
    thermal_cam_set_image_enhancement(cam, preset->enhancement);
    thermal_cam_set_zoom_level(cam, preset->zoom);
    thermal_cam_set_auto_shutter_control(cam, preset->shutter_behavior);
    thermal_cam_set_auto_shutter_time_interval(cam, preset->shutter_interval);
    thermal_cam_set_spatial_denoising(cam, preset->spatial_denoise);
    thermal_cam_set_temporal_denoising(cam, preset->temporal_denoise);
    thermal_cam_set_mirror_mode(cam, preset->mirror_mode);
}