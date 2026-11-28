/*
 * traffic_light.c
 *
 *  Created on: Nov 14, 2026
 *      Author: Admin
 */

#include "traffic_light.h"
#include "main.h"

void traffic_set(uint8_t road, uint8_t color) {
    GPIO_PinState pinA_state = GPIO_PIN_RESET;
    GPIO_PinState pinB_state = GPIO_PIN_RESET; // Mặc định an toàn là OFF (00)

    // Bảng giải mã 2-bit (A, B) chuẩn trên mạch ACLAB_HCMUT Traffic Light Module:
    // 00: OFF | 01: YEL (AMBER) | 10: GRE (GREEN) | 11: RED
    switch (color) {
        case OFF:
            pinA_state = GPIO_PIN_RESET;
            pinB_state = GPIO_PIN_RESET;
            break;
        case AMBER:
            pinA_state = GPIO_PIN_RESET;
            pinB_state = GPIO_PIN_SET;
            break;
        case GREEN:
            pinA_state = GPIO_PIN_SET;
            pinB_state = GPIO_PIN_RESET;
            break;
        case RED:
            pinA_state = GPIO_PIN_SET;
            pinB_state = GPIO_PIN_SET;
            break;
        default:
            pinA_state = GPIO_PIN_RESET;
            pinB_state = GPIO_PIN_RESET; // OFF
            break;
    }

    if (road == ROAD_1) {
        HAL_GPIO_WritePin(TL1_A_GPIO_Port, TL1_A_Pin, pinA_state);
        HAL_GPIO_WritePin(TL1_B_GPIO_Port, TL1_B_Pin, pinB_state);
    } else if (road == ROAD_2) {
        HAL_GPIO_WritePin(TL2_A_GPIO_Port, TL2_A_Pin, pinA_state);
        HAL_GPIO_WritePin(TL2_B_GPIO_Port, TL2_B_Pin, pinB_state);
    }
}

