/*-------------------------------------------------------------------------
ethernet.h for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/
#pragma once

#ifndef ETHERNET_H
#define ETHERNET_H

//#include "esp_eth_driver.h"

#include "esp_eth.h"
//#include "esp_eth_mac_w5500.h" // Holds eth_w5500_config_t and macros
//#include "esp_eth_phy_w5500.h" // Needed for W5500 PHY configurations

#include <string.h>
#include "freertos/FreeRTOS.h"

#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_log.h"

#include "lwip/err.h"
#include "lwip/sys.h"

// Constants
#define ETH_SPI_HOST 1 // SPI Host number
#define ETH_SPI_INT0_GPIO 4 // Interrupt GPIO number SPI Ethernet module
#define ETH_SPI_MISO_GPIO 12 // MISO GPIO number
#define ETH_SPI_MOSI_GPIO 13 // MOSI GPIO number
#define ETH_SPI_SCLK_GPIO 14 // SCLK GPIO number
#define ETH_SPI_CS_GPIO 15 // CS GPIO number
#define ETH_PHY_ADDR 1 // The PHY address according to your board design

void ethernet_start();

#endif