/*-------------------------------------------------------------------------
ddpListener.c for PixelController32
Written by Jason M Spiva.
-------------------------------------------------------------------------*/

#include <ddpListener.h>

#define DDP_PORT 4048

#define DDP_HEADER_LEN 10   // 1(flags1) + 1(flags2) + 1(type) + 1(id) + 4(offset) + 2(length)
#define DDP_MAX_DATALEN (480*3)   // fits nicely in an ethernet packet

#define DDP_FLAGS1_VER     0xc0   // version mask
#define DDP_FLAGS1_VER1    0x40   // version=1
#define DDP_FLAGS1_PUSH    0x01
#define DDP_FLAGS1_QUERY   0x02
#define DDP_FLAGS1_REPLY   0x04
#define DDP_FLAGS1_STORAGE 0x08
#define DDP_FLAGS1_TIME    0x10

#define DDP_TYPE_CUSTDEF   0x80
#define DDP_TYPE_RES	   0x40
#define DDP_TYPE_DATATYPE  0x38
#define DDP_TYPE_SIZE	   0x07

#define DDP_ID_DISPLAY       1
#define DDP_ID_CONFIG      250
#define DDP_ID_STATUS      251

static const char *TAG = "ddplistener";

static ddp_packet_t* packet;

// Check packet for any error which may invalidate it as a ddp packet.
static ddp_error_t IRAM_ATTR validate(ddp_packet_t packet) {
	if((packet.flags1 & DDP_FLAGS1_VER) != DDP_FLAGS1_VER1){
    	ESP_LOGE(TAG,"Packet error: Invalid version.");
        return DDP_ERROR_VERSION;
	}
	if((packet.flags1 & DDP_FLAGS1_STORAGE) != 0x00){
		ESP_LOGE(TAG,"Packet error: Storage redisplay not supported.");
		return DDP_ERROR_STORAGE;
	}
	if((packet.flags1 & DDP_FLAGS1_REPLY) != 0x00){
		ESP_LOGE(TAG,"Packet error: Reply not supported.");
		return DDP_ERROR_REPLY;
	}
	//if((packet.flags1 & DDP_FLAGS1_QUERY) != 0x00){
	//	ESP_LOGE(TAG,"Packet error: Query not supported.");
	//	return DDP_ERROR_QUERY;
	//}
	if((packet.type & DDP_TYPE_CUSTDEF) != 0x00){
		ESP_LOGE(TAG,"Packet error: Customer type definition not supported.");
		return DDP_ERROR_CUSTTYPEDEF;
	}
	if((packet.type & DDP_TYPE_RES) != 0x00){
		ESP_LOGE(TAG,"Packet error: Type reserved field must not be set.");
		return DDP_ERROR_CUSTRES;
	}
	if((packet.type & DDP_TYPE_DATATYPE) != 0x08 && (packet.type & DDP_TYPE_DATATYPE) != 0x00){
		ESP_LOGE(TAG,"Packet error: Only RGB supported.");
		return DDP_ERROR_DATATYPE;
	}
	if((packet.type & DDP_TYPE_SIZE) != 0x03 && (packet.type & DDP_TYPE_SIZE) != 0x01 && (packet.type & DDP_TYPE_SIZE) != 0x00){
		ESP_LOGE(TAG,"Packet error: Only 8 bit per pixel supported.");
		return DDP_ERROR_TYPESIZE;
	}
    return DDP_ERROR_NONE;
}

