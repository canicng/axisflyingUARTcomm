# JS-Mini/FS-Mini/ED-Mini/Axisflying/etc. UART driver for Esp32

Basic show case of how to setup the driver in an esp-idf project.

# Getting started
To get this working in your own project: 

1. Include the `ThermalUartCamDriver` in your components folder inside the project.
2. Add the component as a requirment in for `main/CMakeLists.txt` file, like in the example files.
3. `#include "ThermalUartCamDriver.h"` in your `main.c` file
4. Create a `thermal_cam_t` variable. Some esp32 only have 2x hardware UARTs, for those it should use `UART_NUM_1`, on some, like the S3, that have 3x UARTs `UART_NUM_2` is also an option. `UART_NUM_0` is reserved for debugging/logging.
5. Call functions found in the `ThermalUartCamDriver.h` header to send commands to the thermal camera module.
