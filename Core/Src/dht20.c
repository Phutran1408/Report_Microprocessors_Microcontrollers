/**
  ******************************************************************************
  * @file           : Src/dht20.c
  * @brief          : Non-Blocking DHT20 Sensor Driver (Step 5 - Ngan's Task)
  *                   Zero HAL_Delay, CRC-8 verified, Aosong reg-reset compliant,
  *                   and integrated with O(1) Scheduler One-shot conversion read.
  ******************************************************************************
  */

#include "dht20.h"
#include "i2c_scan.h"
#include "scheduler.h"
#include "global.h"
#include <stdio.h>

static I2C_HandleTypeDef *p_dht20_i2c = NULL;
static DHT20_Data_t dht20_cached_data = {
    .temperature = 0.0f,
    .humidity = 0.0f,
    .raw_temperature = 0U,
    .raw_humidity = 0U,
    .is_valid = 0U,
    .last_status = DHT20_ERR_INIT,
    .sample_count = 0U
};
static uint8_t dht20_initialized = 0U;
static uint8_t dht20_retry_busy_count = 0U;

/* Busy-wait helper scaled by SystemCoreClock (used ONLY during boot init, NO HAL_Delay) */
static void dht20_delay_ms_boot(uint32_t ms)
{
    uint32_t loops_per_ms = (SystemCoreClock / 5000U) + 1U;
    while (ms-- > 0U)
    {
        for (volatile uint32_t i = 0U; i < loops_per_ms; i++)
        {
            __NOP();
        }
    }
}

/* CRC-8 calculation: polynomial 0x31 (x^8 + x^5 + x^4 + 1), init 0xFF */
static uint8_t DHT20_CalcCRC(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0U; i < len; i++)
    {
        crc ^= data[i];
        for (uint8_t j = 0U; j < 8U; j++)
        {
            if ((crc & 0x80U) != 0U)
            {
                crc = (uint8_t)((crc << 1) ^ 0x31U);
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/* Official Aosong DHT20 Section 7.4 calibration register reset sequence */
static void DHT20_ResetRegister(uint8_t reg_addr)
{
    uint8_t cmd_clear[3] = { reg_addr, 0x00U, 0x00U };
    uint8_t rx_regs[3] = { 0U, 0U, 0U };

    if (HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, cmd_clear, 3U, 25U) != HAL_OK)
    {
        return;
    }
    dht20_delay_ms_boot(5U);

    if (HAL_I2C_Master_Receive(p_dht20_i2c, DHT20_I2C_ADDR_HAL, rx_regs, 3U, 25U) != HAL_OK)
    {
        return;
    }
    dht20_delay_ms_boot(10U);

    uint8_t cmd_restore[3] = { (uint8_t)(0xB0U | reg_addr), rx_regs[1], rx_regs[2] };
    (void)HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, cmd_restore, 3U, 25U);
    dht20_delay_ms_boot(5U);
}

static DHT20_Status_t DHT20_ReadStatusByte(uint8_t *status_out)
{
    uint8_t cmd = 0x71U;
    if (HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, &cmd, 1U, 25U) != HAL_OK)
    {
        return DHT20_ERR_I2C;
    }
    if (HAL_I2C_Master_Receive(p_dht20_i2c, DHT20_I2C_ADDR_HAL, status_out, 1U, 25U) != HAL_OK)
    {
        return DHT20_ERR_I2C;
    }
    return DHT20_OK;
}

