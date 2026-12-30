/*-------------------------------------------------------------------------
http_setting_output.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <http_setting_output.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TAG = "http_setting_output";

typedef enum {
    HTTP_SETTING_OUTPUT_U8,
    HTTP_SETTING_OUTPUT_U16,
    HTTP_SETTING_OUTPUT_STRING
} http_setting_output_type_t;

typedef struct {
    const char *nvs_key;
    const char *json_property;
    http_setting_output_type_t type;
} http_setting_output_map_t;

static const http_setting_output_map_t http_setting_output_map[] = {
    { "name", "name", HTTP_SETTING_OUTPUT_STRING },
    { "offset", "offset", HTTP_SETTING_OUTPUT_U16 },
    { "length", "length", HTTP_SETTING_OUTPUT_U16 },
    { "enable", "enable", HTTP_SETTING_OUTPUT_U8 }
};

static const size_t http_setting_output_map_count =
    sizeof(http_setting_output_map) / sizeof(http_setting_output_map[0]);

static cJSON *http_setting_output_object(cJSON *root, uint8_t output_id)
{
    char object_name[4];
    snprintf(object_name, sizeof(object_name), "%u", output_id);

    cJSON *output = cJSON_GetObjectItemCaseSensitive(root, object_name);
    if (output == NULL) {
        output = cJSON_AddObjectToObject(root, object_name);
    }

    return output;
}

// Get the path segments after the /output path.
static const char *http_setting_output_path(const httpd_req_t *req)
{
    const char *path = strstr(req->uri, "/output");
    return path == NULL ? NULL : path + strlen("/output");
}

esp_err_t http_setting_output_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG,"Request received...");

    // Determine if we have route beyond the output path
    const char *path = http_setting_output_path(req);

    // If includes individual settings handle those, if the request is at the output root, then handle those.
    if (path == NULL || *path == '\0'){

        if (req->method == HTTP_GET) {
            return http_setting_output_get_handler(req);
        }
        if (req->method == HTTP_PUT) {
            return http_setting_output_put_handler(req);
        }

    } else {

        // Handle getting/setting individual settings here.  For now, just return method not allowed.
        return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");

    }
    
    return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
}

// Handle GET requests for the output settings namespace
esp_err_t http_setting_output_get_handler(httpd_req_t *req)
{
    // Open nvs for reading
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("output", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open output settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read settings");
    }

    // Create the JSON object to hold the response
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        nvs_close(nvs_handle);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }

    // Read the root properties from the NVS and add them to the JSON object
    const char *root_keys[] = { "muxCount", "channelCount" };
    for (size_t root_index = 0; root_index < sizeof(root_keys) / sizeof(root_keys[0]); ++root_index) {
        uint8_t value;
        if (nvs_get_u8(nvs_handle, root_keys[root_index], &value) == ESP_OK) {
            cJSON_AddNumberToObject(root, root_keys[root_index], value);
        }
    }

    // The GET API returns the output collection under a root "outputs" object.
    cJSON *outputs = cJSON_AddObjectToObject(root, "outputs");
    if (outputs == NULL) {
        nvs_close(nvs_handle);
        cJSON_Delete(root);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }

    uint8_t mux_count = 0;
    uint8_t channel_count = 0;
    nvs_get_u8(nvs_handle, "muxCount", &mux_count);
    nvs_get_u8(nvs_handle, "channelCount", &channel_count);

    // Loop through the muxes
    for (uint8_t mux_index = 0; mux_index < mux_count; ++mux_index) {

        // Loop through the channels
        for (uint8_t channel_index = 0; channel_index < channel_count; ++channel_index) {
            uint8_t output_id = (mux_index * 10) + 10 + channel_index;

            // Create output object for this index
            cJSON *output = http_setting_output_object(outputs, output_id);
            if (output == NULL) { continue;}

            for (size_t setting_index = 0; setting_index < http_setting_output_map_count; ++setting_index) {
                const http_setting_output_map_t *setting = &http_setting_output_map[setting_index];
                char nvs_key[32];

                snprintf(nvs_key, sizeof(nvs_key), "%s%u", setting->nvs_key, output_id);

                if (setting->type == HTTP_SETTING_OUTPUT_U8) {
                    uint8_t value;
                    if (nvs_get_u8(nvs_handle, nvs_key, &value) == ESP_OK) {
                        cJSON_AddNumberToObject(output, setting->json_property, value);
                    }
                } else if (setting->type == HTTP_SETTING_OUTPUT_U16) {
                    uint16_t value;
                    if (nvs_get_u16(nvs_handle, nvs_key, &value) == ESP_OK) {
                        cJSON_AddNumberToObject(output, setting->json_property, value);
                    }
                } else if (setting->type == HTTP_SETTING_OUTPUT_STRING) {
                    size_t value_length = 0;
                    if (nvs_get_str(nvs_handle, nvs_key, NULL, &value_length) == ESP_ERR_NVS_INVALID_LENGTH) {
                        char *value = malloc(value_length);
                        if (value != NULL && nvs_get_str(nvs_handle, nvs_key, value, &value_length) == ESP_OK) {
                            cJSON_AddStringToObject(output, setting->json_property, value);
                        }
                        free(value);
                    }
                }
            }
        }
    }
    nvs_close(nvs_handle);

    char *response = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (response == NULL) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to serialize input settings");
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    err = httpd_resp_sendstr(req, response);
    free(response);
    return err;
}

// Handle PUT requests for the output settings namespace
esp_err_t http_setting_output_put_handler(httpd_req_t *req)
{
    // Validate and parse the incoming JSON request body
    char *request_body = malloc(req->content_len + 1);
    if (request_body == NULL) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }

    // Read the request body into the buffer
    size_t bytes_read = 0;
    while (bytes_read < req->content_len) {
        int result = httpd_req_recv(req, request_body + bytes_read, req->content_len - bytes_read);
        if (result <= 0) {
            free(request_body);
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read request body");
        }
        bytes_read += result;
    }
    request_body[bytes_read] = '\0';

    // Parse the JSON request body.
    const char *parse_end = NULL;
    cJSON *root = cJSON_ParseWithOpts(request_body, &parse_end, 1);
    free(request_body);
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid output settings JSON");
    }

    // Open NVS after the supplied root properties pass validation.
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("output", NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        cJSON_Delete(root);
        ESP_LOGE(TAG, "Failed to open output settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to save output settings");
    }

    // Validate and stage the directly selected input count and supplied input settings.
    int invalid_request = 0;
    int has_update = 0;

    // Retrieve the muxCount, validate and save.
    cJSON *muxCount = cJSON_GetObjectItemCaseSensitive(root, "muxCount"); 
    if (muxCount != NULL) {

        // Validate the inputsLength value
        if ((!cJSON_IsNumber(muxCount) || muxCount->valuedouble != (double)muxCount->valueint || muxCount->valueint < 1 || muxCount->valueint > MAX_INPUT_COUNT)) {
            cJSON_Delete(root);
            nvs_close(nvs_handle);
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid muxCount");
        }

        err = nvs_set_u8(nvs_handle, "muxCount", (uint8_t)muxCount->valueint);
        has_update = err == ESP_OK;
    }

    // Retrieve the channelCount, validate and save.
    cJSON *channelCount = cJSON_GetObjectItemCaseSensitive(root, "channelCount"); 
    if (channelCount != NULL) {

        // Validate the inputsLength value
        if ((!cJSON_IsNumber(channelCount) || channelCount->valuedouble != (double)channelCount->valueint || channelCount->valueint < 1 || channelCount->valueint > MAX_INPUT_COUNT)) {
            cJSON_Delete(root);
            nvs_close(nvs_handle);
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid channelCount");
        }

        err = nvs_set_u8(nvs_handle, "channelCount", (uint8_t)channelCount->valueint);
        has_update = err == ESP_OK;
    }


    // Retrieve the outputs object, validate and loop through its contents.
    cJSON *outputs = cJSON_GetObjectItemCaseSensitive(root, "outputs");
    if (outputs != NULL) {

        // Validate the inputs object
        if (!cJSON_IsObject(outputs)) {
            cJSON_Delete(root);
            nvs_close(nvs_handle);
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid outputs object");
        }

        // Outputs are indexed by key, so iterate their supplied entries and fields.
        for (cJSON *output = outputs == NULL ? NULL : outputs->child; output != NULL && err == ESP_OK && !invalid_request; output = output->next) {

            // Validate the output object and name presence
            if (output->string == NULL || output->string[0] == '\0' || !cJSON_IsObject(output) || output->child == NULL) {
                invalid_request = 1;
                continue;
            }

            // Parse the output ID to extract the mux and channel numbers.
            char *index_end = NULL;
            unsigned long output_id = strtoul(output->string, &index_end, 10);
            unsigned long mux_number = output_id / 10;
            unsigned long channel_number = output_id % 10;
            if (index_end == output->string || *index_end != '\0'
                || mux_number < 1 || mux_number > MAX_MUX_COUNT
                || channel_number >= MAX_CHANNEL_COUNT) {
                invalid_request = 1;
                break;
            }

            // Validate and save the recognized settings for this output.
            for (size_t setting_index = 0; setting_index < http_setting_output_map_count && err == ESP_OK && !invalid_request; ++setting_index) {
                
                // Find the mapping for the current setting based on its JSON property name.
                const http_setting_output_map_t *setting_map = &http_setting_output_map[setting_index];
                cJSON *setting = cJSON_GetObjectItemCaseSensitive(output, setting_map->json_property);
                
                // Ignore unknown settings, they are not part of the recognized mapping.
                if (setting == NULL) {
                    continue;
                }

                // Validate the types.
                if (setting_map->type == HTTP_SETTING_OUTPUT_STRING) {
                    if (!cJSON_IsString(setting) || strlen(setting->valuestring) >= sizeof(((output_t *)0)->name)) {
                        invalid_request = 1;
                        break;
                    }
                } else if (setting_map->type == HTTP_SETTING_OUTPUT_U8) {
                    if (!cJSON_IsNumber(setting) || setting->valueint < 0 || setting->valueint > UINT8_MAX) {
                        invalid_request = 1;
                        break;
                    }
                } else if (setting_map->type == HTTP_SETTING_OUTPUT_U16) {
                    if (!cJSON_IsNumber(setting) || setting->valueint < 0 || setting->valueint > UINT16_MAX) {
                        invalid_request = 1;
                        break;
                    }
                }

                // Create the nvs key for the current setting.
                char nvs_key[32];
                snprintf(nvs_key, sizeof(nvs_key), "%s%lu", setting_map->nvs_key, output_id);

                // Store the value in NVS based on its type.
                if (setting_map->type == HTTP_SETTING_OUTPUT_STRING) {
                    err = nvs_set_str(nvs_handle, nvs_key, setting->valuestring);
                } else if (setting_map->type == HTTP_SETTING_OUTPUT_U8) {
                    err = nvs_set_u8(nvs_handle, nvs_key, (uint8_t)setting->valueint);
                } else {
                    err = nvs_set_u16(nvs_handle, nvs_key, (uint16_t)setting->valueint);
                }
                has_update = err == ESP_OK;
            }
        }
    }

    // NVS changes stay staged until commit, so invalid payloads never persist partial writes.
    if (err == ESP_OK) {
        if (invalid_request || !has_update) {
            nvs_close(nvs_handle);
        } else {
            err = nvs_commit(nvs_handle);
            nvs_close(nvs_handle);
        }
    } else {
        nvs_close(nvs_handle);
    }
    cJSON_Delete(root);

    if (invalid_request) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid output settings JSON");
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save output settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to save output settings");
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, PUT");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    return httpd_resp_sendstr(req, "{\"success\":true}");
}