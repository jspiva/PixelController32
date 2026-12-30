/*-------------------------------------------------------------------------
http_setting_input.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <http_setting_input.h>
#include <stdlib.h>
#include <stdio.h>
#include <input.h>

static const char *TAG = "http_setting_input";

typedef enum {
    HTTP_SETTING_INPUT_U8,
    HTTP_SETTING_INPUT_U16
} http_setting_input_type_t;

typedef struct {
    const char *nvs_key;
    const char *json_property;
    http_setting_input_type_t type;
} http_setting_input_map_t;

static const http_setting_input_map_t http_setting_input_map[] = {
    { "listener", "listener", HTTP_SETTING_INPUT_U8 },
    { "length", "length", HTTP_SETTING_INPUT_U16 },
    { "offset", "offset", HTTP_SETTING_INPUT_U16 },
    { "listenerId", "listenerId", HTTP_SETTING_INPUT_U16 } // Must use U8 as this aligns with universe id of e1.31.
};

// Get the number of entries in the input settings map
static const size_t http_setting_input_map_count = sizeof(http_setting_input_map) / sizeof(http_setting_input_map[0]);

// Helper function to get or create a cJSON object for a specific input index
static cJSON *http_setting_input_object(cJSON *root, unsigned long input_index)
{
    char object_name[12];
    snprintf(object_name, sizeof(object_name), "%lu", input_index);

    cJSON *input = cJSON_GetObjectItemCaseSensitive(root, object_name);
    if (input == NULL) {
        input = cJSON_AddObjectToObject(root, object_name);
    }

    return input;
}

// Get the path segments after the /input path.
static const char *http_setting_input_path(const httpd_req_t *req)
{
    const char *path = strstr(req->uri, "/input");
    return path == NULL ? NULL : path + strlen("/input");
}

// Handle requests for the input settings namespace
esp_err_t http_setting_input_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG,"Request received...");

    // Determine if we have route beyond the input path
    const char *path = http_setting_input_path(req);

    // If includes individual settings handle those, if the request is at the input root, then handle those.
    if (path == NULL || *path == '\0'){

        if (req->method == HTTP_GET) {
            return http_setting_input_get_handler(req);
        }
        if (req->method == HTTP_PUT) {
            return http_setting_input_put_handler(req);
        }

    } else {

        // Handle getting/setting individual settings here.  For now, just return method not allowed.
        return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
    }

    return httpd_resp_send_err(req, HTTPD_405_METHOD_NOT_ALLOWED, "Method not allowed");
}

// Handle GET requests for the input settings namespace
esp_err_t http_setting_input_get_handler(httpd_req_t *req)
{
    // Open nvs for reading
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("input", NVS_READONLY, &nvs_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open input settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read settings");
    }

    // Create the JSON object to hold the response
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        nvs_close(nvs_handle);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }

    // Read the root properties from the NVS and add them to the JSON object
    uint8_t input_count = 0;
    if (nvs_get_u8(nvs_handle, "inputsLength", &input_count) == ESP_OK) {
        cJSON_AddNumberToObject(root, "inputsLength", input_count);
    }

    // Create a JSON object to hold the individual input settings
    cJSON *inputs = cJSON_AddObjectToObject(root, "inputs");
    if (inputs == NULL) {
        nvs_close(nvs_handle);
        cJSON_Delete(root);
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
    }

    // Read the individual input settings from the NVS and add them to the JSON object
    for (uint8_t input_index = 0; input_index < input_count; ++input_index) {

        // Create input object for this index
        cJSON *input = http_setting_input_object(inputs, input_index);
        if (input == NULL) { continue; }

        // Loop through the input settings map and read each setting from the NVS, adding it to the JSON object
        for (size_t setting_index = 0; setting_index < http_setting_input_map_count; ++setting_index) {
            const http_setting_input_map_t *setting = &http_setting_input_map[setting_index];
            char nvs_key[32];

            snprintf(nvs_key, sizeof(nvs_key), "%s%u", setting->nvs_key, input_index);

            if (setting->type == HTTP_SETTING_INPUT_U8) {
                uint8_t value;
                if (nvs_get_u8(nvs_handle, nvs_key, &value) == ESP_OK) {
                    cJSON_AddNumberToObject(input, setting->json_property, value);
                }
            } else if (setting->type == HTTP_SETTING_INPUT_U16) {
                uint16_t value;
                if (nvs_get_u16(nvs_handle, nvs_key, &value) == ESP_OK) {
                    cJSON_AddNumberToObject(input, setting->json_property, value);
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

// Handle PUT requests for the input settings namespace
esp_err_t http_setting_input_put_handler(httpd_req_t *req)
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

    // Parse the JSON request body
    const char *parse_end = NULL;
    cJSON *root = cJSON_ParseWithOpts(request_body, &parse_end, 1);
    free(request_body);
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid input settings JSON");
    }

    // Open NVS only after the root properties pass validation.
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("input", NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK) {
        cJSON_Delete(root);
        ESP_LOGE(TAG, "Failed to open input settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to save input settings");
    }

    // Validate and stage the directly selected input count and supplied input settings.
    int invalid_request = 0;
    int has_update = 0;

    // Retrieve the inputsLength, validate and save.
    cJSON *length = cJSON_GetObjectItemCaseSensitive(root, "inputsLength"); 
    if (length != NULL) {

        // Validate the inputsLength value
        if ((!cJSON_IsNumber(length) || length->valuedouble != (double)length->valueint || length->valueint < 1 || length->valueint > MAX_INPUT_COUNT)) {
            cJSON_Delete(root);
            nvs_close(nvs_handle);
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid inputsLength");
        }

        err = nvs_set_u8(nvs_handle, "inputsLength", (uint8_t)length->valueint);
        has_update = err == ESP_OK;
    }

    // Retrieve the inputs object, validate and loop through its contents.
    cJSON *inputs = cJSON_GetObjectItemCaseSensitive(root, "inputs");
    if (inputs != NULL) {

        // Validate the inputs object
        if (!cJSON_IsObject(inputs)) {
            cJSON_Delete(root);
            nvs_close(nvs_handle);
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid inputs object");
        }

        // Inputs are indexed by key, so iterate their supplied entries and fields.
        for (cJSON *input = inputs == NULL ? NULL : inputs->child; input != NULL && err == ESP_OK && !invalid_request; input = input->next) {
            
            // Validate the input object and name presence
            if (input->string == NULL || input->string[0] == '\0' || !cJSON_IsObject(input) || input->child == NULL) {
                invalid_request = 1;
                continue;
            }

            // Validate the input index
            char *index_end = NULL;
            unsigned long input_index = strtoul(input->string, &index_end, 10);
            if (index_end == input->string || *index_end != '\0' || input_index >= MAX_INPUT_COUNT) {
                invalid_request = 1;
                continue;
            }

            // Check each known setting by name; unrecognized properties are ignored.
            for (size_t setting_index = 0; setting_index < http_setting_input_map_count && err == ESP_OK && !invalid_request; ++setting_index) {
                
                // Find the mapping for the current setting based on its JSON property name.
                const http_setting_input_map_t *map = &http_setting_input_map[setting_index];
                cJSON *setting = cJSON_GetObjectItemCaseSensitive(input, map->json_property);
                
                // Ignore unknown settings, they are not part of the recognized mapping.
                if (setting == NULL) {
                    continue;
                }

                // Only allow numeric settings
                if (!cJSON_IsNumber(setting)
                    || setting->valuedouble != (double)setting->valueint) {
                    invalid_request = 1;
                    break;
                }

                // Validate the types.
                if (map->type == HTTP_SETTING_INPUT_U8) {
                    if (setting->valueint < 0 || setting->valueint > UINT8_MAX) {
                        invalid_request = 1;
                        break;
                    }
                } else if (map->type == HTTP_SETTING_INPUT_U16){
                    if (setting->valueint < 0 || setting->valueint > UINT16_MAX) {
                        invalid_request = 1;
                        break;
                    }
                }

                // Create the nvs key for the current setting.
                char nvs_key[32];
                snprintf(nvs_key, sizeof(nvs_key), "%s%lu", map->nvs_key, input_index);

                // Prepare the value to be stored in NVS.
                int value = setting->valueint;

                // Listener values match the firmware enum: DDP=1 and E1.31=2.
                if (strcmp(map->json_property, "listener") == 0) {
                    if (setting->valueint != INPUT_DDP && setting->valueint != INPUT_E131) {
                        invalid_request = 1;
                        break;
                    }
                }

                // Special case for the "length" property: it must not be zero.
                if (strcmp(map->json_property, "length") == 0 && setting->valueint == 0){
                    invalid_request = 1;
                    break;
                }

                // Store the value in NVS based on its type.
                if (map->type == HTTP_SETTING_INPUT_U8) {
                    err = nvs_set_u8(nvs_handle, nvs_key, (uint8_t)value);
                } else {
                    err = nvs_set_u16(nvs_handle, nvs_key, (uint16_t)value);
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
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid input settings JSON");
    }
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save input settings: %s", esp_err_to_name(err));
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to save input settings");
    }

    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, PUT");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    return httpd_resp_sendstr(req, "{\"success\":true}");
}
