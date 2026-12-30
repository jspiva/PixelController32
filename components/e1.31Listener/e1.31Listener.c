/*-------------------------------------------------------------------------
e1.31Listener.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <e1.31Listener.h>

#define E131_PORT 5568

static const char *TAG = "e131listener";
static const uint8_t ACN_ID[12] = { 0x41, 0x53, 0x43, 0x2d, 0x45, 0x31, 0x2e, 0x31, 0x37, 0x00, 0x00, 0x00 };
static const uint32_t VECTOR_ROOT = 4;
static const uint32_t VECTOR_FRAME = 2;
static const uint8_t VECTOR_DMP = 2;

static e131_packet_t* packet; 

// Check packet for any error which may invalidate it as a e1.31 packet.
static e131_error_t IRAM_ATTR validate(e131_packet_t packet) {
    if (memcmp(packet.acn_id, ACN_ID, sizeof(packet.acn_id))){
    	ESP_LOGE(TAG,"Packet error: Invalid ACN_ID.");
        return E131_ERROR_ACN_ID;
	}
    if (htonl(packet.root_vector) != VECTOR_ROOT){
    	ESP_LOGE(TAG,"Packet error: Invalid vector root.");
        return E131_ERROR_VECTOR_ROOT;
	}
    if (htonl(packet.frame_vector) != VECTOR_FRAME){
    	ESP_LOGE(TAG,"Packet error: Invalid vector frame.");
        return E131_ERROR_VECTOR_FRAME;
	}
    if (packet.dmp_vector != VECTOR_DMP){
    	ESP_LOGE(TAG,"Packet error: Invalid vector dump.");
        return E131_ERROR_VECTOR_DMP;
	}
    return E131_ERROR_NONE;
}

// Starts and maintains the socket, then calls the run.
void e131Listener_start(void *pvParameters){
	ESP_LOGI(TAG, "Starting Listener...");

	// Open nvs for reading
	ESP_LOGI(TAG,"Opening nvs namespace: %s", TAG);
    nvs_handle_t nvsHandle;
    ESP_ERROR_CHECK(nvs_open(TAG, NVS_READWRITE, &nvsHandle));

	// Create the packet the network we will read the network data into.
	packet = malloc(sizeof *packet);

    // Close
	ESP_LOGI(TAG,"Closing nvs namespace: %s", TAG);
    nvs_close(nvsHandle);

    // Maintain the socket
    while(true){
    	ESP_LOGI(TAG, "Opening Socket...");

    	struct sockaddr_in dest_addr;
        dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
        dest_addr.sin_family = AF_INET;
        dest_addr.sin_port = htons(E131_PORT);

        // Create the socket
        int socketId = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (socketId >= 0) {

            ESP_LOGI(TAG, "Socket created.");

            // Bind the socket to the port
            ESP_LOGI(TAG, "Binding Socket...");
            int err = bind(socketId, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
            if (err == 0) {

                ESP_LOGI(TAG, "Socket bound, port %d", E131_PORT);

                // Listen for packets
                e131Listener_run(socketId);

            } else {
                ESP_LOGE(TAG, "Socket unable to bind: errno %d", errno);
            }

        } else {
        	ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
        }

        // If we made it here, Check the socket
        if (socketId >= 0) {
            ESP_LOGE(TAG, "Shutting down socket and restarting...");
            shutdown(socketId, 0);
            close(socketId);
        }
    }
}

// Listener, continuous loop reading the socket for additional data.
// The read step contains an internal yield, so no yield exists.
// Errors are logged but not tracked.
void IRAM_ATTR e131Listener_run(int socketId){

	int socketLength = 0;

    // Listen for data
	while(true)
    {
		// Clear the packet data to keep from any possible bleed
		memset(packet, 0, sizeof(*packet));

		// Read the data into the raw packet
        socketLength = read(socketId, packet->raw, sizeof(packet->raw) - 1);

        // Check for a zero length packet
        if(socketLength == 0){
        	break;
        } else if(socketLength < 0){
            ESP_LOGE(TAG, "UDP read failed: errno %d", errno);
            break;
        } else {

        	// Check for a valid packet
            if (validate(*packet) == E131_ERROR_NONE)
            {
            	uint16_t id = ntohs(packet->universe);
                uint16_t length = ntohs(packet->length);
                //ESP_LOGI(TAG,"E1.31 Id: %d, Length: %d", id, length);

                const size_t actualPayloadLength = (size_t)socketLength;
                const size_t expectedPayloadLength = 38U + (size_t)length;
                if (actualPayloadLength != expectedPayloadLength) {
                    ESP_LOGW(TAG, "Rejected E1.31 packet: actual payload length %u does not match declared length %u (expected %u)",
                             (unsigned)actualPayloadLength,
                             (unsigned)length,
                             (unsigned)expectedPayloadLength);
                    continue;
                }

                // Find the input
                uint8_t inputIndex;
                bool inputFound = false;
                for(inputIndex = 0; inputIndex < inputsLength; inputIndex++)
                {

                    if(inputs[inputIndex].listener == INPUT_E131 && inputs[inputIndex].listenerId == id)
                    {
                        inputFound = true;
                        break;
                    }
                }

				// Validate we found a matching input
				if(inputFound)
                {
                	// Check sequence number
					// Should the sequence number be validated?	
                	//uint8_t sequence = htons(packet->sequence_number);
					//inputs[inputIndex].packetSequence = sequence;
							
					// Limit the data length to the input length (MIN)
					size_t dataLength = (((length)<(inputs[inputIndex].length))?(length):(inputs[inputIndex].length));

					// Copy the data into position
					memcpy(inputs[inputIndex].pointer, packet->data, dataLength);		

					// Set output state associated to the input for update
                    buffer_setOutputsForUpdate(&inputs[inputIndex]);

                    // Let the refresh know we have data
					xSemaphoreGive(refresh_sem);
				}
            }
        }
	}
}