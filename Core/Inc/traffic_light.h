/*
 * traffic_light.h
 *
 *  Created on: Nov 14, 2026
 *      Author: Admin
 */

#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>

#define ROAD_1  1
#define ROAD_2  2

#define OFF     0
#define AMBER   1
#define GREEN   2
#define RED     3

void traffic_set(uint8_t road, uint8_t color);

#endif /* INC_TRAFFIC_LIGHT_H_ */
