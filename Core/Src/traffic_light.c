/**
  ******************************************************************************
  * @file           : Src/traffic_light.c
  * @brief          : Implementation of Traffic Light Driver (Step 3.2 & Step 5)
  ******************************************************************************
  */

#include "traffic_light.h"

/*
 * 2-pin logic mapping matching physical module (ACLAB_HCMUT):
 * AB - LED
 * 00 - OFF
 * 01 - YEL (Amber/Yellow)
 * 10 - GRE (Green)
 * 11 - RED (Red)
 */
typedef struct {
    uint8_t a;
    uint8_t b;
} SignalPair_t;

static const SignalPair_t g_color_map[4] = {
    [TRAFFIC_OFF]   = {0, 0},
    [TRAFFIC_GREEN] = {1, 0}, /* A=1, B=0 -> GREEN (theo bảng in trên module) */
    [TRAFFIC_AMBER] = {0, 1}, /* A=0, B=1 -> YELLOW (theo bảng in trên module) */
    [TRAFFIC_RED]   = {1, 1}  /* A=1, B=1 -> RED */
};

void traffic_light_init(void)
{
    traffic_set(ROAD_1, TRAFFIC_OFF);
    traffic_set(ROAD_2, TRAFFIC_OFF);
}

void traffic_set_raw(uint8_t road, uint8_t signal_a, uint8_t signal_b)
{
    GPIO_PinState pin_a_state = signal_a ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState pin_b_state = signal_b ? GPIO_PIN_SET : GPIO_PIN_RESET;

    if (road == ROAD_1)
    {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, pin_a_state);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, pin_b_state);
    }
    else if (road == ROAD_2)
    {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, pin_a_state);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, pin_b_state);
    }
}

void traffic_set(uint8_t road, TrafficColor_t color)
{
    if (color > TRAFFIC_RED)
    {
        color = TRAFFIC_OFF;
    }

    uint8_t sig_a = g_color_map[color].a;
    uint8_t sig_b = g_color_map[color].b;

    traffic_set_raw(road, sig_a, sig_b);
}

void traffic_light_test_combinations(void)
{
    printf("\r\n=========================================\r\n");
    printf("   [TRAFFIC LIGHT STEP 3.2 VERIFICATION]\r\n");
    printf("Testing 4 combinations (0,0)(0,1)(1,0)(1,1)...\r\n");
    printf("Hold each state for 2 seconds. Observe LEDs.\r\n");
    printf("=========================================\r\n");

    const char *state_labels[4] = {
        "(0, 0) -> Expected: OFF",
        "(0, 1) -> Expected: GREEN",
        "(1, 0) -> Expected: AMBER",
        "(1, 1) -> Expected: RED"
    };

    for (int i = 0; i < 4; i++)
    {
        uint8_t sig_a = (uint8_t)((i >> 1) & 1);
        uint8_t sig_b = (uint8_t)(i & 1);

        printf(" -> Combination [%d/4]: Signal A=%d, Signal B=%d [%s]\r\n",
               i + 1, sig_a, sig_b, state_labels[i]);

        /* Output to both Road 1 and Road 2 */
        traffic_set_raw(ROAD_1, sig_a, sig_b);
        traffic_set_raw(ROAD_2, sig_a, sig_b);

        /* Toggle on-board LED PA5 for visual sync */
        HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);

        HAL_Delay(2000);
    }

    printf("Step 3.2 Light test sequence complete!\r\n");
    printf("=========================================\r\n\r\n");

    /* Turn off all traffic lights after test */
    traffic_set(ROAD_1, TRAFFIC_OFF);
    traffic_set(ROAD_2, TRAFFIC_OFF);
}
