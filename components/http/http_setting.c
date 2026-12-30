/*-------------------------------------------------------------------------
http_setting.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <http_setting.h>

static const char *TAG = "http_setting";

// Get the path segments after the /setting path.
static const char *http_setting_path(const httpd_req_t *req)
{
    const char *setting_path = strstr(req->uri, "/setting");
    return setting_path == NULL ? NULL : setting_path + strlen("/setting");
}

// Handle HTTP requests for settings
esp_err_t http_setting_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG,"Request received...");

    // Don't allow access to the settings if a refresh is in progress
    if (xSemaphoreTake(refreshing_sem, 0) == pdFALSE) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, "503 Service Unavailable", HTTPD_RESP_USE_STRLEN);
    }
    xSemaphoreGive(refreshing_sem);

    const char *path = http_setting_path(req);

    if (path == NULL || *path == '\0') {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing settings path");
    }

    if (strncmp(path, "/input", strlen("/input")) == 0 && (path[6] == '\0' || path[6] == '/')) {
        return http_setting_input_handler(req);
    }

    if (strncmp(path, "/output", strlen("/output")) == 0 && (path[7] == '\0' || path[7] == '/')) {
        return http_setting_output_handler(req);
    }

    if (strncmp(path, "/buffer", strlen("/buffer")) == 0 && (path[7] == '\0' || path[7] == '/')) {
        return http_setting_buffer_handler(req);
    }

    if (strncmp(path, "/ethernet", strlen("/ethernet")) == 0 && (path[9] == '\0' || path[9] == '/')) {
        return http_setting_ethernet_handler(req);
    }

    if (strncmp(path, "/wifi", strlen("/wifi")) == 0 && (path[5] == '\0' || path[5] == '/')) {
        return http_setting_wifi_handler(req);
    }

    if (req->method == HTTP_GET) {
        return http_setting_get_handler(req);
    }

    if (req->method == HTTP_PUT) {
        return http_setting_put_handler(req);
    }

    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, NULL);
}


// Handle HTTP GET requests for settings
esp_err_t http_setting_get_handler(httpd_req_t *req)
{
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, NULL);
}

// Handle HTTP PUT requests for settings
esp_err_t http_setting_put_handler(httpd_req_t *req)
{
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, NULL);
}