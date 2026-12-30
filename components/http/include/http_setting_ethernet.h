/*-------------------------------------------------------------------------
http_setting_ethernet.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef HTTP_SETTING_ETHERNET_H
#define HTTP_SETTING_ETHERNET_H

#include "http_setting.h"
#include "http_setting.h"
#include <string.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "cJSON.h"

esp_err_t http_setting_ethernet_handler(httpd_req_t *req);
esp_err_t http_setting_ethernet_get_handler(httpd_req_t *req);
esp_err_t http_setting_ethernet_put_handler(httpd_req_t *req);

#endif
