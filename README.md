# PixelController32

PixelController32 is an ESP-IDF firmware project for an ESP32-based pixel controller. It receives lighting data over Ethernet, maps that data into a shared RGB buffer, and drives multiplexed WS2812-style LED outputs.

The firmware is designed for a controller board with:

- An ESP32
- A W5500 SPI Ethernet adapter
- Up to six multiplexed output banks
- Four output channels per bank
- WS2812-style RGB LED strips or panels driven by ESP32 RMT

The software supports up to 24 output channels (`6 x 4`) and a 15,000-byte shared buffer (`5,000 RGB pixels`). The project header currently limits software multiplexers to six even though the hardware comments mention an eight-multiplexer board.

## How it works

The firmware starts the following major subsystems:

1. **HTTP server and web UI** — serves the configuration interface from a SPIFFS partition and exposes JSON settings APIs.
2. **Input configuration** — loads E1.31 and DDP input mappings from NVS.
3. **Output configuration** — loads mux/channel counts, offsets, lengths, and enabled states from NVS.
4. **Shared pixel buffer** — stores RGB bytes and maps input ranges and output ranges into the same data.
5. **Refresh task** — scans enabled outputs and sends changed pixel data to the configured RMT channels.
6. **Ethernet** — initializes the W5500 adapter and network interface.
7. **E1.31 listener** — receives UDP packets on port 5568.
8. **DDP listener** — receives UDP packets on port 4048.

The data flow is:

```text
E1.31 / DDP UDP packet
        |
        v
Listener task
        |
        v
Input mapping and shared RGB buffer
        |
        v
Output mapping
        |
        v
Refresh task / RMT encoder
        |
        v
Mux/channel LED output
```

The listener tasks run on ESP32 core 1. The refresh task is pinned to core 0. This keeps network packet handling separate from the continuous output refresh loop.

## Supported input protocols

### E1.31

The E1.31 listener binds UDP port 5568 and validates incoming ACN/E1.31 packets. Input entries can select a universe/listener ID, byte length, and offset into the shared buffer.

### DDP

The DDP listener binds UDP port 4048. It accepts DDP display packets containing RGB data and writes the packet data to the configured input range. The current implementation validates DDP version/type fields and supports 8-bit RGB data.

## Output model

Each output is identified by a mux and channel:

- Mux values map to output banks 1 through 6.
- Channel values map to channels 0 through 3.
- Each output has an enabled state, byte offset, and byte length.
- An output can overlap an input range; the buffer maps outputs to inputs so refreshes are triggered when input data changes.

The refresh component uses:

- RMT channels on GPIO 16, 17, 18, and 19
- Mux control GPIOs 21, 22, 23, 25, 26, 27, 32, and 33
- A 10 MHz RMT resolution
- WS2812-compatible bit timing
- A 50 microsecond latch time

The mux control GPIO list includes eight pins, but `MAX_MUX_COUNT` is currently six.

## Web configuration

The HTTP component serves a browser UI from the `www` SPIFFS partition. UI source is in `web/src`, third-party/generated library assets are in `web/lib`, and webpack builds the deployed files into the ignored `web/www` folder.

The web UI includes panels for:

- Device status and SDK/free-heap information
- WiFi and Ethernet setup
- Input count and listener mappings
- Output mux/channel count and output ranges
- Buffer settings
- Test/status controls

The HTTP API also exposes JSON settings endpoints under `/api/setting/*`, plus device and restart endpoints. See `http.rest` for REST Client examples.

The current `app_main()` startup calls `ethernet_start()` and has `wifi_start()` commented out. The WiFi component and WiFi settings UI/API still exist, but WiFi is not enabled by the current startup sequence.

## Project layout

