/*-------------------------------------------------------------------------
http_setting.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef HTTP_SETTING_H
#define HTTP_SETTING_H

#include "http_setting.h"
#include "http_setting_input.h"
#include "http_setting_output.h"
#include "http_setting_buffer.h"
#include "http_setting_ethernet.h"
#include "http_setting_wifi.h"
#include <string.h>
#include "esp_http_server.h"
#include "esp_log.h"

esp_err_t http_setting_handler(httpd_req_t *req);
esp_err_t http_setting_get_handler(httpd_req_t *req);
esp_err_t http_setting_put_handler(httpd_req_t *req);

#endif