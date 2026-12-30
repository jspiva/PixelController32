/*-------------------------------------------------------------------------
output.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <output.h>

static const char *TAG = "output";

// The outputs
uint8_t outputsLength = MAX_MUX_COUNT * MAX_CHANNEL_COUNT;
output_t outputs[MAX_MUX_COUNT * MAX_CHANNEL_COUNT];
char* outputConfig;

// Lookup output by mux/channel
output_t *outputLookup[MAX_MUX_COUNT][MAX_CHANNEL_COUNT];

// Multiplexor count
uint8_t output_muxCount = MAX_MUX_COUNT;

// Channel count
uint8_t output_channelCount = MAX_CHANNEL_COUNT;

// Initializes the outputs, then returns.
void output_start(){
	ESP_LOGI(TAG, "Starting Outputs...");

    // Create some local variables
    esp_err_t err;

	// Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

    // Read the mux count, limit the value
    err = nvs_get_u8(nvsHandle, "muxCount", &output_muxCount);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    output_muxCount = output_muxCount < MAX_MUX_COUNT ? output_muxCount : MAX_MUX_COUNT;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u8(nvsHandle, "muxCount", output_muxCount);

    // Read the channel count, limit the value
    err = nvs_get_u8(nvsHandle, "channelCount", &output_channelCount);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    output_channelCount = output_channelCount < MAX_CHANNEL_COUNT ? output_channelCount : MAX_CHANNEL_COUNT;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u8(nvsHandle, "channelCount", output_channelCount);

    // Validate all of the output multiplexor/channel data exists, if not add it
	// Loop through the multiplexors
    uint8_t outputIndex = 0;
    for (uint8_t muxIndex = 0; muxIndex < output_muxCount; ++muxIndex)
    {
        // Loop through the channels
        for (uint8_t channelIndex = 0; channelIndex < output_channelCount; ++channelIndex)
        {
            // Determine the output id
            uint8_t id = (muxIndex * 10 + 10) + channelIndex;

            // Reference from lookups
            outputLookup[muxIndex][channelIndex] = &outputs[outputIndex];

			// Initialize the output
            outputs[outputIndex].mux = muxIndex;
            outputs[outputIndex].channel = channelIndex;
            outputs[outputIndex].state = OUTPUT_DISPLAY;
            outputs[outputIndex].offset = outputIndex * 450;
            outputs[outputIndex].length = 450;
            outputs[outputIndex].enable = false;
            snprintf(outputs[outputIndex].name, sizeof(outputs[outputIndex].name), "Output %d", muxIndex);
            
            // Key property name
            char key[15];

            // Read/Set the name
            sprintf(key, "name%d", id);
            char name[64] = {0}; // Initialize to empty string
            size_t nameSize;
            err = nvs_get_str(nvsHandle, key, name, &nameSize);
            assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
            //if(err == ESP_OK) {
            //    snprintf(outputs[outputIndex].name, sizeof(outputs[outputIndex].name) - 1, name);
            //    outputs[outputIndex].name[sizeof(outputs[outputIndex].name) - 1] = '\0'; // Ensure null termination
            //}
            //if(err == ESP_ERR_NVS_NOT_FOUND) {
            //    nvs_set_str(nvsHandle, key, outputs[outputIndex].name);
            //}

            // Read/Set the offset
            sprintf(key, "offset%d", id);
            uint16_t offset;
            err = nvs_get_u16(nvsHandle, key, &offset);
            assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
            if(err == ESP_OK) outputs[outputIndex].offset = offset;
            if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, outputs[outputIndex].offset);

            // Read/Set the length
            sprintf(key, "length%d", id);
            uint16_t length;
            err = nvs_get_u16(nvsHandle, key, &length);  
            assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
            if(err == ESP_OK) outputs[outputIndex].length = length;  
            if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, outputs[outputIndex].length);

            // Read/Set the enable
            sprintf(key, "enable%d", id);
            uint8_t enable = 1; // Default to true
            err = nvs_get_u8(nvsHandle, key, &enable);
            assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
            if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u8(nvsHandle, key, enable);
            if (enable == 1) outputs[outputIndex].enable = true;

            ESP_LOGI(TAG,"Found output: %d offset: %d length: %d", id, outputs[outputIndex].offset, outputs[outputIndex].length);

            // Calculate the last byte location
            outputs[outputIndex].end =  outputs[outputIndex].offset + outputs[outputIndex].length - 1;

            // Increment the output index.
            outputIndex++;
        }
    } 

    // Commit any values.
    ESP_ERROR_CHECK(nvs_commit(nvsHandle));   

    // Calculate the outputs length
    outputsLength = output_muxCount * output_channelCount;

	ESP_LOGI(TAG,"Output Channel Count: %d", output_channelCount);
	ESP_LOGI(TAG,"Output Mux Count: %d", output_muxCount);
    ESP_LOGI(TAG,"Output Count: %d", outputsLength);

    // Close nvs
	ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);
}