DHT20_Status_t DHT20_Init(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == NULL)
    {
        dht20_cached_data.last_status = DHT20_ERR_I2C;
        return DHT20_ERR_I2C;
    }
    p_dht20_i2c = hi2c;
    dht20_initialized = 0U;

    /* DHT20 requires >= 100ms after VDD reaches 3.3V */
    dht20_delay_ms_boot(110U);

    if (HAL_I2C_IsDeviceReady(p_dht20_i2c, DHT20_I2C_ADDR_HAL, 3U, 25U) != HAL_OK)
    {
        /* Attempt one automatic bus recovery in case I2C1 BUSY was latched */
        I2C_Bus_Recover(p_dht20_i2c);
        if (HAL_I2C_IsDeviceReady(p_dht20_i2c, DHT20_I2C_ADDR_HAL, 3U, 25U) != HAL_OK)
        {
            dht20_cached_data.last_status = DHT20_ERR_NOT_FOUND;
            return DHT20_ERR_NOT_FOUND;
        }
    }

    uint8_t status = 0U;
    if (DHT20_ReadStatusByte(&status) != DHT20_OK)
    {
        dht20_cached_data.last_status = DHT20_ERR_I2C;
        return DHT20_ERR_I2C;
    }

    /* Datasheet Section 7.4: check status & 0x18 == 0x18; otherwise reset 0x1B, 0x1C, 0x1E */
    if ((status & 0x18U) != 0x18U)
    {
        DHT20_ResetRegister(0x1BU);
        DHT20_ResetRegister(0x1CU);
        DHT20_ResetRegister(0x1EU);
        dht20_delay_ms_boot(10U);
    }

    dht20_initialized = 1U;
    dht20_cached_data.last_status = DHT20_OK;
    return DHT20_OK;
}

DHT20_Status_t DHT20_TriggerMeasurement(void)
{
    if (p_dht20_i2c == NULL)
    {
        dht20_cached_data.last_status = DHT20_ERR_I2C;
        return DHT20_ERR_I2C;
    }

    /* Trigger measurement command: 0xAC, 0x33, 0x00 */
    uint8_t trigger_cmd[3] = { 0xACU, 0x33U, 0x00U };
    if (HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, trigger_cmd, 3U, 25U) != HAL_OK)
    {
        I2C_Bus_Recover(p_dht20_i2c);
        if (HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, trigger_cmd, 3U, 25U) != HAL_OK)
        {
            dht20_cached_data.last_status = DHT20_ERR_I2C;
            return DHT20_ERR_I2C;
        }
    }

    dht20_initialized = 1U;
    dht20_cached_data.last_status = DHT20_OK;
    return DHT20_OK;
}

DHT20_Status_t DHT20_ReadData(float *out_temp, float *out_hum)
{
    if (p_dht20_i2c == NULL)
    {
        dht20_cached_data.last_status = DHT20_ERR_I2C;
        return DHT20_ERR_I2C;
    }

    uint8_t rx_buf[7] = { 0U };

    /* Read 7 bytes: [0]=Status, [1..5]=20b RH + 20b Temp, [6]=CRC8 */
    if (HAL_I2C_Master_Receive(p_dht20_i2c, DHT20_I2C_ADDR_HAL, rx_buf, 7U, 25U) != HAL_OK)
    {
        I2C_Bus_Recover(p_dht20_i2c);
        dht20_cached_data.last_status = DHT20_ERR_I2C;
        return DHT20_ERR_I2C;
    }

    /* Bit 7 of status byte: 1 = sensor still busy converting, 0 = measurement ready */
    if ((rx_buf[0] & 0x80U) != 0U)
    {
        dht20_cached_data.last_status = DHT20_ERR_BUSY;
        return DHT20_ERR_BUSY;
    }

    /* Validate CRC-8 over bytes 0..5 against byte 6 */
    if (DHT20_CalcCRC(rx_buf, 6U) != rx_buf[6])
    {
        dht20_cached_data.last_status = DHT20_ERR_CRC;
        return DHT20_ERR_CRC;
    }

    /*
     * 20-bit Raw Humidity & Temperature Decoding (Section 4.2.B):
     * S_RH = (byte[1] << 12) | (byte[2] << 4) | (byte[3] >> 4)
     * Humidity (%RH)  = (S_RH / 2^20) * 100.0f
     * S_T  = ((byte[3] & 0x0F) << 16) | (byte[4] << 8) | byte[5]
     * Temperature (C) = (S_T / 2^20) * 200.0f - 50.0f
     */
    uint32_t raw_hum = ((uint32_t)rx_buf[1] << 12) |
                       ((uint32_t)rx_buf[2] << 4)  |
                       ((uint32_t)rx_buf[3] >> 4);
    float hum = ((float)raw_hum / 1048576.0f) * 100.0f;

    uint32_t raw_temp = (((uint32_t)rx_buf[3] & 0x0FU) << 16) |
                        ((uint32_t)rx_buf[4] << 8)            |
                        (uint32_t)rx_buf[5];
    float temp = ((float)raw_temp / 1048576.0f) * 200.0f - 50.0f;

    /* Clamp physical bounds for display sanity */
    if (hum < 0.0f) hum = 0.0f;
    if (hum > 100.0f) hum = 100.0f;

    dht20_cached_data.raw_humidity = raw_hum;
    dht20_cached_data.raw_temperature = raw_temp;
    dht20_cached_data.humidity = hum;
    dht20_cached_data.temperature = temp;
    dht20_cached_data.is_valid = 1U;
    dht20_cached_data.last_status = DHT20_OK;
    dht20_cached_data.sample_count++;

    /* Mirror to global variables for STM32CubeIDE Live Expressions */
    temperature = temp;
    humidity    = hum;

    if (out_temp != NULL)
    {
        *out_temp = temp;
    }
    if (out_hum != NULL)
    {
        *out_hum = hum;
    }

    return DHT20_OK;
}

