/**
  ******************************************************************************
  * @file           : Src/fsm_automatic.c
  * @brief          : Automatic Traffic Light FSM (Step 6 - Auto Mode)
  *
  * Button Controls in Automatic Mode:
  *   - BTN_1 (Board 1 Left) or Nucleo B1 : Switch AUTO -> MANUAL Mode
  *
  * 4-Phase Cycle (durations set via Tuning Mode):
  *   AUTO_RED1_GREEN2  ->  AUTO_RED1_AMBER2  ->  AUTO_GREEN1_RED2  ->  AUTO_AMBER1_RED2
  *        |_______________________________________________|
  *                   (loops continuously)
  *
  * Re-entry safety:
  *   When returning from Manual Mode, if Road 1 is already GREEN the FSM
  *   resumes at AUTO_GREEN1_RED2 to avoid an abrupt legal-phase violation.
  ******************************************************************************
  */

#include "fsm_automatic.h"
#include <stdio.h>

/* -------------------------------------------------------------------------- */
/*  Private helpers                                                            */
/* -------------------------------------------------------------------------- */

void auto_enter_phase(int next_status)
{
    status           = next_status;
    g_system_mode    = MODE_AUTO;
    g_auto_reset_req = 0U;

    switch (next_status)
    {
        case AUTO_RED1_GREEN2:
            g_road1_color      = RED;
            g_road2_color      = GREEN;
            g_road1_countdown  = g_time_red;
            g_road2_countdown  = g_time_green;
            traffic_set(ROAD_1, RED);
            traffic_set(ROAD_2, GREEN);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_green * 1000U);
            setTimer(TIMER_COUNTDOWN_1S,  1000U);
            break;

        case AUTO_RED1_AMBER2:
            g_road1_color      = RED;
            g_road2_color      = AMBER;
            g_road1_countdown  = g_time_amber;
            g_road2_countdown  = g_time_amber;
            traffic_set(ROAD_1, RED);
            traffic_set(ROAD_2, AMBER);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_amber * 1000U);
            setTimer(TIMER_COUNTDOWN_1S,  1000U);
            break;

        case AUTO_GREEN1_RED2:
            g_road1_color      = GREEN;
            g_road2_color      = RED;
            g_road1_countdown  = g_time_green;
            g_road2_countdown  = g_time_red;
            traffic_set(ROAD_1, GREEN);
            traffic_set(ROAD_2, RED);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_green * 1000U);
            setTimer(TIMER_COUNTDOWN_1S,  1000U);
            break;

        case AUTO_AMBER1_RED2:
        default:
            g_road1_color      = AMBER;
            g_road2_color      = RED;
            g_road1_countdown  = g_time_amber;
            g_road2_countdown  = g_time_amber;
            traffic_set(ROAD_1, AMBER);
            traffic_set(ROAD_2, RED);
            setTimer(TIMER_TRAFFIC_PHASE, (uint32_t)g_time_amber * 1000U);
            setTimer(TIMER_COUNTDOWN_1S,  1000U);
            break;
    }
}

void auto_mode_reset_cycle(void)
{
    /*
     * Smooth re-entry (Section 2.3.1):
     * Resume at the exact legal phase held in Manual Mode (or start at
     * AUTO_RED1_GREEN2 when returning from Tuning Mode / boot).
     */
    if (g_road1_color == RED && g_road2_color == AMBER)
    {
        auto_enter_phase(AUTO_RED1_AMBER2);
    }
    else if (g_road1_color == GREEN && g_road2_color == RED)
    {
        auto_enter_phase(AUTO_GREEN1_RED2);
    }
    else if (g_road1_color == AMBER && g_road2_color == RED)
    {
        auto_enter_phase(AUTO_AMBER1_RED2);
    }
    else
    {
        auto_enter_phase(AUTO_RED1_GREEN2);
    }
}

/* -------------------------------------------------------------------------- */
/*  Public FSM runner                                                          */
/* -------------------------------------------------------------------------- */

void fsm_automatic_run(void)
{
    /* Only process when status is within the AUTO range */
    if (status < AUTO_INIT || status > AUTO_AMBER1_RED2)
    {
        return;
    }

    /* BTN_1 (Board 1 Left) or Nucleo B1: Transition safely AUTO -> MANUAL */
    if (isButtonPressed(BTN_1) || isButtonPressed(BTN_USER))
    {
        button_clear_flags();
        status = MAN_INIT;
        printf("[AUTO] Mode switch: AUTO -> MANUAL\r\n");
        return;
    }

    /* On first entry or after returning from another mode, reset the cycle */
    if (status == AUTO_INIT || g_auto_reset_req != 0U)
    {
        auto_mode_reset_cycle();
        return;
    }

    /* 1-second countdown update for LCD Row 0 */
    if (timer_flag[TIMER_COUNTDOWN_1S] == 1U)
    {
        if (g_road1_countdown > 1U) g_road1_countdown--;
        if (g_road2_countdown > 1U) g_road2_countdown--;
        setTimer(TIMER_COUNTDOWN_1S, 1000U);
    }

    /* Automatic 4-phase cycle transitions on TIMER_TRAFFIC_PHASE expiry */
    if (timer_flag[TIMER_TRAFFIC_PHASE] == 1U)
    {
        switch (status)
        {
            case AUTO_RED1_GREEN2:
                auto_enter_phase(AUTO_RED1_AMBER2);
                break;
            case AUTO_RED1_AMBER2:
                auto_enter_phase(AUTO_GREEN1_RED2);
                break;
            case AUTO_GREEN1_RED2:
                auto_enter_phase(AUTO_AMBER1_RED2);
                break;
            case AUTO_AMBER1_RED2:
            default:
                auto_enter_phase(AUTO_RED1_GREEN2);
                break;
        }
    }
}
