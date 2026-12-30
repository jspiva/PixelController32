/*-------------------------------------------------------------------------
http.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef HTTP_H
#define HTTP_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include <sys/param.h>
#include "esp_netif.h"
#include "esp_eth.h"
#include "esp_vfs.h"
#include "esp_spiffs.h"
#include "esp_chip_info.h"
#include "nvs_flash.h"
#include "nvs.h"
#include <fcntl.h>

#include "esp_http_server.h"
#include "cJSON.h"

#include <refresh.h>

#define FILE_PATH_MAX (ESP_VFS_PATH_MAX + 128)
#define SCRATCH_BUFSIZE (10240)

typedef struct rest_server_context {
    char base_path[ESP_VFS_PATH_MAX + 1];
    char scratch[SCRATCH_BUFSIZE];
} rest_server_context_t;

void http_start(void);
void http_run(void);
void http_stop(void);

#endif