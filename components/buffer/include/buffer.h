/*-------------------------------------------------------------------------
buffer.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef BUFFER_H
#define BUFFER_H

#include <string.h>
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <input.h>
#include <output.h>

// Constants
#define MAX_PIXEL_COUNT 5000   // The maximum total number of pixels
#define PIXEL_SIZE 3	// The number of bytes per pixel
#define INCLUDE_vTaskSuspend 1  // Allow freertos to suspend tasks indefinately

// Colors (RGB)
static const uint8_t RED[PIXEL_SIZE]= {0x20, 0x00, 0x00};
static const uint8_t ORANGE[PIXEL_SIZE]= {0x20, 0x10, 0x00};
static const uint8_t YELLOW[PIXEL_SIZE]= {0x20, 0x20, 0x00};
static const uint8_t GREEN[PIXEL_SIZE]= {0x00, 0x20, 0x00};
static const uint8_t CYAN[PIXEL_SIZE]= {0x00, 0x20, 0x20};
static const uint8_t BLUE[PIXEL_SIZE]= {0x00, 0x00, 0x20};
static const uint8_t PURPLE[PIXEL_SIZE]= {0x20, 0x00, 0x20};
static const uint8_t BLACK[PIXEL_SIZE]= {0x00, 0x00, 0x00};
static const uint8_t WHITE[PIXEL_SIZE]= {0x20, 0x20, 0x20};

// Pixel data storage.
static const uint16_t MAX_BUFFER_LENGTH = MAX_PIXEL_COUNT * PIXEL_SIZE;
extern uint16_t bufferLength;
extern uint8_t bufferData[MAX_PIXEL_COUNT * PIXEL_SIZE];

// Refresh semaphore
extern SemaphoreHandle_t refresh_sem;     // Waits for data

// Initialize the buffer
void buffer_start();

// Clear all pixels
void buffer_clearAll();

// Set all pixels to a specific value
void buffer_setColor(const uint8_t* color);

// Set a repeating array
void buffer_setRepeat(const uint8_t* data, const uint16_t dataLength);

// Set outputs associated with the input states for update
void buffer_setOutputsForUpdate(const input_t* input);

#endif