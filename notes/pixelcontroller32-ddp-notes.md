# PixelController32-DDP project notes

## Scope
This note captures the ESP32-side findings for the E1.31/DDP LED controller. It intentionally excludes admin HTML/UI work.

## Key architecture
- The project uses a shared pixel buffer plus per-input mappings.
- Inputs are mapped to output ranges and the refresh task marks outputs dirty when new data arrives.
- Refresh runs with RMT and a muxing layer; each mux bank drives 4 outputs in parallel, then the mux is switched to the next bank.
- This makes the hot path primarily about total serial payload per refresh period, not bit-level diffing.

## Important findings
### 1) DDP/E1.31 packet safety
- Packet writes into the shared buffer must be range-clamped before memcpy.
- The incoming DDP offset and length fields are network-order quantities and should be converted with ntohl()/ntohs() on receive.
- Using htonl()/htons() on receive reverses the byte order and causes wrong offsets/lengths.
- A safe low-cost pattern is:
  - if offset >= input->length: return;
  - remaining = input->length - offset;
  - dataLength = min(packetLength, remaining);
  - memcpy only that many bytes.

### 2) Refresh timing model
- The board is intended to support up to 8 mux banks × 4 outputs per bank.
- The 4 RMT channels on one bank run in parallel; they are not serialized.
- For a 50 ms refresh window, the theoretical peak for an 8-bank design is approximately:
  - 208 LEDs/output at 8 mux banks, ignoring overhead
  - total theoretical max: about 6,656 LEDs across 32 outputs
- A practical working target is about 140–160 LEDs/output, which corresponds to roughly 4,500–5,000 total LEDs across the board.
- The current shared buffer size of 5000 pixels is therefore consistent with a practical design target rather than the absolute theoretical ceiling.
- For a smaller configuration such as 2 mux banks, 300 LEDs/output remains comfortably within the 50 ms budget.

### 3) Full resend vs diffing
- For WS2811/WS2812 data, sending the full dirty output is the correct and usually cheaper strategy.
- Bit-diffing or scanning for the furthest dirty LED adds CPU work and is not normally worth it on ESP32 unless frame changes are extremely sparse and output sizes are very large.

### 4) Main risk areas
- Misinterpreted network byte order on DDP/E1.31 receive paths.
- Offset/length overflow or invalid range writes into the shared buffer.
- Flash/NVS work blocking or contending with the refresh loop.
- RMT refresh still depending on total serial payload across banks.

## Files to review for the hot path
- main/main.c
- components/input/input.c
- components/output/output.c
- components/buffer/buffer.c
- components/refresh/refresh.c
- components/e1.31Listener/e1.31Listener.c
- components/ddpListener/ddpListener.c

## Notes on packet processing
- Query packets should be handled separately from data packets.
- Data packets should be length-limited and offset-clamped before writing.
- Only call buffer_setOutputsForUpdate() when the packet carries a valid push/update trigger.
- Refresh semaphores should be signaled only when a valid output region is actually updated.

## Confirmed runtime configuration
- Runtime mux/output configuration is stored in NVS and read at startup into the output structures.
- The board is intended to support up to 8 mux banks × 4 outputs, but the actual active count is configuration-dependent and may be lower per build.
- Output lengths are not guaranteed to be identical across all banks; some banks may vary.
- The refresh interval is typically 50 ms in normal operation, but a shorter 20 ms mode is also used in some cases and knowingly reduces the number of LEDs that can be driven safely.
- Active outputs vary by pattern and runtime configuration; not every output is necessarily refreshed on every cycle.
- The DDP/E1.31 sender-side protocol is expected to use the correct byte order and payload semantics.

## Current working assumption
- The controller is valid as a near-real-time LED refresh controller for up to 8 mux banks × 4 outputs at 50 ms refresh windows.
- The absolute theoretical ceiling is approximately 208 LEDs/output on the full 8-bank board, or about 6,656 total LEDs.
- A practical working design target is closer to 140–160 LEDs/output, which matches the current 5000-pixel buffer sizing.
- The main issue is not the multiplexor concept itself; it is buffer safety and timing budget under full-load conditions.
- Actual per-install performance depends on runtime NVS configuration, per-output LED counts, and how many outputs are active in a given refresh cycle.
