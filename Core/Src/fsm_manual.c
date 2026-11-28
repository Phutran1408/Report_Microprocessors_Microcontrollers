#include "fsm_manual.h"

// Safe amber buffer duration (2000ms = 2s) before switching opposite road to green
#define SAFE_AMBER_DURATION 2000

void fsm_manual_run(void) {
    switch (status) {
        // 1. SAFE BUFFER STATE ON TRANSITION FROM AUTO TO MANUAL
        case MAN_INIT:
            // Clear pending button flags and reset Auto mode countdown timer
            button_clear_flags();
            setTimer(0, 0);

            // Update LCD display for Manual Mode
            lcd_clear();
            lcd_set_cursor(0, 0);
            lcd_print_string("MODE: MANUAL");
            lcd_set_cursor(1, 0);
            lcd_print_string("B2:R1  B3:R2");

            // Transition safely via Road 2 Amber for 2s before enabling Road 1 Green
            traffic_set(1, RED);
            traffic_set(2, AMBER);
            setTimer(0, SAFE_AMBER_DURATION);
            status = MAN_RED1_AMBER2;
            break;

        // 2. ROAD 1 GREEN - ROAD 2 RED
        case MAN_GREEN1_RED2:
            traffic_set(1, GREEN);
            traffic_set(2, RED);

            // If Button 3 is pressed (request Road 2 Green) -> Transition through Road 1 Amber first
            if (isButtonPressed(BTN_3)) {
                setTimer(0, SAFE_AMBER_DURATION);
                status = MAN_AMBER1_RED2;
            }
            // Switch to Tuning Mode (Button 1)
            else if (isButtonPressed(BTN_1)) {
                button_clear_flags();
                status = TUNING_INIT;
            }
            // Return to Automatic Mode (Button 4)
            else if (isButtonPressed(BTN_4)) {
                button_clear_flags();
                status = AUTO_INIT;
            }
            break;

        // 3. SAFE AMBER BUFFER FOR ROAD 1 (2 SECONDS)
        case MAN_AMBER1_RED2:
            traffic_set(1, AMBER);
            traffic_set(2, RED);

            // Wait for 2s amber timeout before turning Road 2 Green
            if (timer_flag[0] == 1) {
                status = MAN_RED1_GREEN2;
            }
            break;

        // 4. ROAD 1 RED - ROAD 2 GREEN
        case MAN_RED1_GREEN2:
            traffic_set(1, RED);
            traffic_set(2, GREEN);

            // If Button 2 is pressed (request Road 1 Green) -> Transition through Road 2 Amber first
            if (isButtonPressed(BTN_2)) {
                setTimer(0, SAFE_AMBER_DURATION);
                status = MAN_RED1_AMBER2;
            }
            // Switch to Tuning Mode (Button 1)
            else if (isButtonPressed(BTN_1)) {
                button_clear_flags();
                status = TUNING_INIT;
            }
            // Return to Automatic Mode (Button 4)
            else if (isButtonPressed(BTN_4)) {
                button_clear_flags();
                status = AUTO_INIT;
            }
            break;

        // 5. SAFE AMBER BUFFER FOR ROAD 2 (2 SECONDS)
        case MAN_RED1_AMBER2:
            traffic_set(1, RED);
            traffic_set(2, AMBER);

            // Wait for 2s amber timeout before turning Road 1 Green
            if (timer_flag[0] == 1) {
                status = MAN_GREEN1_RED2;
            }
            break;

        default:
            break;
    }
}