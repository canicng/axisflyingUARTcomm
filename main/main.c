#include <stdio.h>
#include "ThermalUartCamDriver.h"

#define TX_PIN       GPIO_NUM_1

thermal_cam_t cam = {
    .uart_port = UART_NUM_1,
    .uart_tx = TX_PIN,
    .uart_rx = -1,
};

void app_main(void) {
    thermal_cam_init(&cam);

    thermal_cam_set_color_pallet(&cam, RedHot);
    /*Add further stuff here, or load presets, etc.*/
}
