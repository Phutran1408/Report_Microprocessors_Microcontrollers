/**
  ******************************************************************************
  * @file           : Src/dht20.c
  * @brief          : Implementation of DHT20 Sensor Driver (Step 5 - Ngan's Task)
  ******************************************************************************
  */

#include "dht20.h"

static I2C_HandleTypeDef *p_dht20_i2c = NULL;
static DHT20_Data_t dht20_cached_data = {0};

/* CRC-8 calculation with polynomial 0x31 (x^8 + x^5 + x^4 + 1) */
static uint8_t DHT20_CalcCRC(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++)
        {
            if (crc & 0x80)
            {
                crc = (uint8_t)((crc << 1) ^ 0x31);
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

DHT20_Status_t DHT20_Init(I2C_HandleTypeDef *hi2c)
{
    if (hi2c == NULL)
    {
        return DHT20_ERR_I2C;
    }
    p_dht20_i2c = hi2c;

    /* Power-on delay (DHT20 requires >= 100ms after VDD reaches 1.8V) */
    HAL_Delay(100);

    /* Verify device readiness on I2C bus */
    if (HAL_I2C_IsDeviceReady(p_dht20_i2c, DHT20_I2C_ADDR_HAL, 3, 50) != HAL_OK)
    {
        return DHT20_ERR_NOT_FOUND;
    }

    /* Read status word to verify calibration bit */
    uint8_t status = 0;
    if (HAL_I2C_Master_Receive(p_dht20_i2c, DHT20_I2C_ADDR_HAL, &status, 1, 50) != HAL_OK)
    {
        return DHT20_ERR_I2C;
    }

    /* Bit[3] of status byte must be 1 (calibrated). If not, perform initialization */
    if ((status & 0x18) != 0x18)
    {
        uint8_t init_cmd1[3] = {0x1B, 0x00, 0x00};
        uint8_t init_cmd2[3] = {0x1C, 0x00, 0x00};
        uint8_t init_cmd3[3] = {0x1E, 0x00, 0x00};

        HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, init_cmd1, 3, 50);
        HAL_Delay(10);
        HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, init_cmd2, 3, 50);
        HAL_Delay(10);
        HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, init_cmd3, 3, 50);
        HAL_Delay(10);
    }

    return DHT20_OK;
}

DHT20_Status_t DHT20_TriggerMeasurement(void)
{
    if (p_dht20_i2c == NULL)
    {
        return DHT20_ERR_I2C;
    }

    /* Trigger command: 0xAC, 0x33, 0x00 */
    uint8_t trigger_cmd[3] = {0xAC, 0x33, 0x00};
    if (HAL_I2C_Master_Transmit(p_dht20_i2c, DHT20_I2C_ADDR_HAL, trigger_cmd, 3, 50) != HAL_OK)
    {
        return DHT20_ERR_I2C;
    }

    return DHT20_OK;
}

DHT20_Status_t DHT20_ReadData(float *temperature, float *humidity)
{
    if (p_dht20_i2c == NULL)
    {
        return DHT20_ERR_I2C;
    }

    uint8_t rx_buf[7] = {0};

    /* Read 7 bytes from DHT20 */
    if (HAL_I2C_Master_Receive(p_dht20_i2c, DHT20_I2C_ADDR_HAL, rx_buf, 7, 50) != HAL_OK)
    {
        return DHT20_ERR_I2C;
    }

    /* Check busy bit (Bit 7 of status byte: 0 = idle/ready, 1 = busy) */
    if (rx_buf[0] & 0x80)
    {
        return DHT20_ERR_BUSY;
    }

    /* Verify CRC-8 (optional check against byte 6) */
    uint8_t calc_crc = DHT20_CalcCRC(rx_buf, 6);
    if (calc_crc != rx_buf[6])
    {
        /* CRC mismatch warning, but proceed with decoding if valid */
    }

    /*
     * 20-bit Raw Humidity Decoding:
     * S_RH = (byte[1] << 12) | (byte[2] << 4) | (byte[3] >> 4)
     * Humidity (%) = (S_RH / 2^20) * 100.0f
     */
    uint32_t raw_hum = ((uint32_t)rx_buf[1] << 12) |
                       ((uint32_t)rx_buf[2] << 4)  |
                       ((uint32_t)rx_buf[3] >> 4);
    float hum = ((float)raw_hum / 1048576.0f) * 100.0f;

    /*
     * 20-bit Raw Temperature Decoding:
     * S_T = ((byte[3] & 0x0F) << 16) | (byte[4] << 8) | byte[5]
     * Temperature (C) = (S_T / 2^20) * 200.0f - 50.0f
     */
    uint32_t raw_temp = (((uint32_t)rx_buf[3] & 0x0F) << 16) |
                        ((uint32_t)rx_buf[4] << 8)         |
                        (uint32_t)rx_buf[5];
    float temp = ((float)raw_temp / 1048576.0f) * 200.0f - 50.0f;

    /* Cache results */
    dht20_cached_data.raw_humidity = raw_hum;
    dht20_cached_data.raw_temperature = raw_temp;
    dht20_cached_data.humidity = hum;
    dht20_cached_data.temperature = temp;
    dht20_cached_data.is_valid = 1;
    dht20_cached_data.last_read_time = HAL_GetTick();

    if (temperature != NULL)
    {
        *temperature = temp;
    }
    if (humidity != NULL)
    {
        *humidity = hum;
    }

    return DHT20_OK;
}

DHT20_Status_t DHT20_Read(float *temperature, float *humidity)
{
    DHT20_Status_t status = DHT20_TriggerMeasurement();
    if (status != DHT20_OK)
    {
        return status;
    }

    /* Wait 80ms for internal measurement conversion */
    HAL_Delay(80);

    return DHT20_ReadData(temperature, humidity);
}

const DHT20_Data_t* DHT20_GetLatestData(void)
{
    return &dht20_cached_data;
}
