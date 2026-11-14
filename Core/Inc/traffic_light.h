/**
  ******************************************************************************
  * @file           : Inc/traffic_light.h
  * @brief          : Header for Traffic Light Driver (Step 3.2 & Step 5)
  ******************************************************************************
  */

#ifndef __TRAFFIC_LIGHT_H
#define __TRAFFIC_LIGHT_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

typedef enum {
    TRAFFIC_OFF = 0,
    TRAFFIC_GREEN = 1,
    TRAFFIC_AMBER = 2,
    TRAFFIC_RED = 3
} TrafficColor_t;

typedef enum {
    ROAD_1 = 1,
    ROAD_2 = 2
} TrafficRoad_t;

/**
  * @brief  Initialize traffic light pins (ensure outputs are OFF).
  */
void traffic_light_init(void);

/**
  * @brief  Set color for specified road.
  * @param  road: ROAD_1 or ROAD_2
  * @param  color: TRAFFIC_OFF, TRAFFIC_GREEN, TRAFFIC_AMBER, TRAFFIC_RED
  */
void traffic_set(uint8_t road, TrafficColor_t color);

/**
  * @brief  Directly write raw logic levels to control pins (for Step 3.2 testing).
  * @param  road: ROAD_1 or ROAD_2
  * @param  signal_a: 0 or 1
  * @param  signal_b: 0 or 1
  */
void traffic_set_raw(uint8_t road, uint8_t signal_a, uint8_t signal_b);

/**
  * @brief  Step 3.2 Hardware verification:
  *         Tests 4 combinations (0,0), (0,1), (1,0), (1,1) for 2s each
  *         and logs results to UART.
  */
void traffic_light_test_combinations(void);

#ifdef __cplusplus
}
#endif

#endif /* __TRAFFIC_LIGHT_H */
