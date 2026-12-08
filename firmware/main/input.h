#pragma once
// Buttons and taps that page through the screens (ui_page_step). A board says what
// it has in its board_config.h, each optional:
//   BOARD_BTN_NEXT_GPIO   a push button to GND (pulled up): next screen
//   BOARD_BTN_PREV_GPIO   the same: previous screen
//   BOARD_TOUCH_INT_GPIO  the touch controller's interrupt line (active low): a tap
//                         anywhere is the next screen
// A board with none of them still pages from the console (`page`).

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    unsigned next, prev;        // button presses
    unsigned touch_edges;       // falling edges on the touch interrupt line
    unsigned taps;              // those that counted as a tap
} input_counts_t;

void           input_start(void);
input_counts_t input_counts(void);

#ifdef __cplusplus
}
#endif
