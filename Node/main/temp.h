#pragma once

#ifndef TEMP_H
#define TEMP_H

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_adc_cal.h"

#define DEFAULT_VREF    1100        // ESP32 Vref mặc định là 1100mV
#define NO_OF_SAMPLES   64          // Số lượng mẫu ADC để lấy trung bình
#define LED_PIN_red GPIO_NUM_21
#define LED_PIN_blu GPIO_NUM_18
#define LED_PIN_white GPIO_NUM_4

void adc_init();
uint32_t get_temperature();

#endif