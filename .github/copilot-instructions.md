# Copilot instructions — SplitFlap (RP2350 / Pico 2W)

Purpose: help AI coding agents be productive quickly in this repository.

- Project type: C++23 firmware targeting the Raspberry Pi Pico 2W (RP2350) using the Pico SDK and CMake.
- Primary build: `cmake -S . -B build && cmake --build build` (produces ELF/UF2 in `build/`). See `CMakeLists.txt`.

Quick architecture summary
- Boot / init: `main.cpp` initializes hardware, loads `config.json` (via `Creator::splitflap`) and launches `loopServer` on core 1 and `loopFlap` on core 0.
- Display model: `SplitFlap.cpp` / `SplitFlap.h` implement the in-memory model for flaps and sections. `DisplayArbiter.cpp` handles priorities and virtual display sections.
- Scheduling: `Conductor.cpp` wraps `libcron` + a delayed-message priority queue and exposes `schedule()` and `tick()` used by the display flow.
- I/O/Motor abstraction: `ShiftRegister.cpp` + `shift_register.pio` (PIO source) for outputs, `StepperMotor.cpp` for motor behavior, input `Mux` wrappers are driven from `config.json`.
- Networking: `MqttManager.cpp` manages MQTT + Home Assistant integration; `pico_cyw43_arch_lwip_poll` and `pico_lwip_mqtt` are linked in `CMakeLists.txt`.

Important repo conventions and gotchas (do not change lightly)
- Many decisions are JSON-driven: `Creator::splitflap(FILE)` (called from `main.cpp`) constructs all objects from `config.json`. When changing runtime wiring, update `config.json` or `Creator.cpp` rather than hard-coding construction elsewhere.
- Several implementation files are included directly from `main.cpp` (e.g. `#include "SplitFlap.cpp"`, `flap.cpp`). Do NOT blindly refactor those into headers without verifying build implications — this project mixes direct-include patterns with CMake-listed sources.
- PIO usage: `CMakeLists.txt` uses `pico_generate_pio_header` to generate `shift_register.pio.h`. Avoid editing generated headers; change `shift_register.pio` and re-run CMake.
- Concurrency: code uses `pico_multicore`, `pico_sync` and custom mutex helpers (`mutex_fix.h`). Respect `mutex_enter_blocking()` / `mutex_exit()` calls when modifying shared state.

Build / flash / debug hints
- Build (from repo root):
  ```bash
  cmake -S . -B build
  cmake --build build -j
  ```
- Flashing: build produces `.uf2`/`.bin` in `build/` — copy the UF2 to the Pico USB mass storage or use `picotool` (repo contains a picotool subbuild under `build/_deps/picotool-*`).
- Enable stdio: `CMakeLists.txt` has commented options `pico_enable_stdio_usb` / `pico_enable_stdio_uart` — toggle these when you need USB serial logs.
- Debugging: logic runs across two cores; run-time issues often appear as race conditions. Use the AON timer sync helper in `Conductor.cpp` and check `loopFlap` / `loopServer` core separation in `main.cpp` when debugging timing.

Patterns and examples (copyable)
- Scheduling a repeating cron task (see `Conductor.cpp`):
  ```cpp
  conductor->schedule("0 * * * * *", [](const libcron::TaskInformation &ti){ /* callback */ });
  ```
- Posting a display message (see `main.cpp` usage):
  ```cpp
  auto msg = std::make_shared<DisplayMessage>("^", "HELLO", 1, 30);
  splitFlaps->display(0, msg);
  ```
- Config-driven section/topic mapping: `config.json` `MQTT.Topic` list maps 1:1 to display sections (first topic → section 0). See `config.json` for exact schema.

Files to read first when changing behavior
- [README.md](README.md) — overall design and examples
- [CMakeLists.txt](CMakeLists.txt) — build flags, linked Pico libs, PIO generation
- [main.cpp](main.cpp) — startup, multicore usage, where `Creator` and `MqttManager` are wired
- [Creator.cpp] — (constructs runtime from `config.json`) — modify to change JSON-to-object mapping
- [SplitFlap.cpp, SplitFlap.h] — core display model
- [Conductor.cpp] — scheduling and AON clock sync
- [DisplayArbiter.cpp] — priority/section semantics
- [MqttManager.cpp] — MQTT topics and payload handling

What to avoid / check before refactors
- Removing or moving `#include "*.cpp"` lines without adjusting CMake may create duplicate symbols or change translation-unit ordering.
- Don't assume presence of unit tests — this repo uses firmware-level integration; run on hardware or in a Pico emulator if available.
- WiFi credentials are stored in `config.json` plaintext — avoid committing secrets into VCS.

How to run a quick verification loop locally
- Build and run on device. For quick dry-run changes that affect only logic (not PIO/hardware), prefer small unit test harnesses outside the Pico SDK tree.

If you need more context
- Ask to open specific files (`Creator.cpp`, `DisplayArbiter.cpp`, `ShiftRegister.cpp`) and I will summarize interfaces and key functions.

— End
