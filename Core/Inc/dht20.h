/**
  ******************************************************************************
  * @file           : Inc/dht20.h
  * @brief          : Header for DHT20 Temperature & Humidity Sensor Driver
  *                   (Step 5 - Ngan's Task)
  ******************************************************************************
  */

#ifndef __DHT20_H
#define __DHT20_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define DHT20_I2C_ADDR_7BIT       0x38
#define DHT20_I2C_ADDR_HAL        (DHT20_I2C_ADDR_7BIT << 1)

typedef enum {
    DHT20_OK = 0,
    DHT20_ERR_NOT_FOUND,
    DHT20_ERR_INIT,
    DHT20_ERR_BUSY,
    DHT20_ERR_CRC,
    DHT20_ERR_I2C
} DHT20_Status_t;

typedef struct {
    float temperature;
    float humidity;
    uint32_t raw_temperature;
    uint32_t raw_humidity;
    uint8_t is_valid;
    uint32_t last_read_time;
} DHT20_Data_t;

/**
  * @brief  Initialize DHT20 sensor on specified I2C bus.
  * @param  hi2c: Pointer to I2C handle
  * @return DHT20_OK on success, or error code
  */
DHT20_Status_t DHT20_Init(I2C_HandleTypeDef *hi2c);

/**
  * @brief  Trigger measurement and read data synchronously (blocks ~80ms).
  * @param  temperature: Pointer to store temperature in Celsius
  * @param  humidity: Pointer to store relative humidity in %
  * @return DHT20_OK on success, or error code
  */
DHT20_Status_t DHT20_Read(float *temperature, float *humidity);

/**
  * @brief  Trigger measurement without blocking (for use with Scheduler/Timer).
  * @return DHT20_OK on success, or error code
  */
DHT20_Status_t DHT20_TriggerMeasurement(void);

/**
  * @brief  Read sensor data after conversion delay (>= 80ms after trigger).
  * @param  temperature: Pointer to store temperature in Celsius
  * @param  humidity: Pointer to store relative humidity in %
  * @return DHT20_OK on success, or error code
  */
DHT20_Status_t DHT20_ReadData(float *temperature, float *humidity);

/**
  * @brief  Get latest cached DHT20 data.
  * @return Pointer to internal DHT20_Data_t struct
  */
const DHT20_Data_t* DHT20_GetLatestData(void);

#ifdef __cplusplus
}
#endif

#endif /* __DHT20_H */
