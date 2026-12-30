/*-------------------------------------------------------------------------
http.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#include <http.h>
#include "http_setting.h"

static const char *TAG = "http";

static httpd_handle_t server = NULL;

#define HTTP_SETTINGS_MAX_PUT_BODY_SIZE 4096

#define CHECK_FILE_EXTENSION(filename, ext) (strcasecmp(&filename[strlen(filename) - strlen(ext)], ext) == 0)

// Event handler that starts the server upon a network adapter connection.
void connect_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if (server == NULL) {
        http_run();
    }
}

// Event handler that disconnects the server upon a network adapter disconnection.
void disconnect_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if (server) {
    	http_stop();
        server = NULL;
    }
}

// Get the last level of the requested URI path.
static char* get_uri_suffix(httpd_req_t *req) {
    const char *delim = "/";
    
    // Allocate a buffer dynamically based on URI length
    size_t uri_len = strlen(req->uri);
    char *uri_copy = (char *)malloc(uri_len + 1);
    if (uri_copy == NULL) {
        ESP_LOGE("URI", "Failed to allocate memory for URI copy");
        return NULL;
    }
    
    // Copy the URI safely
    strncpy(uri_copy, req->uri, uri_len + 1);

    // Tokenize to find the last path segment
    char *output = NULL;
    char *token = strtok(uri_copy, delim);

    while (token != NULL) {
        output = token;
        token = strtok(NULL, delim);
    }
    
    // Copy the last token to static storage to return
    static char result[256];  // Use static to avoid dynamic allocation if suitable
    if (output != NULL) {
        strncpy(result, output, sizeof(result) - 1);
        result[sizeof(result) - 1] = '\0';
    } else {
        result[0] = '\0';  // Handle case where output is NULL
    }

    // Free the allocated memory
    free(uri_copy);

    return result;
}

// Restart handler
static esp_err_t http_restart_handler(httpd_req_t *req){

    ESP_LOGI(TAG, "Restart Requested : %s", req->uri);

    httpd_resp_set_status(req, "202 Accepted");
    esp_err_t err = httpd_resp_send(req, NULL, 0);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Failed to send restart response: %s", esp_err_to_name(err));
    }

    // Give time for the response to be sent.
    vTaskDelay(pdMS_TO_TICKS(750));
    esp_restart();
    return ESP_OK;
}

// Device get handler
static esp_err_t http_device_handler(httpd_req_t *req){

    // Create JSON object
    cJSON *root = cJSON_CreateObject();

    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);

    cJSON_AddStringToObject(root, "SDKVersion", esp_get_idf_version());
    //cJSON_AddNumberToObject(root, "ChipModel", esp_efuse_get_chip_version());
    cJSON_AddNumberToObject(root, "ChipRevision", chip_info.revision);
    //cJSON_AddNumberToObject(root, "FlashSize", spi_flash_get_chip_size() / (1024 * 1024));
    cJSON_AddNumberToObject(root, "FreeHeap", esp_get_free_heap_size());
    
    // Convert JSON object to string
    const char *response = cJSON_Print(root);
    if (response == NULL) {
        ESP_LOGE("HTTP", "Failed to convert JSON object to string");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    // Send JSON response
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_sendstr(req, response);

    // Clean up
    cJSON_Delete(root);
    free((void *)response);

	return ESP_OK;
}

// Get HTTP settings response
esp_err_t http_setting_get_generic(httpd_req_t *req)
{
    // Check if we are refreshing
    if(xSemaphoreTake(refreshing_sem, 0) == pdFALSE){
        httpd_resp_set_status(req, "503 Service Unavailable");
        httpd_resp_send(req, "503 Service Unavailable", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }
    xSemaphoreGive(refreshing_sem);

	ESP_LOGI(TAG, "Settings Requested : %s", req->uri);

	// Read the NVS namespace
	char* namespace = get_uri_suffix(req);
	if(namespace == NULL){
		ESP_LOGI(TAG, "No namespace found.");
		return ESP_FAIL;
	}

	ESP_LOGI(TAG, "Namespace Requested: %s", namespace);

    // Validate the namespace
    if (!strcmp(namespace, "output") == 0
        && !strcmp(namespace, "input") == 0
        && !strcmp(namespace, "buffer") == 0
        && !strcmp(namespace, "refresh") == 0 
        && !strcmp(namespace, "wifi") == 0
        && !strcmp(namespace, "ethernet") == 0
        && !strcmp(namespace, "http") == 0
        && !strcmp(namespace, "ddplistener") == 0
        && !strcmp(namespace, "e131listener") == 0){

        ESP_LOGI(TAG,"Invalid namespace: %s", namespace);
        return ESP_FAIL;
    }

	// Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", namespace);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(namespace, NVS_READWRITE, &nvsHandle));

    // Read the setting from the nvs
    ESP_LOGI(TAG, "Reading settings...");

    // Create JSON object
    cJSON *root = cJSON_CreateObject();

    // Create the iterator of entries in the namespace
    nvs_iterator_t iterator = NULL;
    esp_err_t error = nvs_entry_find_in_handle(nvsHandle, NVS_TYPE_ANY, &iterator);

    // Loop through each of the entries
    while(error == ESP_OK) {
        nvs_entry_info_t info;
        nvs_entry_info(iterator, &info); 
        ESP_LOGD(TAG, "key '%s', type '%d' \n", info.key, info.type);

        switch(info.type){
            case NVS_TYPE_U8:
                uint8_t value_u8;
                nvs_get_u8(nvsHandle, info.key, &value_u8);
                cJSON_AddNumberToObject(root, info.key, value_u8);
                break;
            case NVS_TYPE_U16: 
                uint16_t value_u16;
                nvs_get_u16(nvsHandle, info.key, &value_u16);
                cJSON_AddNumberToObject(root, info.key, value_u16);
                break;
            case NVS_TYPE_U32:
                uint32_t value_u32;
                nvs_get_u32(nvsHandle, info.key, &value_u32);
                cJSON_AddNumberToObject(root, info.key, value_u32);
                break;
            case NVS_TYPE_STR:
                size_t str_len = 0;
                esp_err_t str_err = nvs_get_str(nvsHandle, info.key, NULL, &str_len);
                if (str_err == ESP_ERR_NVS_INVALID_LENGTH) {
                    char *value_str = (char *)malloc(str_len);
                    if (value_str != NULL) {
                        str_err = nvs_get_str(nvsHandle, info.key, value_str, &str_len);
                        if (str_err == ESP_OK) {
                            if (strcmp(namespace, "wifi") == 0 && strcmp(info.key, "password") == 0 && str_len > 0) {
                                cJSON_AddStringToObject(root, info.key, "•••••••••");
                            } else {
                                cJSON_AddStringToObject(root, info.key, value_str);
                            }
                        }
                        free(value_str);
                    }
                }
                break;
            default:
                ESP_LOGW(TAG, "Unknown type: %d ", info.type);
        }

        error = nvs_entry_next(&iterator);
    }

    nvs_release_iterator(iterator);

    // Close nvs
	ESP_LOGI(TAG,"Closing nvs namespace: %s", namespace);
    nvs_close(nvsHandle);

    // Convert JSON object to string
    const char *response = cJSON_Print(root);
    if (response == NULL) {
        ESP_LOGE("HTTP", "Failed to convert JSON object to string");
        cJSON_Delete(root);
        return ESP_FAIL;
    }

    // Send JSON response
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_sendstr(req, response);

    // Clean up
    cJSON_Delete(root);
    free((void *)response);

	return ESP_OK;
}

// Upsert HTTP settings response
esp_err_t http_setting_put_generic(httpd_req_t *req)
{
    // Reject oversized settings requests before dispatch or body allocation.
    if (req->content_len > HTTP_SETTINGS_MAX_PUT_BODY_SIZE) {
        httpd_resp_set_status(req, "413 Payload Too Large");
        return httpd_resp_send(req, "Request body too large", HTTPD_RESP_USE_STRLEN);
    }

    // Check if we are refreshing
    if(xSemaphoreTake(refreshing_sem, 0) == pdFALSE){
        httpd_resp_set_status(req, "503 Service Unavailable");
        httpd_resp_send(req, "503 Service Unavailable", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }
    xSemaphoreGive(refreshing_sem);

	ESP_LOGI(TAG, "Settings Requested : %s", req->uri);

	// Read the NVS namespace
	char* namespace = get_uri_suffix(req);
	if(namespace == NULL){
		ESP_LOGI(TAG, "No namespace found.");
		return ESP_FAIL;
	}

	ESP_LOGI(TAG, "Namespace Requested: %s", namespace);

    // Validate the namespace
    if (!strcmp(namespace, "output") == 0
        && !strcmp(namespace, "input") == 0
        && !strcmp(namespace, "buffer") == 0
        && !strcmp(namespace, "refresh") == 0 
        && !strcmp(namespace, "wifi") == 0
        && !strcmp(namespace, "ethernet") == 0
        && !strcmp(namespace, "http") == 0
        && !strcmp(namespace, "ddplistener") == 0
        && !strcmp(namespace, "e131listener") == 0){

        ESP_LOGI(TAG,"Invalid namespace: %s", namespace);
        return ESP_FAIL;
    }
    // Read the request data
    size_t len = req->content_len;
    char *buffer = malloc(len + 1);
    if (buffer == NULL) {
        ESP_LOGE("HTTP", "Failed to allocate request buffer");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Internal Server Error");
        return ESP_FAIL;
    }

    size_t total_read = 0;
    while (total_read < len) {
        int read_len = httpd_req_recv(req, buffer + total_read, len - total_read);
        if (read_len <= 0) {
            ESP_LOGE("HTTP", "Failed to receive request data (read %d of %d)", read_len, (int)len);
            free(buffer);
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read request");
            return ESP_FAIL;
        }
        total_read += read_len;
    }

    // Null-terminate the buffer
    buffer[total_read] = '\0';

    ESP_LOGD(TAG, "Received settings payload (%d bytes): %s", (int)total_read, buffer);

    // Parse the JSON data
    cJSON *root = cJSON_Parse(buffer);
    if (root == NULL) {
        ESP_LOGE("JSON", "Failed to parse JSON: %s", buffer);
        free(buffer);
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
        return ESP_FAIL;
    }

    ESP_LOGD(TAG, "Received settings payload: %s", buffer);

	// Open nvs
	ESP_LOGI(TAG,"Opening nvs namespace: %s", namespace);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(namespace, NVS_READWRITE, &nvsHandle));

    // Iterate over each property in the JSON object
    esp_err_t write_err = ESP_OK;
    if(cJSON_IsObject(root)){
        cJSON *currentElement = NULL;
        cJSON_ArrayForEach(currentElement, root) {
            const char *key = currentElement->string;
            if (key == NULL) {
                continue;
            }

            if(cJSON_IsNumber(currentElement)){
                if (currentElement->valuedouble < 0) {
                    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid numeric value.");
                    cJSON_Delete(root);
                    nvs_close(nvsHandle);
                    free(buffer);
                    return ESP_FAIL;
                }

                esp_err_t err = ESP_OK;
                if (currentElement->valuedouble <= 255) {
                    err = nvs_set_u8(nvsHandle, key, (uint8_t)currentElement->valueint);
                    ESP_LOGI(TAG, "Set U8 value key '%s' (%d)", key, (uint8_t)currentElement->valueint);
                } else if (currentElement->valuedouble <= 65535) {
                    err = nvs_set_u16(nvsHandle, key, (uint16_t)currentElement->valueint);
                    ESP_LOGI(TAG, "Set U16 value key '%s' (%d)", key, (uint16_t)currentElement->valueint);
                } else {
                    err = nvs_set_u32(nvsHandle, key, (uint32_t)currentElement->valuedouble);
                    ESP_LOGI(TAG, "Set U32 value key '%s' (%u)", key, (uint32_t)currentElement->valuedouble);
                }
                if (err != ESP_OK) {
                    ESP_LOGE(TAG, "Failed to write numeric key '%s': %s", key, esp_err_to_name(err));
                    write_err = err;
                }
            } else if (cJSON_IsString(currentElement)){
                esp_err_t err = nvs_set_str(nvsHandle, key, currentElement->valuestring);
                if (err == ESP_OK) {
                    ESP_LOGI(TAG, "Set STR value key '%s'", key);
                } else {
                    ESP_LOGE(TAG, "Failed to write STR key '%s': %s", key, esp_err_to_name(err));
                    write_err = err;
                }
            } else {
                ESP_LOGW(TAG, "Skipping unsupported JSON key '%s'", key);
            }
        }
    } else {
        ESP_LOGE(TAG, "Expected JSON object for settings PUT");
        free(buffer);
        cJSON_Delete(root);
        nvs_close(nvsHandle);
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON object");
        return ESP_FAIL;
    }

    // Clean up
    cJSON_Delete(root);
    free(buffer);

    // Commit any values.
    if (write_err == ESP_OK) {
        ESP_ERROR_CHECK(nvs_commit(nvsHandle));   
    } else {
        ESP_LOGE(TAG, "Not committing NVS due to earlier write errors");
    }

    // Read back stored wifi values for verification
    if (strcmp(namespace, "wifi") == 0) {
        char verifySsid[33] = {0};
        size_t verifySsidLen = sizeof(verifySsid);
        char verifyPassword[65] = {0};
        size_t verifyPasswordLen = sizeof(verifyPassword);

        esp_err_t ssid_err = nvs_get_str(nvsHandle, "ssid", verifySsid, &verifySsidLen);
        esp_err_t password_err = nvs_get_str(nvsHandle, "password", verifyPassword, &verifyPasswordLen);

        if (ssid_err == ESP_OK) {
            ESP_LOGI(TAG, "Verified NVS ssid='%s' len=%d", verifySsid, (int)verifySsidLen);
        } else {
            ESP_LOGE(TAG, "Failed to verify NVS ssid: %s", esp_err_to_name(ssid_err));
        }

        if (password_err == ESP_OK) {
            ESP_LOGI(TAG, "Verified NVS password='•••••••••' len=%d", (int)verifyPasswordLen);
        } else {
            ESP_LOGE(TAG, "Failed to verify NVS password: %s", esp_err_to_name(password_err));
        }

        // List all entries in wifi namespace after commit
        nvs_iterator_t iterator = NULL;
        esp_err_t list_err = nvs_entry_find_in_handle(nvsHandle, NVS_TYPE_ANY, &iterator);
        if (list_err == ESP_OK) {
            ESP_LOGI(TAG, "Listing wifi namespace entries after commit:");
            while (list_err == ESP_OK) {
                nvs_entry_info_t info;
                nvs_entry_info(iterator, &info);
                ESP_LOGI(TAG, "  key='%s' type=%d", info.key, info.type);
                list_err = nvs_entry_next(&iterator);
            }
            nvs_release_iterator(iterator);
        } else {
            ESP_LOGE(TAG, "Failed to enumerate wifi namespace after commit: %s", esp_err_to_name(list_err));
        }
    }

	// Close nvs
	ESP_LOGI(TAG,"Closing nvs namespace: %s", namespace);
	nvs_close(nvsHandle);

    if (write_err != ESP_OK) {
        ESP_LOGE(TAG, "Settings PUT failed due to write errors");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to save settings");
        return ESP_FAIL;
    }

	// Send response.
	ESP_LOGI(TAG, "Settings PUT succeeded");
	httpd_resp_set_status(req, "202 Accepted");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "PUT");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
	return httpd_resp_send(req, NULL, 0);
}

// Set HTTP response content type according to file extension.
static esp_err_t set_content_type_from_file(httpd_req_t *req, const char *filepath)
{
    const char *type = "text/plain";
    if (CHECK_FILE_EXTENSION(filepath, ".html")) {
        type = "text/html";
    } else if (CHECK_FILE_EXTENSION(filepath, ".js")) {
        type = "application/javascript";
    } else if (CHECK_FILE_EXTENSION(filepath, ".css")) {
        type = "text/css";
    } else if (CHECK_FILE_EXTENSION(filepath, ".png")) {
        type = "image/png";
    } else if (CHECK_FILE_EXTENSION(filepath, ".ico")) {
        type = "image/x-icon";
    } else if (CHECK_FILE_EXTENSION(filepath, ".svg")) {
        type = "image/svg+xml";
    } else if (CHECK_FILE_EXTENSION(filepath, ".map")) {
        type = "application/json";
    }
    return httpd_resp_set_type(req, type);
}

// Get HTTP response with the contents of the requested file
static esp_err_t http_file_get_handler(httpd_req_t *req)
{
    // Check if we are refreshing
    if(xSemaphoreTake(refreshing_sem, 0) == pdFALSE){
        httpd_resp_set_status(req, "503 Service Unavailable");
        httpd_resp_send(req, "503 Service Unavailable", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }
    xSemaphoreGive(refreshing_sem);

    char filepath[FILE_PATH_MAX];
    char gzfilepath[FILE_PATH_MAX];

    // Read the request context
    rest_server_context_t *rest_context = (rest_server_context_t *)req->user_ctx;

    // Read the file path from the request
    strlcpy(filepath, rest_context->base_path, sizeof(filepath));

    // For a root request set the filepath to index.html, for others use the file path from the request.
    if (req->uri[strlen(req->uri) - 1] == '/') {
        strlcat(filepath, "/index.html", sizeof(filepath));
    } else {
        strlcat(filepath, req->uri, sizeof(filepath));
    }

    // Ensure we have enough space for the new extension
    if (snprintf(gzfilepath, sizeof(gzfilepath) - 3, "%s", filepath) >= (sizeof(gzfilepath) - 3)) {
        ESP_LOGE("File Path", "File path too long to append .gz");
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Internal Server Error");
        return ESP_FAIL;
    }
    strcat(gzfilepath, ".gz");

    ESP_LOGI(TAG, "File requested : %s", filepath);  

    // Open the file
    int fileDescriptor = open(gzfilepath, O_RDONLY, 0);
    if (fileDescriptor == -1) {
        ESP_LOGW(TAG, "Failed to open gzipped file : %s", gzfilepath);
        fileDescriptor = open(filepath, O_RDONLY, 0);
    } else {
        httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    }

    // Handle file open errors
    if (fileDescriptor == -1) {
        ESP_LOGE(TAG, "Failed to open file : %s", filepath);

        httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "File not found.");
        return ESP_FAIL;
    }

    // Update the content type from the file name.
    set_content_type_from_file(req, filepath);

    // Read the file byte by byte
    char *chunk = rest_context->scratch;
    ssize_t read_bytes;
    do {
        // Read the next byte
        read_bytes = read(fileDescriptor, chunk, SCRATCH_BUFSIZE);

        // If we have data send it, else log read/send errors
        esp_err_t send_error = ESP_OK;
        if(read_bytes > 0){
            send_error = httpd_resp_send_chunk(req, chunk, read_bytes);

            if(send_error != ESP_OK){
                ESP_LOGE(TAG, "Failed to send file: %s", filepath);

                // Close the file
                close(fileDescriptor);

                // Abort sending the file
                httpd_resp_sendstr_chunk(req, NULL);

                // Send error response.
                httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to send file.");
                return ESP_FAIL;
            }

        } else if (read_bytes == -1) {
            ESP_LOGE(TAG, "Failed to read file: %s", filepath);
            
            // Close the file
            close(fileDescriptor);

            // Send error response.
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read file.");
            return ESP_FAIL;
        }

    } while (read_bytes > 0);

    // Close the file
    close(fileDescriptor);

    // Send response
    ESP_LOGI(TAG, "Sending file response.");
    return httpd_resp_send_chunk(req, NULL, 0);
}

// Start the file system for serving files
esp_err_t http_start_fs(void)
{
	ESP_LOGI(TAG, "Starting Https File System...");

    // Register the spiffs
    esp_vfs_spiffs_conf_t conf = {
        .base_path = CONFIG_HTTP_MOUNT_POINT,
        .partition_label = NULL,
        .max_files = 25,
        .format_if_mount_failed = false
    };
    esp_err_t error = esp_vfs_spiffs_register(&conf);

    // Handle resistration errors
    if (error != ESP_OK) {
        if (error == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount or format filesystem");
        } else if (error == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "Failed to find SPIFFS partition");
        } else {
            ESP_LOGE(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(error));
        }
        return ESP_FAIL;
    }

    // Read spiffs info
    size_t total = 0;
    size_t used = 0;
    error = esp_spiffs_info(NULL, &total, &used);
    if (error == ESP_OK) {
        ESP_LOGI(TAG, "Partition size: total: %d, used: %d", total, used);
    } else {
        ESP_LOGE(TAG, "Failed to get SPIFFS partition information (%s)", esp_err_to_name(error));
    }
    return error;
}

// Initializes the server
void http_start(void)
{
	// Start the file system
	ESP_ERROR_CHECK(http_start_fs());

    // Setup wifi handlers
	ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &connect_handler, NULL));
	//ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &disconnect_handler, NULL));

    // Setup ethernet handlers
	ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_ETH_GOT_IP, &connect_handler, &server));
	//ESP_ERROR_CHECK(esp_event_handler_register(ETH_EVENT, ETHERNET_EVENT_DISCONNECTED, &disconnect_handler, &server));
}

// Starts the webServer
void http_run(void)
{
	ESP_LOGI(TAG, "Starting Http...");

    // Generate default configuration
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.core_id = 0;
    config.uri_match_fn = httpd_uri_match_wildcard;
    config.max_open_sockets = 13;

    // Start the Http server
    esp_err_t ret = httpd_start(&server, &config);
    if (ESP_OK != ret) {
        ESP_LOGI(TAG, "Error starting server!");
    }

    rest_server_context_t *rest_context = calloc(1, sizeof(rest_server_context_t));
    strlcpy(rest_context->base_path, CONFIG_HTTP_MOUNT_POINT, sizeof(rest_context->base_path));

    // Set URI handlers
    ESP_LOGI(TAG, "Registering URI handlers");

    /* URI handler for restarting */
    httpd_uri_t restart_put_uri = {
        .uri = "/api/restart",
        .method = HTTP_PUT,
        .handler = http_restart_handler,
        .user_ctx = rest_context
    };
    httpd_register_uri_handler(server, &restart_put_uri);

    /* URI handler for reading device info */
    httpd_uri_t device_get_uri = {
        .uri = "/api/device",
        .method = HTTP_GET,
        .handler = http_device_handler,
        .user_ctx = rest_context
    };
    httpd_register_uri_handler(server, &device_get_uri);

    /* URI handler for getting settings */
    httpd_uri_t settings_get_uri = {
        .uri = "/api/setting/*",
        .method = HTTP_GET,
        .handler = http_setting_handler,//http_setting_get_generic, //http_setting_handler,
        .user_ctx = rest_context
    };
    httpd_register_uri_handler(server, &settings_get_uri);

    /* URI handler for upserting settings */
    httpd_uri_t settings_put_uri = {
        .uri = "/api/setting/*",
        .method = HTTP_PUT,
        .handler = http_setting_handler, //http_setting_put_generic, //http_setting_handler,
        .user_ctx = rest_context
    };
    httpd_register_uri_handler(server, &settings_put_uri);

    /* URI handler for getting web server files */
    httpd_uri_t file_get_uri = {
        .uri = "/*",
        .method = HTTP_GET,
        .handler = http_file_get_handler,
        .user_ctx = rest_context
    };
    httpd_register_uri_handler(server, &file_get_uri);
}

// Shuts down the web server
void http_stop(void)
{
    // Stop the httpd server
    httpd_stop(server);
}
