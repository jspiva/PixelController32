/*-------------------------------------------------------------------------
ddpListener.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef DDPLISTENER_H
#define DDPLISTENER_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/netdb.h"

#include <input.h>
#include <buffer.h>
#include "cJSON.h"

/* Error Types */
typedef enum {
    DDP_ERROR_NONE,
    DDP_ERROR_VERSION,
    DDP_ERROR_STORAGE,
    DDP_ERROR_REPLY,
    DDP_ERROR_QUERY,
    DDP_ERROR_CUSTTYPEDEF,
    DDP_ERROR_CUSTRES,
    DDP_ERROR_DATATYPE,
    DDP_ERROR_TYPESIZE,
    DDP_ERROR_SEQUENCE
} ddp_error_t;

/* DDP Packet Structure */
typedef union {
	uint8_t raw[1450];
    struct {
        /* Header */
        uint8_t flags1;
        uint8_t flags2;
        uint8_t type;
        uint8_t id;
        uint32_t offset;
        uint16_t length;

        /* Data */
        uint8_t  data[1440];
    } __attribute__((packed));
} ddp_packet_t;

// Input for ddp 
extern input_t ddpInput;

// Initialize the DDP listener
void ddpListener_start(void *pvParameters);

// Run the listen loop
void ddpListener_run(int socketId);

// Process a valid query packet
void process_query(int socketId, ddp_packet_t *packet, input_t *input, struct sockaddr_in *source_addr);

// Process a valid packet
void process_packet(ddp_packet_t *packet, input_t *input, size_t receivedLength);

#endif