// Starts and maintains the socket, then calls the run.
void ddpListener_start(void *pvParameters){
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
        dest_addr.sin_port = htons(DDP_PORT);

        // Create the socket
        int socketId = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (socketId >= 0) {

            ESP_LOGI(TAG, "Socket created.");

            // Bind the socket to the port
            ESP_LOGI(TAG, "Binding Socket...");
            int err = bind(socketId, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
            if (err == 0) {

                ESP_LOGI(TAG, "Socket bound, port %d", DDP_PORT);

                // Listen for packets
                ddpListener_run(socketId);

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

// Continuous loop reading from the socket for incoming data.
// Reads data into a central buffer and processes it.
// The read operation contains an internal yield, so no yield exists in this loop.
// Errors are logged but not tracked.
void IRAM_ATTR ddpListener_run(int socketId) {

    // Find the matching input index
    uint8_t inputIndex;
    bool inputFound = false;
    for (inputIndex = 0; inputIndex < inputsLength; inputIndex++) {
        if (inputs[inputIndex].listener == INPUT_DDP) {
            inputFound = true;
            break;
        }
    }

    // Listen for data
    while (inputFound) {

        // Clear the packet data to prevent any possible data bleed
        memset(packet, 0, sizeof(*packet));

        struct sockaddr_in source_addr;
        socklen_t source_addr_len = sizeof(source_addr);

        // Read the data into the raw packet and capture the sender's address
        int packetLength = recvfrom(socketId, packet->raw, sizeof(packet->raw), 0, (struct sockaddr *)&source_addr, &source_addr_len);

        // Check packet length
        if(packetLength > 0){

            // Check for a valid packet
            if (validate(*packet) == DDP_ERROR_NONE) {

                // Handle query packets
                if((packet->flags1 & DDP_FLAGS1_QUERY) != 0x00){
                    process_query(socketId, packet, &inputs[inputIndex], &source_addr);  // Process the valid query packet
                } else {

                    // Calculate the actual payload length after the DDP header.
                    size_t payloadLength = (size_t)packetLength > DDP_HEADER_LEN ? (size_t)packetLength - DDP_HEADER_LEN : 0;
                    uint16_t declaredLength = ntohs(packet->length);

                    // Reject packets whose actual payload does not match the declared length.
                    if (payloadLength != declaredLength) {
                        ESP_LOGW(TAG, "Rejected DDP packet: actual payload length %u does not match declared length %u", (unsigned)payloadLength, (unsigned)declaredLength);
                        continue;
                    }

                    // Ensure payload length does not exceed data buffer size 
                    if (payloadLength > sizeof(packet->data)) { payloadLength = sizeof(packet->data); }

                    // Should probably check byte 3 = 1 for default display, but don't know if FPP sends this bit.
                    process_packet(packet, &inputs[inputIndex], payloadLength);  // Process the valid packet
                }
                
            }

        } else if (packetLength == 0) {
            break;  // Break the loop if zero-length packet is received
        } else {

            // For a negative packet length log an error.
            ESP_LOGE(TAG, "UDP read failed: errno %d", errno);
            break;  
        }
    }
}

// Process a valid query packet
void inline IRAM_ATTR process_query(int socketId, ddp_packet_t *packet, input_t *input, struct sockaddr_in *source_addr) {

    // Determine what is being queried
    switch (packet->id){
        case DDP_ID_CONFIG: {
            // Generate JSON configuration response
            cJSON *root = cJSON_CreateObject();
            cJSON *config = cJSON_CreateObject();
            
            // Get current IP configuration
            esp_netif_ip_info_t ip_info;
            esp_netif_get_ip_info(esp_netif_get_handle_from_ifkey("WIFI_STA_DEF"), &ip_info);
            
            char ip_str[16], nm_str[16], gw_str[16];
            snprintf(ip_str, sizeof(ip_str), IPSTR, IP2STR(&ip_info.ip));
            snprintf(nm_str, sizeof(nm_str), IPSTR, IP2STR(&ip_info.netmask));
            snprintf(gw_str, sizeof(gw_str), IPSTR, IP2STR(&ip_info.gw));
            
            cJSON_AddStringToObject(config, "ip", ip_str);
            cJSON_AddStringToObject(config, "nm", nm_str);
            cJSON_AddStringToObject(config, "gw", gw_str);
            
            // Add ports array (example with one default output port)
            cJSON *ports_array = cJSON_CreateArray();
            cJSON *port_obj = cJSON_CreateObject();
            cJSON_AddNumberToObject(port_obj, "port", 1);
            cJSON_AddNumberToObject(port_obj, "ts", 0);
            cJSON_AddNumberToObject(port_obj, "l", 0);  // Number of lights (customize)
            cJSON_AddNumberToObject(port_obj, "ss", 0);  // Starting slot
            cJSON_AddItemToArray(ports_array, port_obj);
            cJSON_AddItemToObject(config, "ports", ports_array);
            
            cJSON_AddItemToObject(root, "config", config);
            
            // Convert JSON to string
            char *json_str = cJSON_Print(root);
            int json_len = strlen(json_str);
            
            // Build DDP response packet
            ddp_packet_t response = {0};
            response.flags1 = DDP_FLAGS1_VER1 | DDP_FLAGS1_REPLY | DDP_FLAGS1_PUSH;
            response.flags2 = 0;
            response.type = 0;
            response.id = DDP_ID_CONFIG;
            response.offset = 0;
            response.length = htons(json_len);
            
            // Copy JSON data into packet
            memcpy(response.data, json_str, json_len);
            
            // Send response back to sender
            int response_len = DDP_HEADER_LEN + json_len;
            int ret = sendto(socketId, response.raw, response_len, 0, 
                            (struct sockaddr *)source_addr, sizeof(*source_addr));
            
            if (ret > 0) {
                ESP_LOGI(TAG, "Sent DDP Config response (%d bytes)", ret);
            } else {
                ESP_LOGE(TAG, "Failed to send DDP Config response: errno %d", errno);
            }
            
            // Cleanup
            free(json_str);
            cJSON_Delete(root);
            break;
        }
        case DDP_ID_STATUS:

            // Generate JSON status response
            cJSON *root = cJSON_CreateObject();
            cJSON *status = cJSON_CreateObject();
            
            // Add device information (customize as needed)
            cJSON_AddStringToObject(status, "man", "PixelController32");
            cJSON_AddStringToObject(status, "mod", "ESP32-DDP");
            cJSON_AddStringToObject(status, "ver", esp_get_idf_version());

            // Get MAC address for the response hint
            uint8_t mac[6];
            esp_read_mac(mac, ESP_MAC_WIFI_STA);
            char mac_str[18];
            snprintf(mac_str, sizeof(mac_str), "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            cJSON_AddStringToObject(status, "mac", mac_str);

            // Add optional support flags
            cJSON_AddBoolToObject(status, "push", true);
            cJSON_AddBoolToObject(status, "ntp", false);
            
            cJSON_AddItemToObject(root, "status", status);

            // Convert JSON to string
            char *json_str = cJSON_Print(root);
            int json_len = strlen(json_str);
            
            // Build DDP response packet
            ddp_packet_t response = {0};
            response.flags1 = DDP_FLAGS1_VER1 | DDP_FLAGS1_REPLY | DDP_FLAGS1_PUSH;
            response.flags2 = 0;
            response.type = 0;
            response.id = DDP_ID_STATUS;
            response.offset = 0;
            response.length = htons(json_len);
            
            // Copy JSON data into packet
            memcpy(response.data, json_str, json_len);
            
            // Send response back to sender
            int response_len = DDP_HEADER_LEN + json_len;
            int ret = sendto(socketId, response.raw, response_len, 0, 
                            (struct sockaddr *)source_addr, sizeof(*source_addr));
            
            if (ret > 0) {
                ESP_LOGI(TAG, "Sent DDP Status response (%d bytes)", ret);
            } else {
                ESP_LOGE(TAG, "Failed to send DDP Status response: errno %d", errno);
            }
            
            // Cleanup
            free(json_str);
            cJSON_Delete(root);
            break;

        default:
        
    }
}

/// Process a valid packet by finding its proper location in the buffer
/// and copying the data into the buffer. If data is complete, signal for update.
/// <param name="packet"></param>
/// <param name="input"></param>
/// <param name="receivedLength">Actual UDP payload length after the DDP header</param>
void inline IRAM_ATTR process_packet(ddp_packet_t *packet, input_t *input, size_t receivedLength) {

    //ESP_LOGD(TAG, "DDP raw: flags1=%02x flags2=%02x type=%02x id=%u off=%u len=%u ilen=%d",
         //packet->flags1, packet->flags2, packet->type, packet->id,
         //(unsigned)ntohl(packet->offset), (unsigned)ntohs(packet->length), input->length);

    uint32_t offset = ntohl(packet->offset);  // Convert offset to host byte order
    uint16_t statedLength = ntohs(packet->length);  // Convert length to host byte order

    if (receivedLength > sizeof(packet->data)) {
        receivedLength = sizeof(packet->data);
    }

    if (statedLength != receivedLength) {
        ESP_LOGW(TAG, "Rejected DDP packet in process_packet: declared length %u does not match received payload length %u", (unsigned)statedLength, (unsigned)receivedLength);
        return;
    }

    // Only process packets that are within the bounds of the input length
    if (offset < input->length) {

        // Limit the data length to the max buffer length (MIN)
        uint32_t remaining = input->length - offset;
        size_t dataLength = (statedLength > remaining) ? remaining : statedLength;

        if (dataLength > 0) {
            // Log the packet
            //ESP_LOGD(TAG, "Processing DDP packet: offset=%u, length=%u", offset, length);

            // Copy the packet data into the buffer at the correct location
            memcpy(&bufferData[input->offset + offset], packet->data, dataLength);
        }
    }

    // If the packet has the PUSH flag set, mark the associated output for update
    if ((packet->flags1 & DDP_FLAGS1_PUSH) == 0x01) { 

        // Set the output state for update 
        buffer_setOutputsForUpdate(input);  

        // Signal that a refresh is required
        xSemaphoreGive(refresh_sem);
    }
}