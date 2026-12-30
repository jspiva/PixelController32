/*-------------------------------------------------------------------------
http_setting_ethernet.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <http_setting_ethernet.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "http_setting_ethernet";

// Get the path segments after the /ethernet path.
static const char *http_setting_ethernet_path(const httpd_req_t *req)
{
    const char *path = strstr(req->uri, "/ethernet");
    return path == NULL ? NULL : path + strlen("/ethernet");
}

// Handle requests for the ethernet settings namespace
esp_err_t http_setting_ethernet_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "Request received...");

    // Determine if we have route beyond the wifi path
    const char *path = http_setting_ethernet_path(req);

    // If includes individual settings handle those, if the request is at the wifi root, then handle those.
    if (path == NULL || *path == '\0') {
        if (req->method == HTTP_GET) {
            return http_setting_ethernet_get_handler(req);
        }
        if (req->method == HTTP_PUT) {
            return http_setting_ethernet_put_handler(req);
        }
    } else {
        // Handle getting/setting individual settings here.  For now, just return method not allowed.
        return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
    }

    return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
}

// Handle GET requests for the ethernet settings namespace
esp_err_t http_setting_ethernet_get_handler(httpd_req_t *req)
{
    // Open nvs for reading
    //nvs_handle_t nvs_handle;
    //esp_err_t err = nvs_open("ethernet", NVS_READONLY, &nvs_handle);
    //if (err != ESP_OK) {
    //    ESP_LOGE(TAG, "Failed to open ethernet settings: %s", esp_err_to_name(err));
    //    return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read settings");
    //}

    // Create the JSON object to hold the response
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        //nvs_close(nvs_handle);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }



    //nvs_close(nvs_handle);

    // Serialize the JSON response
    char *response = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (response == NULL) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to serialize ethernet settings");
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    esp_err_t err = httpd_resp_sendstr(req, response);
    free(response);
    return err;
}

// Handle PUT requests for the ethernet settings namespace
esp_err_t http_setting_ethernet_put_handler(httpd_req_t *req)
{
    return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, NULL);
}
