/**
  ******************************************************************************
  * @file           : Src/fsm_automatic.c
  * @brief          : Finite State Machine for Automatic Traffic Light Mode (Step 6)
  ******************************************************************************
  */

#include "fsm_automatic.h"
#include "lcd.h"
#include <stdio.h>

static const char* color_to_string(TrafficColor_t c)
{
    switch (c)
    {
        case TRAFFIC_RED:   return "RED";
        case TRAFFIC_AMBER: return "AMB";
        case TRAFFIC_GREEN: return "GRN";
        default:            return "OFF";
    }
}

static const char* state_to_string(SystemState_t s)
{
    switch (s)
    {
        case AUTO_RED1_GREEN2: return "Phase 1 (R1:RED, R2:GRN)";
        case AUTO_RED1_AMBER2: return "Phase 2 (R1:RED, R2:AMB)";
        case AUTO_GREEN1_RED2: return "Phase 3 (R1:GRN, R2:RED)";
        case AUTO_AMBER1_RED2: return "Phase 4 (R1:AMB, R2:RED)";
        default:               return "UNKNOWN";
    }
}

void fsm_automatic_init(void)
{
    /* Ensure invariant: time_red = time_green + time_amber */
    if (time_red != time_green + time_amber)
    {
        time_red = time_green + time_amber;
    }

    status = AUTO_RED1_GREEN2;

    /* Initial lights: Road 1 = RED, Road 2 = GREEN */
    traffic_set(ROAD_1, TRAFFIC_RED);
    traffic_set(ROAD_2, TRAFFIC_GREEN);

    countdown_road1 = time_red;
    countdown_road2 = time_green;

    /* Set timers: Phase 1 lasts for time_green */
    setTimer(TIMER_FSM, time_green * 1000);
    setTimer(TIMER_COUNTDOWN, 1000);

    printf("\r\n=======================================================\r\n");
    printf("   [FSM AUTOMATIC TRAFFIC LIGHT INITIALIZED]\r\n");
    printf("   Timing: RED=%ds, GREEN=%ds, AMBER=%ds\r\n", time_red, time_green, time_amber);
    printf("   >>> [PHASE 1] Road 1: RED (%ds) | Road 2: GREEN (%ds)\r\n", countdown_road1, countdown_road2);
    printf("=======================================================\r\n\r\n");
}

