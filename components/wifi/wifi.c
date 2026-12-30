/*-------------------------------------------------------------------------
wifi.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <wifi.h>

static const char *TAG = "wifi";

static bool initialConnection = false;
static int reconnectionAttempts = 0;

// Handles wifi start events
static void startEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    ESP_LOGI(TAG, "Connecting...");
    esp_wifi_connect();
}

// Handles wifi connected events
static void connectedEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
	ESP_LOGI(TAG, "Connected.");
    initialConnection = true;
    reconnectionAttempts = 0;
}

// Handles wifi disconnected events
static void disconnectedEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    reconnectionAttempts++;
	ESP_LOGE(TAG, "Disconnected, attempting reconnect %i...", reconnectionAttempts);
    // ToDo add code to switch to AP mode if too many reconnections occur?
	esp_wifi_connect();
}

// Starts the wifi, registering the event handler to automatically reconnect upon disconnection
void wifi_start(void)
{
	ESP_LOGI(TAG, "Starting...");

	// Open nvs for reading
	ESP_LOGD(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

	// Read nvs values
    ESP_LOGD(TAG,"Reading nvs values...");

    // Read ssid
    //char* ssid = CONFIG_WIFI_SSID;
    //nvs_get_u8(nvsHandle, "SSID", &ssid);

    //wifi_config_t conf;
     //ret = esp_wifi_get_config(WIFI_IF_STA, &conf);

    // Initialize TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());

    // Initialize default wifi station
    esp_netif_create_default_wifi_sta();

    // Initialize wifi with default init config
    wifi_init_config_t initConfig = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&initConfig));

    // Register wifi events
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_START, &startEventHandler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_CONNECTED, &connectedEventHandler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &disconnectedEventHandler, NULL, NULL));

    // Read the wifi configuration
    ESP_LOGI(TAG,"Reading wifi configuration...");
    wifi_config_t config = {0};
    ESP_ERROR_CHECK(esp_wifi_get_config(WIFI_IF_STA, &config));

    char storedSsid[33] = {0};
    size_t storedSsidLen = sizeof(storedSsid);
    if (nvs_get_str(nvsHandle, "ssid", storedSsid, &storedSsidLen) == ESP_OK && storedSsidLen > 0) {
        strlcpy((char *)config.sta.ssid, storedSsid, sizeof(config.sta.ssid));
    }

    char storedPassword[65] = {0};
    size_t storedPasswordLen = sizeof(storedPassword);
    if (nvs_get_str(nvsHandle, "password", storedPassword, &storedPasswordLen) == ESP_OK && storedPasswordLen > 0) {
        strlcpy((char *)config.sta.password, storedPassword, sizeof(config.sta.password));
    }

    size_t ssidLen = strlen((char*)config.sta.ssid);

    if (ssidLen == 0 ){

        ESP_LOGI(TAG,"Configuration not found...");

        // To be replaced by access point mode which would then allow a user to
        //login to the chip and set the wifi configuration and restart the device.
        //ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));

        // Create wifi configuration Old method
        wifi_config_t defaultConfig = {
            .sta = {
                .ssid = CONFIG_WIFI_SSID,
                .password = CONFIG_WIFI_PASSWORD,
                .threshold.authmode = WIFI_AUTH_WPA2_PSK,
                .pmf_cfg = {
                    .capable = true,
                    .required = false
                },
            },
        };

        config = defaultConfig;

    } else {

        ESP_LOGI(TAG,"Configuration found...");
    }

    // Set the mode and configuration
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));

    // Start the wifi
    ESP_LOGI(TAG,"Connecting SSID: %s", config.sta.ssid);
    ESP_ERROR_CHECK(esp_wifi_start());

    // Limit to error messages for wifi component
    esp_log_level_set(TAG, ESP_LOG_ERROR);

    // Disable power save
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    // Close
	ESP_LOGD(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);
}
