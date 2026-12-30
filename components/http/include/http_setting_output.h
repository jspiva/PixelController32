/*-------------------------------------------------------------------------
http_setting_output.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef HTTP_SETTING_OUTPUT_H
#define HTTP_SETTING_OUTPUT_H

#include "http_setting_output.h"
#include "http_setting.h"
#include <string.h>
#include "esp_http_server.h"
#include "esp_log.h"

esp_err_t http_setting_output_handler(httpd_req_t *req);
esp_err_t http_setting_output_get_handler(httpd_req_t *req);
esp_err_t http_setting_output_put_handler(httpd_req_t *req);

#endif