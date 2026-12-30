/*-------------------------------------------------------------------------
input.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <input.h>

static const char *TAG = "input";

// The inputs
uint8_t inputsLength = MAX_INPUT_COUNT;
input_t inputs[MAX_INPUT_COUNT];

// Initializes the inputs, then returns.
void input_start(){
	ESP_LOGI(TAG, "Starting Inputs...");

	// Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

    // Read the inputs length
    esp_err_t err = nvs_get_u8(nvsHandle, "inputsLength", &inputsLength);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    inputsLength = inputsLength < MAX_INPUT_COUNT ? inputsLength : MAX_INPUT_COUNT;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u8(nvsHandle, "inputsLength", inputsLength);
    
    ESP_LOGI(TAG,"Input Count: %d", inputsLength);

    // Loop through all the inputs setting defaults (for E1.31)
    uint8_t inputIndex = 0;
    for(inputIndex = 0; inputIndex < inputsLength - 1; ++inputIndex){

        // Initialize the input
        inputs[inputIndex].listener = INPUT_E131;
        inputs[inputIndex].length = 450;
        inputs[inputIndex].offset = 450 * inputIndex;
        inputs[inputIndex].listenerId = 10 + 10 * (inputIndex / 4) + (inputIndex % 4);
        inputs[inputIndex].outputsLength = 0;

        // Key property name
        char key[15];

        // Read/set the listener
        sprintf(key, "listener%d", inputIndex);
        uint8_t listener;
        err = nvs_get_u8(nvsHandle, key, &listener);
        assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
        if(err == ESP_OK) inputs[inputIndex].listener = listener;
        if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u8(nvsHandle, key, inputs[inputIndex].listener);

        // Read/Set the length
        sprintf(key, "length%d", inputIndex);
        uint16_t length;
        err = nvs_get_u16(nvsHandle, key, &length);    
        assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
        if(err == ESP_OK) inputs[inputIndex].length = length;
        if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, inputs[inputIndex].length);

        // Read/Set the offset
        sprintf(key, "offset%d", inputIndex);
        uint16_t offset;
        err = nvs_get_u16(nvsHandle, key, &offset);
        assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
        if(err == ESP_OK) inputs[inputIndex].offset = offset;
        if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, inputs[inputIndex].offset);

        // Read/Set the listener id
        sprintf(key, "listenerId%d", inputIndex);
        uint16_t listenerId;
        err = nvs_get_u16(nvsHandle, key, &listenerId);
        assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
        if(err == ESP_OK) inputs[inputIndex].listenerId = listenerId;
        if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, inputs[inputIndex].listenerId);

        // Calculate the last byte location
        inputs[inputIndex].end =  inputs[inputIndex].offset + inputs[inputIndex].length - 1;

        ESP_LOGI(TAG,"Found input id: %d listener: %d length: %d offset: %d", inputs[inputIndex].listenerId, inputs[inputIndex].listener, inputs[inputIndex].length, inputs[inputIndex].offset);
    }

    // Create input for DDP
    inputs[inputIndex].listener = INPUT_DDP;
    inputs[inputIndex].length = 15000;
    inputs[inputIndex].offset = 0;
    inputs[inputIndex].listenerId = 0;
    inputs[inputIndex].outputsLength = 0;

    // Key property name
    char key[15];

    // Read/set the listener
    sprintf(key, "listener%d", inputIndex);
    uint8_t listener;
    err = nvs_get_u8(nvsHandle, key, &listener);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    if(err == ESP_OK) inputs[inputIndex].listener = listener;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u8(nvsHandle, key, inputs[inputIndex].listener);

    // Read/Set the length
    sprintf(key, "length%d", inputIndex);
    uint16_t length;
    err = nvs_get_u16(nvsHandle, key, &length);    
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    if(err == ESP_OK) inputs[inputIndex].length = length;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, inputs[inputIndex].length);

    // Read/Set the offset
    sprintf(key, "offset%d", inputIndex);
    uint16_t offset;
    err = nvs_get_u16(nvsHandle, key, &offset);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    if(err == ESP_OK) inputs[inputIndex].offset = offset;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, inputs[inputIndex].offset);

    // Read/Set the listener id
    sprintf(key, "listenerId%d", inputIndex);
    uint16_t listenerId;
    err = nvs_get_u16(nvsHandle, key, &listenerId);
    assert(err == ESP_OK || err == ESP_ERR_NVS_NOT_FOUND);
    if(err == ESP_OK) inputs[inputIndex].listenerId = listenerId;
    if(err == ESP_ERR_NVS_NOT_FOUND) nvs_set_u16(nvsHandle, key, inputs[inputIndex].listenerId);

    // Calculate the last byte location
    inputs[inputIndex].end = inputs[inputIndex].offset + inputs[inputIndex].length - 1;

    // Commit any values.
    ESP_ERROR_CHECK(nvs_commit(nvsHandle));  

    ESP_LOGI(TAG,"Created input id: %d listener: %d length: %d offset: %d", inputs[inputIndex].listenerId, inputs[inputIndex].listener, inputs[inputIndex].length, inputs[inputIndex].offset);
    
    // Close nvs
	ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);
}