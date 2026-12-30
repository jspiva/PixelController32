/*-------------------------------------------------------------------------
http_setting_wifi.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <http_setting_wifi.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "http_setting_wifi";

// Get the path segments after the /wifi path.
static const char *http_setting_wifi_path(const httpd_req_t *req)
{
    const char *path = strstr(req->uri, "/wifi");
    return path == NULL ? NULL : path + strlen("/wifi");
}

// Handle requests for the wifi settings namespace
esp_err_t http_setting_wifi_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "Request received...");

    // Determine if we have route beyond the wifi path
    const char *path = http_setting_wifi_path(req);

    // If includes individual settings handle those, if the request is at the wifi root, then handle those.
    if (path == NULL || *path == '\0') {
        if (req->method == HTTP_GET) {
            return http_setting_wifi_get_handler(req);
        }
        if (req->method == HTTP_PUT) {
            return http_setting_wifi_put_handler(req);
        }
    } else {
        // Handle getting/setting individual settings here.  For now, just return method not allowed.
        return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
    }

    return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
}

// Handle GET requests for the wifi settings namespace
esp_err_t http_setting_wifi_get_handler(httpd_req_t *req)
{
    // Open nvs for reading
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("wifi", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open wifi settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read settings");
    }

    // Create the JSON object to hold the response
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        nvs_close(nvs_handle);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }

    // Read the wifi settings from the NVS and add them to the JSON object
    char ssid[64] = {0};
    size_t ssid_len = sizeof(ssid);
    if (nvs_get_str(nvs_handle, "ssid", ssid, &ssid_len) == ESP_OK) {
        cJSON_AddStringToObject(root, "ssid", ssid);
    }

    //char password[128] = {0};
    //size_t password_len = sizeof(password);
    //if (nvs_get_str(nvs_handle, "password", password, &password_len) == ESP_OK) {
    //    cJSON_AddStringToObject(root, "password", password);
    //}

    nvs_close(nvs_handle);

    // Serialize the JSON response
    char *response = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (response == NULL) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to serialize wifi settings");
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    err = httpd_resp_sendstr(req, response);
    free(response);
    return err;
}

// Handle PUT requests for the wifi settings namespace
esp_err_t http_setting_wifi_put_handler(httpd_req_t *req)
{
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, NULL);
}
