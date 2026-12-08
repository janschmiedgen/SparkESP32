#pragma once
// Waveshare ESP32-C6-Touch-AMOLED-2.16: 480x480 AMOLED, SH8601-family controller
// on QSPI, AXP2101 PMIC on I2C. Display only: the CST9217 touch controller is
// present but unused. The reference board (see firmware/boards/README.md).

#define BOARD_ID            "waveshare-esp32c6-amoled-2.16"
#define BOARD_UI_W          480
#define BOARD_UI_H          480
#define BOARD_DISPLAY_MONO  0

// Paging through the screens (main/input.h). The two side buttons next to PWR: "IO10"
// (left, as the board stands upright) and "BOOT" (right); both pull to GND, 10k up.
// GPIO9 is a strapping pin, read only after boot. GPIO5 is the touch controller's
// interrupt line (schematic, board README).
#define BOARD_BTN_NEXT_GPIO   9
#define BOARD_BTN_PREV_GPIO   10
#define BOARD_TOUCH_INT_GPIO  5
