# Hardware sub-projects

| Board | Purpose | Design |
| --- | --- | --- |
| rev1 | Battery-backed power supply for a single-board computer and peripherals | [KiCad project](rev1/bpsu.kicad_pro) |

## rev1 – Battery power supply

Rev1 combines a TPS25730 USB-C PD sink, a BQ25730 charger and 5S battery power path, and three protected output rails. The STM32C051 controls output sequencing and reads the INA226 monitors. The [Rev1 release](https://github.com/Coestaris/hw-bpsu/releases/tag/rev1) includes the fabrication and assembly files.

![BPSU rev1 board, perspective view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-corner.png)

<details>
<summary>Top and bottom views</summary>

![BPSU rev1 board, top view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-top.png)

![BPSU rev1 board, bottom view](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-3d-bottom.png)

</details>

| File | Download |
| --- | --- |
| Schematic PDF | [bpsu-schematic.pdf](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-schematic.pdf) |
| PCB PDF | [bpsu-pcb.pdf](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-pcb.pdf) |
| Gerbers and drill files | [bpsu-gerbers.zip](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-gerbers.zip) |
| JLCPCB BOM | [bpsu-jlcpcb-bom.csv](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-jlcpcb-bom.csv) |
| JLCPCB placement | [bpsu-jlcpcb-pnp.csv](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu-jlcpcb-pnp.csv) |
| 3D assembly model | [bpsu.stpz](https://github.com/Coestaris/hw-bpsu/releases/download/rev1/bpsu.stpz) |
