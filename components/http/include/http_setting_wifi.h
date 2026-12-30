/*-------------------------------------------------------------------------
http_setting_wifi.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef HTTP_SETTING_WIFI_H
#define HTTP_SETTING_WIFI_H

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

#include <refresh.h>

esp_err_t http_setting_wifi_handler(httpd_req_t *req);
esp_err_t http_setting_wifi_get_handler(httpd_req_t *req);
esp_err_t http_setting_wifi_put_handler(httpd_req_t *req);

#endif