```text
.
|-- CMakeLists.txt                  ESP-IDF project definition
|-- main/
|   |-- main.c                      Firmware startup and task creation
|   |-- CMakeLists.txt              Main component registration
|   `-- Kconfig.projbuild           Project configuration options
|-- components/
|   |-- buffer/                     Shared RGB buffer and input/output mapping
|   |-- ddpListener/                UDP DDP listener
|   |-- e1.31Listener/              UDP E1.31 listener
|   |-- encoder/                    RMT byte encoder
|   |-- ethernet/                   W5500 SPI Ethernet initialization
|   |-- http/                       HTTP server, settings APIs, and web UI
|   |-- input/                      Input definitions and NVS configuration
|   |-- output/                     Output definitions and NVS configuration
|   |-- refresh/                    RMT refresh task and mux switching
|   `-- wifi/                       WiFi component, currently not started by app_main
|-- web/
|   |-- package.json                Web UI npm build configuration
|   |-- package-lock.json           Locked web UI npm dependencies
|   |-- webpack.config.js           Webpack build configuration
|   |-- www/                        Generated deployed web output (ignored)
|   |-- src/
|   |   |-- index.html              Web UI HTML source
|   |   |-- favicon.ico             Web UI favicon source
|   |   `-- js/                     Web UI source JavaScript
|   `-- lib/
|       |-- css/                    Web UI CSS libraries
|       |-- js/                     Web UI JS libraries and generated bundle
|       `-- img/                    Web UI image assets
|-- kicad/                          Controller hardware designs
|-- notes/                          Protocol and implementation notes
|-- partitions.csv                  NVS, application, and SPIFFS partition layout
|-- sdkconfig.defaults              Project defaults for ESP32/W5500/build options
|-- http.rest                       REST Client API examples
`-- dependencies.lock               Locked managed component dependencies
```

## Build requirements

- ESP-IDF 6.0 or newer (`idf_component.yml` requires `idf >=6.0`)
- ESP32 target
- Node.js/npm for the web UI build
- A working ESP-IDF toolchain and environment
- `gzip` available to the build environment for SPIFFS web assets

The project uses managed components:

- `espressif/cjson`
- `espressif/w5500`

ESP-IDF Component Manager resolves those dependencies from `main/idf_component.yml`.

## Build and flash

From an ESP-IDF terminal at the project root:

```bash
# Install web UI build dependencies once
cd web
npm install
cd ../..

# Set the target if this workspace has not already been configured
idf.py set-target esp32

# Build firmware and web assets
idf.py build

# Flash and monitor; replace PORT with the ESP32 serial port
idf.py -p PORT flash monitor
```

The HTTP component's CMake build runs `npm run build` for the web UI. It then gzip-compresses `web/www` into the ignored `components/http/www` folder and creates the SPIFFS `www` partition image. The `www` partition is configured as a 2 MB SPIFFS partition in `partitions.csv`.

If `idf.py set-target esp32` changes the existing `sdkconfig`, review the target settings before flashing. The checked-in configuration is set up for ESP32 with a 4 MB flash, W5500 Ethernet, 240 MHz CPU, and a custom partition table.

## Configuration

Runtime settings are stored in NVS namespaces. The web UI/API can configure:

- WiFi credentials
- Ethernet DHCP/static address settings
- Buffer length
- Input count and E1.31/DDP mappings
- Output mux/channel count
- Output enable/offset/length values

Project-level defaults are in `sdkconfig.defaults` and `main/Kconfig.projbuild`. Hardware pin assignments are currently defined in:

- `components/ethernet/include/ethernet.h`
- `components/refresh/include/refresh.h`

The Kicad files under `kicad/` contain the controller hardware designs used with this firmware.

## Notes

- The firmware is intentionally hardware-specific. Changing the ESP32 board, W5500 wiring, mux board, or output pin assignments requires matching changes in the component headers and hardware.
- `main/main.c` currently starts Ethernet only. Enable `wifi_start()` and add the required WiFi/network behavior if the project should use WiFi at startup.
- The web UI source and generated `www` assets are both present. Edit `web/src/index.html`, `web/src/favicon.ico`, and source JavaScript under `web/src/js`. Static libraries and images belong in `web/lib/css`, `web/lib/js`, and `web/lib/img`. Run the npm/webpack build to regenerate `web/www/js/pixelcontroller.min.js` and build the deployed files into ignored `web/www`.
- The output struct has a name field, but `components/output/output.c` currently has name NVS read/write code commented out. Names therefore use the generated default `"Output N"` at runtime.
