/*-------------------------------------------------------------------------
buffer.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <buffer.h>

static const char *TAG = "buffer";

// The buffer
uint16_t bufferLength = MAX_PIXEL_COUNT * PIXEL_SIZE;
uint8_t bufferData[MAX_PIXEL_COUNT * PIXEL_SIZE];

// Refresh Semaphores
SemaphoreHandle_t refresh_sem;     // Waits for data

// Initializes the buffer, then returns.
void buffer_start(){
	ESP_LOGI(TAG, "Starting Buffer...");

	// Create the refresh semaphore
	refresh_sem = xSemaphoreCreateBinary();

	// Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

    // Read the buffer length, limit the value
    esp_err_t err = nvs_get_u16(nvsHandle, "bufferLength", &bufferLength);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
	bufferLength = bufferLength < MAX_BUFFER_LENGTH ? bufferLength : MAX_BUFFER_LENGTH;

	// Initialize the data
	buffer_clearAll();

	ESP_LOGI(TAG,"Buffer data array created length %d", bufferLength);

	ESP_LOGI(TAG,"Mapping buffers to inputs...");
	for(uint8_t inputIndex = 0; inputIndex < inputsLength; ++inputIndex)
	{
		inputs[inputIndex].pointer = &bufferData[inputs[inputIndex].offset];
		ESP_LOGD(TAG,"Mapped input id: %d to buffer position: %p", inputIndex, inputs[inputIndex].pointer);
	}

	ESP_LOGI(TAG,"Mapping buffers to outputs...");
	for(uint8_t outputIndex = 0; outputIndex < outputsLength; ++outputIndex)
	{
		outputs[outputIndex].pointer = &bufferData[outputs[outputIndex].offset];
		ESP_LOGD(TAG,"Mapped output id: %d to buffer position: %p", outputIndex, outputs[outputIndex].pointer);
	}

    ESP_LOGI(TAG,"Mapping outputs to inputs...");
	for(uint8_t inputIndex = 0; inputIndex < inputsLength; inputIndex++)
	{
		// Only map inputs that are enabled
		if (inputs[inputIndex].listener != INPUT_NA){

			// Loop through all the outputs checking for a match
			for (uint8_t outputIndex = 0; outputIndex < outputsLength; outputIndex++){
			
				// Only map an output if it's enabled
				if (outputs[outputIndex].enable){

					// If outputStart is before inputEnd AND if outputEnd is after inputStart
					// then the output is contained within the input
					if(outputs[outputIndex].offset <= inputs[inputIndex].end && outputs[outputIndex].end >= inputs[inputIndex].offset){
						
						inputs[inputIndex].outputs[inputs[inputIndex].outputsLength] = &outputs[outputIndex];

						uint8_t outputId = (outputs[outputIndex].mux * 10 + 10) + outputs[outputIndex].channel;
						ESP_LOGI(TAG,"Mapped output id: %d to input id: %d; Input %d - %d; Output %d - %d", outputId, inputIndex, inputs[inputIndex].offset, inputs[inputIndex].end, outputs[outputIndex].offset, outputs[outputIndex].end);
				
						inputs[inputIndex].outputsLength++;
					}
				}
			}
		}
	}

    // Close
	ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);
}

// Zero out data array
void buffer_clearAll(){ 

	// Clear the data array
	memset(bufferData, 0x00, bufferLength);

	// Update output state for all outputs
	for (uint8_t outputIndex = 0; outputIndex < outputsLength; outputIndex++){
		outputs[outputIndex].state = OUTPUT_UPDATE;
	}

	// Let the refresh know we have data
	xSemaphoreGive(refresh_sem);
}

// Set all pixels to a specific value
void buffer_setColor(const uint8_t* color){

	buffer_setRepeat(color, PIXEL_SIZE);
}

// Set repeating data array
void buffer_setRepeat(const uint8_t* data, const uint16_t dataLength)
{
    uint16_t offset;
    uint16_t byteIndex;

	// Set the pattern until a full set of data cannot be copied.
	offset = 0;
	while(offset + dataLength < bufferLength){

	    // Copy the data to the buffer
	    memcpy(bufferData + offset, data, dataLength);

	    // Increment the current buffer pointer
	    offset += dataLength;
	}

	// Check to see if there is still a partial pattern to fill, if so fill it byte by byte
	byteIndex = 0;
	while(offset + byteIndex < bufferLength){
		memset(bufferData + offset + byteIndex, data[byteIndex], 1);
		byteIndex++;
	}
	
	// Update output state for all outputs
	for (uint8_t outputIndex = 0; outputIndex < outputsLength; outputIndex++){
		outputs[outputIndex].state = OUTPUT_UPDATE;
	}

	// Let the refresh know we have data
	xSemaphoreGive(refresh_sem);
}

// Set output state from input
void IRAM_ATTR buffer_setOutputsForUpdate(const input_t* input){

    for(uint8_t outputIndex = 0; outputIndex < input->outputsLength; outputIndex++)
    {
		if(input->outputs[outputIndex]->state == OUTPUT_UPDATE) ESP_LOGW(TAG,"Output refreshing before display. mux: %d channel: %d state %d ", input->outputs[outputIndex]->mux, input->outputs[outputIndex]->channel, input->outputs[outputIndex]->state);
        
		// Set the state
		input->outputs[outputIndex]->state = OUTPUT_UPDATE;
    }
}