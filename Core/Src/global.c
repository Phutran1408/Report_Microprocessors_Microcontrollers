/**
  ******************************************************************************
  * @file           : Src/global.c
  * @brief          : Shared system state and smart 2-line LCD status display
  *                   (Row 0: Mode & Countdown | Row 1: DHT20 Environment)
  ******************************************************************************
  */

#include "global.h"
#include "lcd.h"
#include "dht20.h"
#include <stdio.h>
#include <string.h>

int status = AUTO_INIT;
SystemMode_t g_system_mode = MODE_AUTO;

uint8_t g_time_red   = TIME_DEFAULT_RED;
uint8_t g_time_green = TIME_DEFAULT_GREEN;
uint8_t g_time_amber = TIME_DEFAULT_AMBER;

uint8_t g_road1_color = RED;
uint8_t g_road2_color = GREEN;
uint8_t g_road1_countdown = TIME_DEFAULT_RED;
uint8_t g_road2_countdown = TIME_DEFAULT_GREEN;

uint8_t g_auto_reset_req = 1U;

/* Global variables for STM32CubeIDE Live Expressions */
volatile float temperature = 0.0f;
volatile float humidity    = 0.0f;
I2C_ScanResult_t g_i2c_scan = {0};

static char prev_row0[17] = "";
static char prev_row1[17] = "";

static char color_to_char(uint8_t color)
{
    switch (color)
    {
        case RED:   return 'R';
        case GREEN: return 'G';
        case AMBER: return 'Y';
        default:    return '-';
    }
}

void global_init(void)
{
    status        = AUTO_INIT;
    g_system_mode = MODE_AUTO;
    g_time_red    = TIME_DEFAULT_RED;
    g_time_green  = TIME_DEFAULT_GREEN;
    g_time_amber  = TIME_DEFAULT_AMBER;

    g_road1_color = RED;
    g_road2_color = GREEN;
    g_road1_countdown = g_time_red;
    g_road2_countdown = g_time_green;
    g_auto_reset_req  = 1U;

    prev_row0[0] = '\0';
    prev_row1[0] = '\0';
}

void lcd_display_update_task(void)
{
    /* In Tuning mode, fsm_tuning owns both LCD rows */
    if (status >= TUNING_INIT || g_system_mode == MODE_TUNING)
    {
        prev_row0[0] = '\0';
        prev_row1[0] = '\0';
        return;
    }

    if (!lcd_is_connected())
    {
        return;
    }

    char line0[17];
    char line1[17];

    /* Row 0 (16 chars): AUTO countdowns OR MANUAL active road colors */
    if (g_system_mode == MODE_MANUAL || (status >= MAN_INIT && status <= MAN_AMBER1_RED2))
    {
        (void)snprintf(line0, sizeof(line0), "MANU [R1:%c R2:%c]",
                       color_to_char(g_road1_color),
                       color_to_char(g_road2_color));
    }
    else
    {
        (void)snprintf(line0, sizeof(line0), "AUTO %c1:%02u %c2:%02u",
                       color_to_char(g_road1_color),
                       (unsigned int)(g_road1_countdown % 100U),
                       color_to_char(g_road2_color),
                       (unsigned int)(g_road2_countdown % 100U));
    }

    /* Row 1 (16 chars): DHT20 Temperature & Humidity */
    const DHT20_Data_t *env = DHT20_GetLatestData();
    if (env != NULL && env->is_valid)
    {
        int32_t temp_x10 = (env->temperature >= 0.0f)
                         ? (int32_t)(env->temperature * 10.0f + 0.5f)
                         : (int32_t)(env->temperature * 10.0f - 0.5f);
        uint32_t hum_x10 = (uint32_t)(env->humidity * 10.0f + 0.5f);
        if (hum_x10 > 1000U) hum_x10 = 1000U;

        uint32_t abs_tx10 = (uint32_t)((temp_x10 < 0) ? -temp_x10 : temp_x10);
        uint32_t t_int = abs_tx10 / 10U;
        uint32_t t_dec = abs_tx10 % 10U;
        uint32_t h_int = hum_x10 / 10U;
        uint32_t h_dec = hum_x10 % 10U;

        if (temp_x10 < 0)
        {
            (void)snprintf(line1, sizeof(line1), "T:-%02lu.%01luC H:%02lu.%01lu%%",
                           (unsigned long)(t_int % 100U),
                           (unsigned long)t_dec,
                           (unsigned long)(h_int % 100U),
                           (unsigned long)h_dec);
        }
        else if (h_int >= 100U)
        {
            (void)snprintf(line1, sizeof(line1), "T:%02lu.%01luC H:100.0%%",
                           (unsigned long)(t_int % 100U),
                           (unsigned long)t_dec);
        }
        else
        {
            (void)snprintf(line1, sizeof(line1), "T:%02lu.%01luC  H:%02lu.%01lu%%",
                           (unsigned long)(t_int % 100U),
                           (unsigned long)t_dec,
                           (unsigned long)h_int,
                           (unsigned long)h_dec);
        }
    }
    else if (env != NULL && env->last_status == DHT20_ERR_NOT_FOUND)
    {
        (void)snprintf(line1, sizeof(line1), "DHT20: NO SENSOR");
    }
    else
    {
        (void)snprintf(line1, sizeof(line1), "DHT20: READING..");
    }

    if (strncmp(line0, prev_row0, 16U) != 0)
    {
        lcd_print_line(0U, line0);
        (void)strncpy(prev_row0, line0, 16U);
        prev_row0[16] = '\0';
    }
    if (strncmp(line1, prev_row1, 16U) != 0)
    {
        lcd_print_line(1U, line1);
        (void)strncpy(prev_row1, line1, 16U);
        prev_row1[16] = '\0';
    }
}
