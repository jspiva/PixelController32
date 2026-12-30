/*-------------------------------------------------------------------------
ethernet.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#include <string.h>
#include <stdio.h>
#include <ethernet.h>

#include "esp_eth.h"
#include "esp_eth_mac.h"
#include "esp_eth_phy.h"
#include "esp_eth_mac_w5500.h"
#include "esp_eth_phy_w5500.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "nvs.h"
#include "nvs_flash.h"

#include "driver/spi_master.h"


#include "esp_log.h"
#include "esp_check.h"
#include "esp_mac.h"
#include "driver/gpio.h"
#include "sdkconfig.h"

static const char *TAG = "ethernet";

/** Event handler for Ethernet events */
static void eth_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    switch (event_id) {
    case ETHERNET_EVENT_CONNECTED:
        ESP_LOGI(TAG, "Connected.");
        break;
    case ETHERNET_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "Disconnected.");
        break;
    case ETHERNET_EVENT_START:
        ESP_LOGI(TAG, "Started.");
        break;
    case ETHERNET_EVENT_STOP:
        ESP_LOGI(TAG, "Stopped.");
        break;
    default:
        break;
    }
}

// Starts the ethernet, registering the event handler to automatically reconnect upon disconnection
void ethernet_start()
{
	ESP_LOGI(TAG, "Starting...");

    // Start event loop
	ESP_LOGI(TAG, "Starting Event Loop...");
	esp_event_loop_create_default(); // create a default event loop that running in background, incase it has not already been started elsewhere

	// Setup GPIO
	ESP_LOGI(TAG, "Starting GPIO Interrupt service...");
    ESP_ERROR_CHECK(gpio_install_isr_service(0));

	// Open nvs for reading
	///ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    ///nvs_handle_t nvsHandle;
    //ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

	// Read nvs values
    //ESP_LOGI(TAG,"Reading nvs values...");

    // Close nvs
	//ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    //nvs_close(nvsHandle);

	// SPI bus configuration	
	ESP_LOGI(TAG, "Initializing SPI bus...");
    spi_bus_config_t buscfg = {
        .miso_io_num = ETH_SPI_MISO_GPIO,
        .mosi_io_num = ETH_SPI_MOSI_GPIO,
        .sclk_io_num = ETH_SPI_SCLK_GPIO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };
    ESP_ERROR_CHECK(spi_bus_initialize(ETH_SPI_HOST, &buscfg, 1));

	// Initialize PHY/MAC Configuration
	ESP_LOGI(TAG, "Initializing PHY/MAC configurations...");
    eth_mac_config_t macConfig = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phyConfig = ETH_PHY_DEFAULT_CONFIG();
	phyConfig.phy_addr = ETH_PHY_ADDR;           // alter the PHY address according to your board design
	phyConfig.reset_gpio_num = -1;

	// Initialize SPI
	ESP_LOGI(TAG, "Initializing SPI configuration...");
    spi_device_interface_config_t spiConfig = {
        .command_bits = 16, // Actually it's the address phase in W5500 SPI frame
        .address_bits = 8,  // Actually it's the control phase in W5500 SPI frame
        .mode = 0,
        .clock_speed_hz = 32 * 1000 * 1000, // 32
        .spics_io_num = ETH_SPI_CS_GPIO,
        .queue_size = 64
    };

    // Soft reset the W5500 (this should clear it's memory in case it's buffers have been filled while the ESP reboots.)
    // This would be better if the RST pin of the W5500 was connected to the ESP (next version...)
    ESP_LOGI(TAG, "Resetting W5500...");

    spi_transaction_t transaction = {
        .flags = SPI_TRANS_USE_TXDATA,
        .cmd = 0x0000,
        .length = 16,
        .tx_data =  {0x00, 0x80}  // Address 0x0000, Data 0x80 (Soft Reset)
    };

    spi_device_handle_t handle;
    spi_bus_add_device(ETH_SPI_HOST, &spiConfig, &handle);
    spi_device_transmit(handle, &transaction);
    spi_bus_remove_device(handle);
    vTaskDelay(100 / portTICK_PERIOD_MS);  

    // Initialize W5500
	ESP_LOGI(TAG, "Initializing W5500 configuration...");
    eth_w5500_config_t w5500Config = ETH_W5500_DEFAULT_CONFIG(ETH_SPI_HOST, &spiConfig);
    w5500Config.int_gpio_num = ETH_SPI_INT0_GPIO;
    macConfig.sw_reset_timeout_ms = 10;
    esp_eth_mac_t *mac = esp_eth_mac_new_w5500(&w5500Config, &macConfig);
    esp_eth_phy_t *phy = esp_eth_phy_new_w5500(&phyConfig);

	// Install Ethernet driver
	ESP_LOGI(TAG, "Installing Ethernet driver...");
	esp_eth_config_t config = ETH_DEFAULT_CONFIG(mac, phy); // apply default driver configuration
	esp_eth_handle_t eth_handle = NULL; // after driver installed, we will get the handle of the driver
    esp_err_t error = esp_eth_driver_install(&config, &eth_handle); // install driver
    if(error != ESP_OK){
        ESP_LOGW(TAG, "Ethernet driver installation failed skipping...");
        return;
    }

    // The SPI Ethernet module does not have a burned factory MAC address, so it it pulled from the esp and writting to the w5500.
	ESP_LOGI(TAG, "Initializing MAC address...");
	uint8_t macAddress[ETH_ADDR_LEN];
	ESP_ERROR_CHECK(esp_read_mac(macAddress, ESP_MAC_ETH));
    ESP_ERROR_CHECK(esp_eth_ioctl(eth_handle, ETH_CMD_S_MAC_ADDR, macAddress));

	// Initialize TCP/IP network interface
	ESP_LOGI(TAG, "Attaching to TCP/IP Stack...");
    esp_netif_config_t netifConfig = ESP_NETIF_DEFAULT_ETH(); // apply default network interface configuration for Ethernet
	esp_netif_t *eth_netif = esp_netif_new(&netifConfig); // create network interface for Ethernet driver

    // Create the host name
    char hostname[32];
    snprintf(hostname, sizeof(hostname), "pixelcontroller-%02X%02X", macAddress[4], macAddress[5]);
    ESP_ERROR_CHECK(esp_netif_set_hostname(eth_netif, hostname));
    ESP_LOGI(TAG, "Ethernet hostname: %s", hostname);

    // Connect Ethernet driver to TCP/IP stack
	ESP_ERROR_CHECK(esp_netif_attach(eth_netif, esp_eth_new_netif_glue(eth_handle)));

	// Register event handlers
	ESP_LOGI(TAG, "Registering event handlers...");
	ESP_ERROR_CHECK(esp_event_handler_register(ETH_EVENT, ESP_EVENT_ANY_ID, &eth_event_handler, NULL)); // register Ethernet event handler (to deal with user specific stuffs when event like link up/down happened)

	// Start Ethernet
	ESP_LOGI(TAG, "Starting ethernet driver state machine...");
	ESP_ERROR_CHECK(esp_eth_start(eth_handle));
}