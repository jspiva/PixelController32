/*-------------------------------------------------------------------------
input.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef INPUT_H
#define INPUT_H

#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

#include <output.h>

// Constants
#define MAX_INPUT_COUNT 33 // The maximum number of inputs

typedef enum { INPUT_NA, INPUT_DDP, INPUT_E131 } InputListener;

typedef struct {
    InputListener listener;
    uint8_t packetSequence;  // The packet sequence index
    uint16_t offset;    // The location in the buffer to store the first data byte.
    uint16_t length;    // The length (number of bytes) of the input
    uint16_t end;    // The location in the buffer of the last data byte.
    uint16_t listenerId;  // The universe for E1.31, the source/destination Id for DDP.
    uint8_t *pointer;   // Pointer to the buffer location of the data.
    output_t *outputs[MAX_MUX_COUNT * MAX_CHANNEL_COUNT];
    uint8_t outputsLength;
} input_t;

// The inputs
extern uint8_t inputsLength;
extern input_t inputs[MAX_INPUT_COUNT];

// Initialize the inputs
void input_start();

#endif