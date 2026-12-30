/*-------------------------------------------------------------------------
e1.31Listener.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef E1_31LISTENER_H
#define E1_31LISTENER_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/netdb.h"

#include <input.h>
#include <buffer.h>

/* Status structure */
typedef struct {
    uint32_t    num_packets;
    uint32_t    sequence_errors;
    uint32_t    packet_errors;
} e131_stats_t;

/* Error Types */
typedef enum {
    E131_ERROR_NONE,
    E131_ERROR_ACN_ID,
    E131_ERROR_PACKET_SIZE,
    E131_ERROR_VECTOR_ROOT,
    E131_ERROR_VECTOR_FRAME,
    E131_ERROR_VECTOR_DMP,
    E131_ERROR_SEQUENCE
} e131_error_t;

/* E1.31 Packet Structure */
typedef union {
	uint8_t raw[638];
    struct {
        /* Root Layer */
        uint16_t preamble_size;
        uint16_t postamble_size;
        uint8_t  acn_id[12];
        uint16_t root_flength;
        uint32_t root_vector;
        uint8_t  cid[16];

        /* Frame Layer */
        uint16_t frame_flength;
        uint32_t frame_vector;
        uint8_t  source_name[64];
        uint8_t  priority;
        uint16_t reserved;
        uint8_t  sequence_number;
        uint8_t  options;
        uint16_t universe;

        /* DMP Layer */
        uint16_t dmp_flength;
        uint8_t  dmp_vector;
        uint8_t  type;
        uint16_t first_address;
        uint16_t address_increment;
        uint16_t length;
        uint8_t start_code;
        uint8_t  data[512];
    } __attribute__((packed));
} e131_packet_t;

// Initialize the E1.31 listener
void e131Listener_start(void *pvParameters);

// Run the listen loop
void e131Listener_run(int socketId);

#endif