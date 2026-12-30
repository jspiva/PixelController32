/*-------------------------------------------------------------------------
main.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <stdio.h>
#include <string.h> 

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"

#include "esp_system.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "esp_eth.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "lwip/err.h"
#include "lwip/sys.h"

#include <wifi.h>
#include <ethernet.h>
#include <http.h>
#include <input.h>
#include <output.h>
#include <buffer.h>
#include <e1.31Listener.h>
#include <ddpListener.h>
#include <refresh.h>


// #define INTERRUPT_ATTR IRAM_ATTR 

static const char *TAG = "main";

TaskHandle_t E131ListenerTask;
TaskHandle_t DDPListenerTask;
TaskHandle_t RefreshTask;

// Constants
#define CHANNEL_COUNT 4 // Enter the number of channels here (1-4) (beyond 4 rmts may cause timing problems)

// Main application starup
void app_main(void)
{
    // Initialize NVS
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        // NVS partition was truncated and needs to be erased
        // Retry nvs_flash_init
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK( err );

    // Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

	// Read nvs values
    ESP_LOGI(TAG,"Reading nvs values...");

    // Close
	ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);

    ESP_LOGI(TAG, "Starting Event Loop...");
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    //ESP_LOGI(TAG, "Starting WiFi...");
    //wifi_start();

    ESP_LOGI(TAG, "Starting Http...");
    http_start();

    ESP_LOGI(TAG, "Initializing Inputs...");
    input_start(); 

    ESP_LOGI(TAG, "Initializing Outputs...");
    output_start();

    ESP_LOGI(TAG, "Initializing Buffers...");
    buffer_start();
    buffer_clearAll();

    // The refresh task runs on core 1, at a low priority.  It runs in a continuous loop, refreshing
    // each output as required, yielding after checking all possible outputs for a required refresh.
    ESP_LOGI(TAG, "Starting Refresh...");
    xTaskCreatePinnedToCore(
          refresh_start, /* Function to implement the task */
          "RefreshTask", /* Name of the task */
          16384,  /* Stack size in words */
		  NULL,  /* Task input parameter */
          10,  /* Priority of the task */
          &RefreshTask,  /* Task handle. */
          0); /* Core where the task should run */

    ESP_LOGI(TAG, "Clearing pixel memory...");

    buffer_setColor(RED);

    // Initialize TCP/IP stack
    ESP_LOGI(TAG,"Initializing TCP/IP Stack...");
    ESP_ERROR_CHECK(esp_netif_init());

    ESP_LOGI(TAG, "Starting Ethernet...");
    ethernet_start();

    buffer_setColor(BLACK);
    
    // The listen task runs on core 0 at a high priority.  It reads the E1.31 protocol unicast data from the
    // udp protocol.  The udp read method has an inherent yield while waiting for data.
    ESP_LOGI(TAG, "Starting E1.31 Listener...");
    xTaskCreatePinnedToCore(
          e131Listener_start, /* Function to implement the task */
          "E131ListenerTask", /* Name of the task */
		  16384,  /* Stack size in words */
		  NULL,  /* Task input parameter */
          10,  /* Priority of the task */
          &E131ListenerTask,  /* Task handle. */
          1); /* Core where the task should run */

    // The listen task runs on core 0 at a high priority.  It reads the DDP protocol unicast data from the
    // udp protocol.  The udp read method has an inherent yield while waiting for data.
    ESP_LOGI(TAG, "Starting DDP Listener...");
    xTaskCreatePinnedToCore(
          ddpListener_start, /* Function to implement the task */
          "DDPListenerTask", /* Name of the task */
		  16384,  /* Stack size in words */
		  NULL,  /* Task input parameter */
          10,  /* Priority of the task */
          &DDPListenerTask,  /* Task handle. */
          1); /* Core where the task should run */
}