DHT20_Status_t DHT20_Read(float *out_temp, float *out_hum)
{
    DHT20_Status_t status = DHT20_TriggerMeasurement();
    if (status != DHT20_OK)
    {
        return status;
    }

    dht20_delay_ms_boot(85U);
    return DHT20_ReadData(out_temp, out_hum);
}

/* One-shot callback executed by O(1) Scheduler 90ms after DHT20_TriggerMeasurement */
static void dht20_collect_oneshot(void)
{
    DHT20_Status_t st = DHT20_ReadData(NULL, NULL);
    if (st == DHT20_OK)
    {
        int32_t tx10 = (dht20_cached_data.temperature >= 0.0f)
                     ? (int32_t)(dht20_cached_data.temperature * 10.0f + 0.5f)
                     : (int32_t)(dht20_cached_data.temperature * 10.0f - 0.5f);
        uint32_t hx10 = (uint32_t)(dht20_cached_data.humidity * 10.0f + 0.5f);
        int32_t t_abs = (tx10 < 0) ? -tx10 : tx10;
        printf("[DHT20] Temp: %s%ld.%ld C | Hum: %lu.%lu %%RH (Sample #%lu)\r\n",
               (tx10 < 0) ? "-" : "",
               (long)(t_abs / 10),
               (long)(t_abs % 10),
               (unsigned long)(hx10 / 10U),
               (unsigned long)(hx10 % 10U),
               (unsigned long)dht20_cached_data.sample_count);
    }
    else if (st == DHT20_ERR_BUSY && dht20_retry_busy_count < 2U)
    {
        dht20_retry_busy_count++;
        /* Schedule one short One-shot retry after 20ms (2 ticks) */
        (void)SCH_Add_Task(dht20_collect_oneshot, 2U, 0U);
    }
}

void dht20_read(void)
{
    if (p_dht20_i2c == NULL)
    {
        return;
    }

    /* If sensor was disconnected at boot and plugged in later, check non-blockingly */
    if (!dht20_initialized)
    {
        uint8_t status = 0U;
        if (DHT20_ReadStatusByte(&status) == DHT20_OK)
        {
            dht20_initialized = 1U;
        }
    }

    dht20_retry_busy_count = 0U;
    if (DHT20_TriggerMeasurement() == DHT20_OK)
    {
        /* Schedule One-shot task (Period = 0) to collect 7-byte result after 90ms */
        (void)SCH_Add_Task(dht20_collect_oneshot, DHT20_CONV_DELAY_TICKS, 0U);
    }
}

const DHT20_Data_t* DHT20_GetLatestData(void)
{
    return &dht20_cached_data;
}
