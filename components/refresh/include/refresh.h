/*-------------------------------------------------------------------------
refresh.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef REFRESH_H
#define REFRESH_H

//#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "lwip/err.h"
#include "lwip/sys.h"

#include <buffer.h>
#include <output.h>
#include <encoder.h>

extern void spi_flash_op_lock(void);
extern void spi_flash_op_unlock(void);

// Constants
#define LATCH_TIME 50 // in microseconds
#define REFRESH_RATE 10000000 // 10MHz resolution, 1 tick = 0.1us (led strip needs a high resolution)
#define STARTUP_CLEAR_PIXELS 1000 // Conservative clear length used at power-up when physical output length is not trusted
#define STARTUP_CLEAR_BYTES (STARTUP_CLEAR_PIXELS * PIXEL_SIZE)
#define MUX_STALE_REFRESH_CYCLES 5 // Re-send a mux if it has not been refreshed in this many refresh passes

extern rmt_channel_handle_t CHANNELS[MAX_CHANNEL_COUNT];
extern rmt_encoder_handle_t ENCODERS[MAX_CHANNEL_COUNT];
static const gpio_num_t CHANNEL_PINS[MAX_CHANNEL_COUNT] = {GPIO_NUM_16, GPIO_NUM_17, GPIO_NUM_18, GPIO_NUM_19};
static const gpio_num_t MUX_PINS[8] = {GPIO_NUM_21, GPIO_NUM_22, GPIO_NUM_23, GPIO_NUM_25, GPIO_NUM_26, GPIO_NUM_27, GPIO_NUM_32, GPIO_NUM_33};

// Refreshing semaphore (Taken when a refresh is processing, Given back at the end of a refresh)
extern SemaphoreHandle_t refreshing_sem;

// Initialize the refresh
void refresh_start(void *pvParameters);

// Clear all pixels on enabled muxes/channels, ignores pixel counts, and blacks out 1000.
void refresh_clear();

// Run the refresh loop
void refresh_run();

#endif