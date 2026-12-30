/*-------------------------------------------------------------------------
refresh.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <refresh.h>
#include "esp_rom_sys.h"

static const char *TAG = "refresh";

rmt_channel_handle_t CHANNELS[MAX_CHANNEL_COUNT] = {NULL};
rmt_encoder_handle_t ENCODERS[MAX_CHANNEL_COUNT] = {NULL};
output_t* refreshingOutputs[MAX_CHANNEL_COUNT];
static uint16_t mux_refresh_age[MAX_MUX_COUNT] = {0};

// Refreshing Semaphore
SemaphoreHandle_t refreshing_sem;

// Starts the refresh, then initiates the run loop.
// Sets up the rmt channels mapping each to the appropriate gpio
// Installs the drivers, and associates each channel translator
void refresh_start(void *pvParameters){
	ESP_LOGI(TAG, "Starting Refresh...");

	// Create the refreshing semaphore
	refreshing_sem = xSemaphoreCreateBinary();

	// Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

	// Loop through the channels
	for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex)
	{
		ESP_LOGI(TAG,"Configuring RMT channel pin: %d", CHANNEL_PINS[channelIndex]);

		// Configure the gpio pin for the channel
        esp_rom_gpio_pad_select_gpio(CHANNEL_PINS[channelIndex]);

		// Setup the configuration
        rmt_tx_channel_config_t tx_chan_config = {
            .clk_src = RMT_CLK_SRC_DEFAULT,   // select source clock
            .gpio_num = CHANNEL_PINS[channelIndex],     // GPIO number
            .mem_block_symbols = 128,          // memory block size, 128 * 4 = 512Bytes
            .resolution_hz = 10 * 1000 * 1000, // 10MHz tick resolution, i.e. 1 tick = 0.1us
            .trans_queue_depth = 4,           // set the number of transactions that can pend in the background 1024 max?
            .flags.invert_out = false,        // don't invert output signal
            .flags.with_dma = false,          // don't need DMA backend
        };

	    // Apply the configuration
        ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_chan_config, &CHANNELS[channelIndex]));

        // Install the driver
        ESP_LOGI(TAG, "Enable RMT TX channel");
        ESP_ERROR_CHECK(rmt_enable(CHANNELS[channelIndex]));

        ESP_LOGI(TAG, "Install led strip encoder");
        encoder_config_t encoder_config = {
            .resolution = REFRESH_RATE,
        };

        // Start the encoder
        ESP_ERROR_CHECK(encoder_start(&encoder_config, &ENCODERS[channelIndex]));
    }

	// Loop through the mux outputs
	for (uint8_t muxIndex = 0; muxIndex < output_muxCount; muxIndex++){

		ESP_LOGI(TAG,"Configuring mux pin:%d", MUX_PINS[muxIndex]);

		esp_rom_gpio_pad_select_gpio(MUX_PINS[muxIndex]);
		ESP_ERROR_CHECK(gpio_set_direction(MUX_PINS[muxIndex], GPIO_MODE_OUTPUT));
		gpio_set_level(MUX_PINS[muxIndex], 1);	// 0 = Enabled, 1 = Disabled
	}

    // Close
	ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);

	// Send a full clear
	refresh_clear();

    // Refresh the outputs
    refresh_run();
}

// The refresh run loop.
// An infinite loop, that spins through each multiplexed output by channel
// testing each for a required refresh.  Upon finding a buffered set of pixels that
// requires a refresh, it verifies it has waited long enough for the previous update
// for a latch, then updates the mux output bits to connect the proper pixels to the rmt output.
// It then swaps the pixelBuffer to a refreshBuffer and sends it to rmt for writing out.  It continues
// looping through each channel in the mux to update any others that have received data in their
// pixel buffers.  Finally, it resets the latch start time, then resets the watchdog, and finally yields
// to other tasks.
void IRAM_ATTR refresh_run(){

    rmt_transmit_config_t tx_config = {
        .loop_count = 0, // no transfer loop
    };

	while(true){
        
        xSemaphoreGive(refreshing_sem);	// Allow others know we are not refreshing right now.
        xSemaphoreTake(refresh_sem, portMAX_DELAY);	// Wait to refresh until we have something new to display.
		xSemaphoreTake(refreshing_sem, pdMS_TO_TICKS(20)); // Let other tasks know a refresh is running (given back and end of refresh)

		// Make sure no flash operations happen right now
		spi_flash_op_lock();

		// Loop through the multiplexors
		for (uint8_t muxIndex = 0; muxIndex < output_muxCount; ++muxIndex){
			
			output_t **muxOutputs = outputLookup[muxIndex];
			bool muxStale = mux_refresh_age[muxIndex] >= MUX_STALE_REFRESH_CYCLES;

			// If not stale, check for a dirty mux.
			bool muxDirty = false;
			if (!muxStale){ 

				// Loop through the channels checking for a dirty mux.
				for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex){

					// Get output
					output_t *output = muxOutputs[channelIndex];

					// Check for a required output update.
					if (output->enable && output->state == OUTPUT_UPDATE){
						muxDirty = true;
						break;
					}
				}
			}

			// If the mux is dirty or stale, we need to refresh it.
			if(muxDirty || muxStale){

				// Set the mux gpios
				gpio_set_level(MUX_PINS[muxIndex], 0);	// 0 = Enabled, 1 = Disabled

				// Loop through the channels initiating a refresh.
				for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex){

					// Get output
					output_t *output = muxOutputs[channelIndex];

					// Only refresh outputs that are enabled
					if (output->enable){

						// Update the output state.
						output->state = OUTPUT_REFRESH;

						// Initiate the refresh
						rmt_transmit(CHANNELS[channelIndex], ENCODERS[channelIndex], output->pointer, output->length, &tx_config);
					}
				}

				// Loop through the channels, completing the refresh and marking them done.
				for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex)
				{
					// Get output
					output_t *output = muxOutputs[channelIndex];

					// Wait for the refresh to complete, log a warning if it fails, but continue to the next channel.
					esp_err_t wait_err = rmt_tx_wait_all_done(CHANNELS[channelIndex], 50);
					if (wait_err != ESP_OK) {
						ESP_LOGW(TAG, "RMT wait failed for mux %u channel %u: %s",
						         (unsigned)(muxIndex + 1), (unsigned)channelIndex,
						         esp_err_to_name(wait_err));
					}

					// For refreshing outputs mark them done.
					if (output->state == OUTPUT_REFRESH){
						output->state = OUTPUT_DISPLAY;
					}
				}

				// Keep the data lines low long enough for the strips to latch this frame.
				esp_rom_delay_us(LATCH_TIME);

				// Disable the MUX, we are done with it.
				gpio_set_level(MUX_PINS[muxIndex], 1);	// 0 = Enabled, 1 = Disabled

				// Update the mux refresh age, so we know it has been refreshed.
				mux_refresh_age[muxIndex] = 0;

			} else {

				// If no refresh was initiated, increment the mux refresh age to track how long it has been since the last refresh.
			    mux_refresh_age[muxIndex]++;			
			}
		}
		
		// Allow flash operations
		spi_flash_op_unlock();
	}
}

// Sets all pixels to black, even when the stored output lengths may be wrong after power-up.
// The physical strip length may exceed the configured runtime value, so startup clear must be based
// on a conservative fixed value rather than the NVS output length.
void refresh_clear(){

    rmt_transmit_config_t tx_config = {
        .loop_count = 0, // no transfer loop
    };

    // Always clear the shared buffer so stale data cannot remain in memory.
    if (bufferLength > 0) {
        memset(bufferData, 0x00, bufferLength);
    }

    // Conservative startup clear size: if the actual physical strip is longer than the configured
    // output length, this still clears the extra pixels that were previously powered on.
    // Increase STARTUP_CLEAR_PIXELS in refresh.h if your installation can exceed 1000 pixels per output.
    const size_t blankLength = STARTUP_CLEAR_BYTES;
    uint8_t blankData[STARTUP_CLEAR_BYTES];
    memset(blankData, 0x00, sizeof(blankData));

    // Loop through the multiplexors
    for (uint8_t muxIndex = 0; muxIndex < output_muxCount; ++muxIndex){

        ESP_LOGI(TAG,"Clearing pixels mux: %d...", (muxIndex + 1) * 10);

        // Set the mux gpios
        gpio_set_level(MUX_PINS[muxIndex], 0);  // 0 = Enabled, 1 = Disabled

        // Clear all channels using the conservative blanking length. This is intentionally broader than
        // the runtime output length because the true physical strip length is not trusted at startup.
        for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex){
            rmt_transmit(CHANNELS[channelIndex], ENCODERS[channelIndex], blankData, blankLength, &tx_config);
        }

        // Wait for completion on all channels
        for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex){
            rmt_tx_wait_all_done(CHANNELS[channelIndex], 50);
        }

        // Disable the MUX, we are done with it.
        gpio_set_level(MUX_PINS[muxIndex], 1);  // 0 = Enabled, 1 = Disabled
    }
}