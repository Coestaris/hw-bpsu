# BPSU — battery-backed power supply

Work in progress. BPSU combines USB-C Power Delivery input, a five-series-cell battery, and regulated outputs for a Banana Pi M1 Plus and peripheral loads. It is also intended to support standalone 12 V UPS use. No manufacturing release is published for this design.

## Goals and architecture

The power path accepts USB-C PD through a TPS25730 controller and uses a BQ25730 charger with external MOSFETs to manage the battery and system supply. Buck regulators generate the downstream rails. Protected load switches and INA226 monitors provide controllable, measurable outputs for the computer and attached equipment.

An STM32C051 manages the board, with I2C interfacing and environmental sensing. The design separates the PD sink, charger/power path, converters, protected outputs, MCU, and mechanical interfaces into schematic sheets.

```mermaid
flowchart LR
  USB[USB-C PD] --> PD[TPS25730 PD sink]
  PD --> Charger[BQ25730 charger and power path]
  Battery[5S battery] <--> Charger
  Charger --> Rails[12 V and 5 V converters]
  Rails --> Loads[Protected computer and peripheral outputs]
  MCU[STM32C051] --> Charger
  MCU --> Monitoring[Current and environmental monitoring]
```

## Sources

- [KiCad 10 project](hardware/rev1/bpsu.kicad_pro)
- [Mechanical sources](mechanical/), including the [5S3P battery assembly](mechanical/battery_5s3p/)
- Project-owned component models, datasheets, and evidence in [assets](assets/)

The battery connection is intended for a pack with suitable cell protection and balancing. The controller is intended to sequence outputs and shed nonessential loads during a source interruption.

The schematic, layout, and mechanical work remain under development. Existing exported mechanical models are included alongside their source documents.

## Working with the design

Run `git lfs pull` after cloning. KiCad sources and required assets can be used without initializing `infra`. Maintainer tools require access to the pinned private submodule.
