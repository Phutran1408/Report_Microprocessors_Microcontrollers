/**
  ******************************************************************************
  * @file           : Inc/dht20.h
  * @brief          : Header for Non-Blocking DHT20 Sensor Driver
  *                   (Step 5 - Ngan's Task, O(1) Scheduler Compatible)
  ******************************************************************************
  */

#ifndef __DHT20_H
#define __DHT20_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

#define DHT20_I2C_ADDR_7BIT       0x38U
#define DHT20_I2C_ADDR_HAL        (DHT20_I2C_ADDR_7BIT << 1)

/* Recommended Scheduler period for DHT20 trigger: 250 ticks = 2.5s (10ms tick) */
#define DHT20_READ_PERIOD_TICKS   250U
/* Conversion delay after 0xAC 0x33 0x00 command: 9 ticks = 90ms (>= 80ms spec) */
#define DHT20_CONV_DELAY_TICKS    9U

typedef enum {
    DHT20_OK = 0,
    DHT20_ERR_NOT_FOUND,
    DHT20_ERR_INIT,
    DHT20_ERR_BUSY,
    DHT20_ERR_CRC,
    DHT20_ERR_I2C
} DHT20_Status_t;

typedef struct {
    float temperature;          /* Temperature in Celsius */
    float humidity;             /* Relative Humidity in %RH */
    uint32_t raw_temperature;   /* 20-bit raw S_T */
    uint32_t raw_humidity;      /* 20-bit raw S_RH */
    uint8_t is_valid;           /* 1 if at least one valid sample has been decoded */
    DHT20_Status_t last_status; /* Status of most recent transaction */
    uint32_t sample_count;      /* Count of successful measurements */
} DHT20_Data_t;

/**
  * @brief  Initialize DHT20 sensor on specified I2C bus (no HAL_Delay used).
  * @param  hi2c: Pointer to I2C handle (e.g. &hi2c1)
  * @return DHT20_OK on success, or error status
  */
DHT20_Status_t DHT20_Init(I2C_HandleTypeDef *hi2c);

/**
  * @brief  Send 3-byte measurement trigger (0xAC, 0x33, 0x00) without blocking.
  * @return DHT20_OK on success, or error status
  */
DHT20_Status_t DHT20_TriggerMeasurement(void);

/**
  * @brief  Read 7-byte frame, verify CRC-8, and decode 20-bit RH & Temperature.
  *         Must be called >= 80ms after DHT20_TriggerMeasurement().
  * @param  temperature: Optional pointer to receive temperature (C), or NULL
  * @param  humidity: Optional pointer to receive humidity (%RH), or NULL
  * @return DHT20_OK on success, or error status
  */
DHT20_Status_t DHT20_ReadData(float *out_temp, float *out_hum);

/**
  * @brief  Standalone synchronous read (for pre-scheduler hardware check only).
  *         Uses CPU cycle wait without HAL_Delay.
  */
DHT20_Status_t DHT20_Read(float *out_temp, float *out_hum);

/**
  * @brief  Periodic Scheduler task (run every 2s - 5s, e.g. 250 ticks = 2.5s).
  *         Triggers measurement and schedules a One-shot task (90ms) to read
  *         the 7-byte result completely non-blockingly.
  */
void dht20_read(void);

/**
  * @brief  Get pointer to latest cached DHT20 measurement structure.
  */
const DHT20_Data_t* DHT20_GetLatestData(void);

#ifdef __cplusplus
}
#endif

#endif /* __DHT20_H */
