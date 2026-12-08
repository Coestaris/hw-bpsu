# BPSU rev1 firmware plan

The STM32 starts the outputs, manages charging for the 5S pack, handles switchover between USB-C PD and battery power, monitors the board, and responds to faults on its own. By default, all three outputs are requested on and start when enough power is available and the protection checks pass. The Banana Pi can read status and request changes. The board must start and operate with J4 disconnected.

## Build and run the standalone bench image

Install [Rust with rustup](https://rustup.rs/) and [probe-rs](https://probe.rs/docs/getting-started/installation/). From the repository root, add the Cortex-M0+ target and build the STM32C051K6 bench image.

```sh
rustup target add --toolchain stable thumbv6m-none-eabi
cd fw
cargo +stable build --locked --release
```

The build defaults to a 5 V auxiliary output. Set `BPSU_AUX_OUTPUT_MV=9000` before running Cargo if JP1 and JP2 are fitted for 9 V.

With an SWD probe connected, program and reset the board from `fw/`.

```sh
probe-rs download --chip STM32C051K6 --protocol swd --reset target/thumbv6m-none-eabi/release/bpsu
```

From `fw/`, you can generate a linker map and convert the ELF to a raw binary with LLVM objcopy.

```sh
cargo +stable rustc --locked --release -p bpsu -- -C link-arg=-Map=target/bpsu.map
llvm-objcopy -O binary target/thumbv6m-none-eabi/release/bpsu target/bpsu.bin
```

The bench image leaves I²C1 unaddressed. The [KSY crate](crates/ksy/) generates the Rust frame parser from [`bpsu_frame.ksy`](crates/ksy/bpsu_frame.ksy) during the Cargo build. Command dispatch and transport integration are part of the protocol milestone.

Run the rail protection and frame parser tests on your computer from `fw/`.

```sh
cargo +stable test --locked --workspace --target host-tuple
```

Before powering loads, verify the fitted JP1 and JP2 positions and set `BPSU_AUX_OUTPUT_MV` to `5000` or `9000` accordingly. Start with no loads and J4 unplugged, then test a current-limited 5S-equivalent bench source and USB-C PD separately. Load the `bpsu` ELF through SWD and inspect `board_diagnostics`. It shows reset flags, charger inhibit readback, per-rail state and measurements, MCU supply and die temperature, PD contract PDO/RDO, and board temperature and humidity. Use the validity flags to identify unavailable readings. [Output schematic](../hardware/rev1/efuse-and-monitors.kicad_sch), [Converters](../hardware/rev1/converters.kicad_sch)

The bench image enables outputs in the order 5 V, 12 V, then 5/9 V. It confirms zero charge current and `CHRG_INHIBIT` before allowing startup and checks both during operation. A rail needs `PG`, inactive `nFLT`, and fresh INA226 data. It must settle within ±5% of nominal before the next rail starts. A faulted rail stays off until reset while the other rails can continue. Loss of confirmed charger inhibition turns off all outputs until the STM32 re-establishes it. Dynamic power budgeting and pack-specific discharge protection are part of the power policy milestone.

## STM32 interfaces

| Interface | Firmware role |
| --- | --- |
| I²C1 through TCA9802 | The STM32 acts as an I²C target. The external controller connects through J4. `IN_3V3` powers the host side of the buffer and drives its EN input. J4 and J6 share the same `OUT_5V` rail. [MCU](../hardware/rev1/mcu.kicad_sch), [Connectors](../hardware/rev1/io-and-mechanics.kicad_sch) |
| I²C2 | The STM32 acts as the controller for the BQ25730, TPS25730, three INA226 monitors, and HDC1080 sensor. [CubeMX](bsp.ioc), [MCU](../hardware/rev1/mcu.kicad_sch), [UPS](../hardware/rev1/ups.kicad_sch), [PD](../hardware/rev1/pd_sink.kicad_sch), [Outputs](../hardware/rev1/efuse-and-monitors.kicad_sch) |
| `OUT_5V`, `OUT_12V`, `OUT_5_9V` | Each channel has an eFuse control line, a converter `PG` signal, an eFuse `nFLT` signal, and an INA226 with a 2 mΩ shunt. The INA226 `ALERT` pins are unconnected. Hardware sets the nominal voltage of `OUT_5_9V`, and the board profile records it. [Outputs](../hardware/rev1/efuse-and-monitors.kicad_sch), [Converters](../hardware/rev1/converters.kicad_sch) |
| Indicators | The STM32 controls `LED_PD_IN`, `LED_CHARGING`, and `LED_FAULT`. [CubeMX](bsp.ioc), [Indicators](../hardware/rev1/io-and-mechanics.kicad_sch) |

The chip drivers in [`src/drivers`](src/drivers) use unshifted 7-bit addresses and a shared register bus. The [Rev1 BSP](src/bsp/rev1) implements that bus with Embassy's I²C2 driver. The TPS25730 and HDC1080 readings are diagnostic during bring-up.

| I²C2 device | Rev1 address | Source |
| --- | --- | --- |
| BQ25730 charger | `0x6B` | [BQ25730 datasheet](https://www.ti.com/lit/ds/symlink/bq25730.pdf) |
| TPS25730 PD sink | `0x20` | [PD schematic](../hardware/rev1/pd_sink.kicad_sch), [TPS25730 address strapping](https://www.ti.com/lit/ds/symlink/tps25730.pdf) |
| INA226 monitors | `0x44` for 5 V, `0x41` for 12 V, `0x45` for 5/9 V | [Outputs schematic](../hardware/rev1/efuse-and-monitors.kicad_sch), [INA226 address table](https://www.ti.com/lit/ds/symlink/ina226.pdf) |
| HDC1080 temperature and humidity sensor | `0x40` | [HDC1080 datasheet](https://www.ti.com/lit/ds/symlink/hdc1080.pdf) |

## Autonomous operation

1. **Startup.** Record the reset cause, set the initial GPIO states, and start the system timer, ADC, I²C2, and STM32 independent watchdog. Initialize I²C1 independently of power startup so the board can boot with the host disconnected. Keep charging inhibited and the outputs off until the firmware verifies the profile and supply state. Once a source qualifies, start the outputs one at a time. The proposed order for the first version, when the power budget permits, is 5 V, 12 V, then 5/9 V. Confirm each startup using `PG`, `nFLT`, and a fresh voltage reading at the connector. Keep a channel fault local while the source and other outputs are healthy.
2. **Source detection.** The TPS25730 negotiates PD using its hardware configuration. The STM32 monitors `PLUG_EVENT`, `CAP_MIS`, `SINK_EN`, `DBG_ACC`, `PLUG_FLIP`, `MCU_SINK_FLT` from the USB-C protection device, and the input eFuse `nFLT`. To determine the available power, check the active PDO and RDO against measured `VBUS` downstream of the input eFuse and the charger's `CHRG_OK` signal. Track separate states for absent input, negotiation, usable input, limited input, and input fault. Invalidate the previous budget immediately when the contract is lost. If the limit is unknown, pause charging and use a conservative operating mode verified on the bench. [TPS25730](https://www.ti.com/lit/ds/symlink/tps25730.pdf), [TPS25730 technical reference manual, active contract](https://www.ti.com/lit/ug/slvucj7/slvucj7.pdf)
3. **Power allocation.** Reserve power for the loads and the board itself, including conversion losses. Allocate the remainder to charging. When input current or voltage regulation engages, `PROCHOT` asserts, `VSYS` drops, or the PD budget shrinks, first reduce the charge current, down to zero if needed. If power is still insufficient, shed outputs according to the profile. Restore them one at a time after a holdoff period and with hysteresis. In the Banana Pi profile, shed 5 V last. In the standalone 12 V UPS profile, prioritize 12 V. Select the default profile at build time so it applies during startup with the host disconnected.
4. **PD loss.** The BQ25730 power path draws from the battery if it can supply the load. The STM32 switches to battery policy based on the source status and actual discharge current, updates the indicators, and sheds loads as needed. Keep healthy outputs on while power is available. Measure the minimum `VSYS` and output voltages with an oscilloscope during a switchover under load. [BQ25730, section 8.4](https://www.ti.com/lit/ds/symlink/bq25730.pdf)
5. **Battery discharge.** Filter `VBAT` and account for load current. Use separate thresholds for a low-battery warning, shedding lower-priority outputs, and disconnecting the load at critical voltage. A connected host can use the warning to shut down gracefully, and the STM32 enforces the final cutoff deadline. Require a confirmed external power source or a confirmed battery replacement, if detectable, before restarting automatically. This prevents voltage rebound after load removal from restarting the outputs. Disabling the eFuses removes the output loads. Measure the remaining draw from the battery separately because the 3.3 V supply and converter EN inputs are fed from `VSYS`. [Converters](../hardware/rev1/converters.kicad_sch)

Each output progresses through `off → starting → on` and enters a retry holdoff or lockout after a fault. Wait for `PG` before enabling the eFuse, then allow a bounded time for the connector voltage to come into range. If `PG` drops, `nFLT` asserts, or the voltage leaves its allowed range, record the readings and apply the channel policy. If critical measurements become unavailable, pause charging and new output starts. Keep running outputs under the remaining `PG` and `nFLT` checks only for the grace period set by the profile. Confirm that power is sufficient before extending operation beyond that period. An HDC1080 failure by itself affects the validity of the environmental readings.

## BQ25730 charge control

- **Initialization.** Verify the ID, read the charger status, and save the initial flags. Set `CHRG_INHIBIT`, write zero to `ChargeCurrent`, apply the profile settings, and read them back. Take the 5S charge voltage, precharge and main charge currents, discharge thresholds, temperature range, and timers from the cell and BMS specifications. The input and battery shunts are both 10 mΩ (`R12` and `R18`). Use the corresponding current conversion factors. Configure `VSYS_MIN`, `IIN_HOST`, and an appropriate `VINDPM`. Enable `EN_IIN_DPM` and monitor the effective limit in `IIN_DPM`. Keep OTG and LEARN disabled during normal operation. [UPS schematic](../hardware/rev1/ups.kicad_sch), [BQ25730, section 8.6](https://www.ti.com/lit/ds/symlink/bq25730.pdf)
- **Charge enable and reconnection.** Enable charging once the battery qualifies, the measurements are fresh, the input is valid, and spare power is available. Cap `IIN_HOST` at the lower of the PD contract current and the input path rating, with margin. Account for the hardware `ILIM_HIZ` limit and round down to a supported register setting. After adapter removal, a brownout, or a BQ reset, recheck the configuration and input limit before resuming charging. The BQ25730 clears `ChargeCurrent` when input power is lost, and `IIN_HOST` can return to its default. Measure the transient input current before the STM32's first register write. [BQ25730, sections 8.3 and 8.6](https://www.ti.com/lit/ds/symlink/bq25730.pdf)
- **Charge sequence.** Use the states `inhibited → precharge if needed → CC → CV → complete`. The BQ25730 regulates constant current and constant voltage. The STM32 sets the limits and terminates charging. During CV, terminate when fresh `ICHG` readings stay below `I_TERM` and the voltage stays within the CV window for the specified dwell time. Interrupt the dwell timer when DPM, overheating, or a power limit pauses charging. Inhibit charging and set the current to zero on completion, timeout, or fault. Resume once `VBAT` stays below the recharge threshold and all enable conditions pass. Verify that the `ICHG` ADC resolution is sufficient for the pack's `I_TERM`. [BQ25730, sections 8.4.1.2 and 8.6](https://www.ti.com/lit/ds/symlink/bq25730.pdf)
- **Charger watchdog.** Enable the BQ hardware watchdog. Refresh it with a setpoint write from the STM32 control loop after verifying that charging conditions are still valid. If I²C2 fails, attempt to inhibit charging. If the write fails, the hardware watchdog sets the shutdown deadline, and telemetry reports the charging state as unknown until it can be verified. Watchdog servicing runs locally with the external host disconnected. [BQ25730, sections 8.3.21.1 and 8.6.1](https://www.ti.com/lit/ds/symlink/bq25730.pdf)
- **Fault handling.** Read `ChargerStatus` and `ProchotStatus` on an event and periodically. Record the cause and readings before clearing hardware flags. Distinguish power limiting, temporary faults, and faults that require lockout. Allow retries only after the cause clears, with a holdoff and a bounded number of attempts. The output TPS259470A devices support automatic retry, so the STM32 explicitly disables the affected channel when a fault recurs. Check output voltage even when `nFLT=1`, since the signal covers only some shutdown conditions. [BQ25730](https://www.ti.com/lit/ds/symlink/bq25730.pdf), [TPS25947 Fault Summary](https://www.ti.com/lit/ds/symlink/tps25947.pdf)

Battery connector J3 exposes only `+BATT` and GND, and `CELL_BATPRESZ` is tied to `VDDA` for 5S. The STM32 has no dedicated pack-presence signal or direct cell-temperature reading. The HDC1080 measures conditions at the board. Enabling autonomous charging requires an approved battery profile and pack protection that covers cell limits and temperature. Test `VBAT` with J3 empty and with the BMS output open before using it to infer battery presence. Keep charging inhibited during bench operation until those checks pass. [Connectors](../hardware/rev1/io-and-mechanics.kicad_sch), [UPS schematic](../hardware/rev1/ups.kicad_sch), [BQ25730](https://www.ti.com/lit/ds/symlink/bq25730.pdf)

## Telemetry and indicators

`GET_SNAPSHOT` returns the latest published snapshot. The snapshot header starts with `snapshot_version`, `sample_seq`, and the assembly timestamp from the monotonic uptime clock. Each group carries the age of its data and a status of `valid`, `stale`, `unavailable`, or `fault`. A valid reading can be zero. The host gets all available data in one request, even if one device is temporarily unavailable.

| Source | Snapshot contents |
| --- | --- |
| TPS25730 and input eFuse | Attachment, orientation, capability mismatch, debug accessory, sink state, faults, active PDO and RDO, contract voltage and current, estimated power budget, and the reason for any limit. [TPS25730 technical reference manual](https://www.ti.com/lit/ug/slvucj7/slvucj7.pdf) |
| BQ25730 | `VBUS`, `IIN`, `VSYS`, `VBAT`, `ICHG`, `IDCHG`, source and charging states, active setpoints, `CHRG_OK`, `PROCHOT`, DPM, and active and recorded faults. Include `PSYS` and `CMPIN` only if those channels provide usable readings on this board. Apply the 5S offsets to `VBAT` and `VSYS`. Account for the BQ ADC being unavailable in low-power mode when choosing the battery-mode sampling interval. Report gaps using sample age and validity. [BQ25730, sections 8.6.1 and 8.6.16](https://www.ti.com/lit/ds/symlink/bq25730.pdf) |
| Three INA226 monitors and GPIO | Connector and shunt voltages, signed current, power calculated as `V × I`, `PG`, `nFLT`, conversion-ready and overflow flags, requested and actual output state, the reason for any limit, and time remaining on the output timer. Keep calibration for each shunt and verify it after an INA226 reset. [INA226](https://www.ti.com/lit/ds/symlink/ina226.pdf), [Output schematic](../hardware/rev1/efuse-and-monitors.kicad_sch) |
| HDC1080 | Temperature and relative humidity at the sensor, measurement status, and the sensor's supply-voltage flag `BTST`. [HDC1080](https://www.ti.com/lit/ds/symlink/hdc1080.pdf) |
| STM32 and power policy | Die temperature using `TS_CAL1`, estimated `VDD` using `VREFINT_CAL`, uptime, reset cause, maximum loop time, I²C errors and recoveries, voltage-dip and shutdown counters, current profile, and LED states. [STM32C051](https://www.st.com/resource/en/datasheet/stm32c051k6.pdf), [RM0490](https://www.st.com/resource/en/reference_manual/rm0490-stm32c0-series-advanced-armbased-32bit-mcus-stmicroelectronics.pdf) |

Capture GPIO transitions in interrupts and process them promptly in the scheduler. Poll power status periodically and after events. Start with a 20–50 ms polling interval on the bench, schedule the BQ and INA ADC reads around their conversion times, and refresh the HDC1080 and STM32 internal ADC readings roughly once a second. Calculate sample age from the last successful conversion. Build snapshots from cached measurements so host reads can proceed independently of I²C2. Give each I²C2 operation a timeout and a bounded retry count. After bus recovery, verify device state. Handle I²C1 errors independently.

By default, `LED_PD_IN` indicates a usable PD input, `LED_CHARGING` indicates active charging, and `LED_FAULT` indicates a significant active or latched fault. `SET_LED_MASK` disables selected programmable LEDs. `SET_LED` sets one LED to `auto`, `off`, `on`, or `blink`, with an optional override duration. The disable mask takes precedence. The LED resumes automatic operation after reset or override expiry when its mask permits. Protection and event logging operate independently of the LED settings.

## Host commands

| Command | Behavior |
| --- | --- |
| `GET_SNAPSHOT` | Return a coherent snapshot of all available dynamic data with its schema version. |
| `GET_INFO` | Return the firmware version, full Git commit hash, dirty-build flag, board revision, build profile, supported wire and snapshot versions, frame sizes, and capabilities. For the STM32, return the model, UID, `DEV_ID/REV_ID`, flash size, and factory calibration. Return available manufacturer, device, or die IDs for the BQ25730 and INA226, plus the HDC1080 serial number. For the TPS25730, use verified static interface fields and board configuration data. For eFuses and converters, use the parts fitted to the board. Report each field's source or mark it unavailable. |
| `SET_OUTPUT` | Set a channel to `on`, `off`, or `auto`, replacing the previous request and canceling its timer. Keep explicit requests in RAM until another command or a reset. Return the accepted request, actual switching phase, and the reason if protection blocks it. |
| `ARM_OUTPUT_TIMER`, `KEEPALIVE_OUTPUT`, `CANCEL_OUTPUT_TIMER` | Arm a one-shot deadline or a renewable lease for an enabled output. Only an explicit `KEEPALIVE_OUTPUT` with the matching ID renews a lease. The arm command selects the action on expiry, either `off` or `auto`. Cancellation restores `auto`. Losing the host connection leaves outputs without an armed timer under the existing policy. |
| `SET_LED_MASK`, `SET_LED` | Set the programmable LED disable mask or control a single LED. |
| `GET_EVENTS(after_seq, limit)` | Read the RAM ring buffer in batches. Record battery switchover, PD contract changes, faults, low-battery warnings, charge inhibition, output shutdown, and reset causes. Report when overflow has overwritten older events. |
| `ACK_FAULT`, `RETRY_OUTPUT` | Acknowledge a fault for indication purposes or request an output retry after the cause clears. Active protection retains priority. |
| `SET_CHARGE_POLICY` | Select `auto`, `pause`, or a temporary reduction of the default charge current limit. The STM32 validates and caps the request using the profile. A reset restores `auto`. |
| `SCHEDULE_POWER_CYCLE`, `CANCEL_POWER_CYCLE` | Schedule or cancel a controlled Banana Pi restart. Acknowledge the request and allow time for the host to shut down. The STM32 then turns off 5 V, waits, and restores the rail once power and protection checks allow it. The host's I²C connection drops during the cycle. |
| `GET_COUNTERS` | Return event counts, time on battery, output energy in mWh, and estimated battery charge and discharge in mAh with a quality flag. Integrate only intervals with valid readings. Keep minima and maxima with their timestamps so slow polling can still reveal dips and peaks. |

Output control follows this order of precedence from highest to lowest. Protection takes priority, followed by autonomous load limiting, explicit host requests, and the default profile. A timer changes the host's request, and the STM32 then applies the same precedence. Canceling a timer or resetting the STM32 restores the default policy. Switching off 5 V immediately cuts power and I²C access to the Banana Pi. Use a scheduled power cycle for an orderly restart with autonomous power restoration.

## I²C framing and build

- Describe all requests, responses, events, and snapshots in Kaitai Struct `.ksy` files. The proposed frame is `len:u16le | crc32c:u32le | wire_version:u8 | opcode:u8 | request_id:u16le | payload`. The length is the full frame size. CRC-32C covers the length bytes and everything after the CRC field. A response payload starts with a result code. In a `GET_SNAPSHOT` response, the snapshot header with its own version follows the result code. Specify byte order, maximum frame size, supported versions, units, current sign conventions, and CRC test vectors.
- I²C1 receives a request in a write transaction, processes it after `STOP`, and publishes the response separately. The host can read the six-byte prefix, then restart the read from the beginning and fetch exactly `len` bytes of the same response. Keep the ready response fixed until a new request is accepted, and replace the entire response only between transactions. Return a `BUSY` frame while processing so the host can poll again. If the response changes from `BUSY` to ready between reads, the host checks the prefix again and retries any partial read. After a timeout, the host can repeat the identical request with the same `request_id` to retrieve the earlier result of a command with side effects. Reject a repeated ID with different contents. Choose a frame limit compatible with both the Banana Pi I²C adapter and STM32 memory.
- Validate the length and CRC in a bounded receive buffer before calling the generated Rust parser. Verify reply encoding against the schema using test vectors and host-side decoding. Measure code size, stack usage, and peak memory use for maximum-size and malformed frames.
- Use interrupts to capture GPIO events and service I²C1 bytes when the transport is implemented. Bound operation times so a bus fault or heavy host traffic leaves time for protection and watchdog servicing. Refresh the STM32 IWDG after the local power control tasks run. Report persistent sensor faults in the system state and continue running the power policy.
- The Rust BSP uses Embassy's STM32C051K6 memory layout with 32 KiB of flash and 12 KiB of RAM. The CubeMX project records the Rev1 pinout and bus configuration. [CubeMX](bsp.ioc)

## Implementation and acceptance

1. **BSP and standalone bring-up.** Establish a reproducible build and verify startup over SWD. Check `EN`, `PG`, and `nFLT` polarities, reset states, addresses on both buses, shunt calibration, and the voltage and control behavior of the fitted 5/9 V output. With J4 physically disconnected, test startup from PD with the battery removed and startup from the battery with PD disconnected.
2. **Power policy and charging.** Bring up output sequencing and source switchover with charging inhibited. Approve the battery profile and the method used to verify that the pack can be charged. Then test precharge, CC/CV, termination, recharge hysteresis, and the BQ watchdog. Test PD removal and restoration under load, a weak adapter, BMS cutoff, a short circuit, overheating, a stuck I²C2 bus, brownout, and restart. Confirm load-shedding priorities and bounded retries, and capture minimum voltages on an oscilloscope.
3. **Protocol.** Add `GET_INFO`, `GET_SNAPSHOT`, events, and control commands. Test truncated and duplicate frames, invalid CRCs, frame size limits, and unsupported versions. Under load while charging, disconnect the external I²C1 bus and host-side power. Hold SDA or SCL low on the host side and verify that monitoring, charging, and protection continue. Test output timer expiry on the selected channel and a 5 V power cycle with the host I²C connection offline during the cycle.