void fsm_automatic_run(void)
{
    /* 1. State Machine Transitions (check FSM timer first) */
    switch (status)
    {
        case AUTO_RED1_GREEN2:
            traffic_set(ROAD_1, TRAFFIC_RED);
            traffic_set(ROAD_2, TRAFFIC_GREEN);

            if (timer_flag[TIMER_FSM] == 1)
            {
                status = AUTO_RED1_AMBER2;
                setTimer(TIMER_FSM, time_amber * 1000);

                /* Road 1 stays RED (countdown remaining: time_amber). Road 2 enters AMBER. */
                countdown_road1 = time_amber;
                countdown_road2 = time_amber;

                traffic_set(ROAD_1, TRAFFIC_RED);
                traffic_set(ROAD_2, TRAFFIC_AMBER);

                printf("\r\n>>> [CHUYEN PHA 2] Duong 1: DO (con %ds) | Duong 2: VANG (%ds)\r\n",
                       countdown_road1, countdown_road2);
            }
            break;

        case AUTO_RED1_AMBER2:
            traffic_set(ROAD_1, TRAFFIC_RED);
            traffic_set(ROAD_2, TRAFFIC_AMBER);

            if (timer_flag[TIMER_FSM] == 1)
            {
                status = AUTO_GREEN1_RED2;
                setTimer(TIMER_FSM, time_green * 1000);

                /* Road 1 turns GREEN. Road 2 turns RED. */
                countdown_road1 = time_green;
                countdown_road2 = time_red;

                traffic_set(ROAD_1, TRAFFIC_GREEN);
                traffic_set(ROAD_2, TRAFFIC_RED);

                printf("\r\n>>> [CHUYEN PHA 3] Duong 1: XANH (%ds) | Duong 2: DO (%ds)\r\n",
                       countdown_road1, countdown_road2);
            }
            break;

        case AUTO_GREEN1_RED2:
            traffic_set(ROAD_1, TRAFFIC_GREEN);
            traffic_set(ROAD_2, TRAFFIC_RED);

            if (timer_flag[TIMER_FSM] == 1)
            {
                status = AUTO_AMBER1_RED2;
                setTimer(TIMER_FSM, time_amber * 1000);

                /* Road 1 turns AMBER. Road 2 stays RED (countdown remaining: time_amber). */
                countdown_road1 = time_amber;
                countdown_road2 = time_amber;

                traffic_set(ROAD_1, TRAFFIC_AMBER);
                traffic_set(ROAD_2, TRAFFIC_RED);

                printf("\r\n>>> [CHUYEN PHA 4] Duong 1: VANG (%ds) | Duong 2: DO (con %ds)\r\n",
                       countdown_road1, countdown_road2);
            }
            break;

        case AUTO_AMBER1_RED2:
            traffic_set(ROAD_1, TRAFFIC_AMBER);
            traffic_set(ROAD_2, TRAFFIC_RED);

            if (timer_flag[TIMER_FSM] == 1)
            {
                status = AUTO_RED1_GREEN2;
                setTimer(TIMER_FSM, time_green * 1000);

                /* Road 1 turns RED. Road 2 turns GREEN. */
                countdown_road1 = time_red;
                countdown_road2 = time_green;

                traffic_set(ROAD_1, TRAFFIC_RED);
                traffic_set(ROAD_2, TRAFFIC_GREEN);

                printf("\r\n>>> [CHUYEN PHA 1] Duong 1: DO (%ds) | Duong 2: XANH (%ds)\r\n",
                       countdown_road1, countdown_road2);
            }
            break;

        default:
            fsm_automatic_init();
            break;
    }

    /* 2. 1-second countdown clock for real-time display */
    if (timer_flag[TIMER_COUNTDOWN] == 1)
    {
        setTimer(TIMER_COUNTDOWN, 1000);

        TrafficColor_t r1_col = TRAFFIC_OFF;
        TrafficColor_t r2_col = TRAFFIC_OFF;

        switch (status)
        {
            case AUTO_RED1_GREEN2:
                r1_col = TRAFFIC_RED;   r2_col = TRAFFIC_GREEN; break;
            case AUTO_RED1_AMBER2:
                r1_col = TRAFFIC_RED;   r2_col = TRAFFIC_AMBER; break;
            case AUTO_GREEN1_RED2:
                r1_col = TRAFFIC_GREEN; r2_col = TRAFFIC_RED;   break;
            case AUTO_AMBER1_RED2:
                r1_col = TRAFFIC_AMBER; r2_col = TRAFFIC_RED;   break;
            default:
                break;
        }

        /* Print real-time state & countdown to UART */
        printf("[TRAFFIC] R1: %s (%02ds) | R2: %s (%02ds) | %s\r\n",
               color_to_string(r1_col), countdown_road1,
               color_to_string(r2_col), countdown_road2,
               state_to_string(status));

        /* Update LCD Line 1 if connected */
        if (lcd_is_connected())
        {
            char lcd_buf[17];
            snprintf(lcd_buf, sizeof(lcd_buf), "R1:%s%02d R2:%s%02d",
                     color_to_string(r1_col), countdown_road1,
                     color_to_string(r2_col), countdown_road2);
            lcd_set_cursor(0, 0);
            lcd_print_string(lcd_buf);
        }

        /* Decrement countdown for next second (stop at 1, transition resets it) */
        if (countdown_road1 > 1) countdown_road1--;
        if (countdown_road2 > 1) countdown_road2--;
    }
}
