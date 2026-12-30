/*-------------------------------------------------------------------------
output.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef OUTPUT_H
#define OUTPUT_H

#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

// Constants
#define MAX_MUX_COUNT 6 // The maximum number of multiplexors (board handles 8, but chip can only handle 6)
#define MAX_CHANNEL_COUNT 4 // The maximum number of channels

typedef enum  { OUTPUT_REFRESH, OUTPUT_UPDATE, OUTPUT_DISPLAY } OutputState;

typedef struct {
    OutputState state;
	uint16_t lastSequence;
    char name[64];     // The name of the output.
    bool enable;        // Is the output in use.
    uint16_t offset;    // The location in the buffer to store the first data byte.
    size_t length;    // The length (number of bytes) of the output
    uint16_t end;    // The location in the buffer of the last data byte.
    uint8_t mux;        // The multiplexor index (0 = 1x,  1 = 2x, 2 = 3x, 3 = 4x, 4 = 5x, 5 = 6x, 6 = 7x, 7 = 8x)
    uint8_t channel;    // The channel index (0 = x0, 1 = x1, 2 = x2, 3 = x3)
    uint8_t *pointer;   // Pointer to the buffer location of the data.
} output_t;

// Multiplexor count
extern uint8_t output_muxCount;

// Channel count
extern uint8_t output_channelCount;

// The outputs
extern uint8_t outputsLength;
extern output_t outputs[MAX_MUX_COUNT * MAX_CHANNEL_COUNT];

// Lookup output by mux/channel
extern output_t *outputLookup[MAX_MUX_COUNT][MAX_CHANNEL_COUNT];

// Initialize the outputs
void output_start();

#endif