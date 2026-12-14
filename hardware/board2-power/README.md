# Board 2: power management (Rev A, draft 1)

Schematic only, no PCB yet. `board2-power.pdf` is a printout of the schematic.

The draft is from the 2026-12-09 spec: BQ25798 charger, 3S Li-ion with protection and balancing for each cell, AA backup that is never charged, a buck to the system rail, a separate pump rail, and the charge interlock, display switch and keypad.

Parts inside each block are joined by wires, with GND and power-rail symbols. Net labels are used only for signals that run between blocks (I²C, UART, USB D+/D-, RUN_EN, PUMP_EN, CHG_INT, KEY_INT) and for one PROT_VDD jump inside block 3.

## Blocks

| # | Block | Main parts |
|---|---|---|
| 1 | USB-C charging input (5 V, no PD) | J1, TVS D1 |
| 2 | Charger and power path | U1 BQ25798 (3S, 750 kHz, 2.2 µH) |
| 3 | 3S protection and cell balancing | U2 BQ7791500, CHG/DSG N-FETs, 10 mΩ sense resistor, J2 power, J3 balance lead |
| 4 | AA backup, OR-ed onto VIN_RAIL through two ideal diodes | U3/U4 LTC4412 + AO3407A |
| 5 | System rail VIN_RAIL → +5V_SYS, 3 A | U5 TPS62933 |
| 6 | Power switch and charge interlock | SW1, Q5, JP1 |
| 7 | Separate cuff pump rail VIN_RAIL → +V_PUMP | U6 TPS62933, J6 |
| 8 | Display power switch | SW2 + U7 TPS22810, J7 |
| 9 | 3x4 keypad over I²C, plus 3.3 V aux | U8 PCF8574 (0x20), U9 AP2112K-3.3, J8 |
| 10 | Connector to Board 1 (**proposed**): 1-2 5 V, 3-4 I²C, 5 CHG_INT, 6 KEY_INT, 7 PUMP_EN, 8-9 UART, 10-12 GND | J9 2x6 |

## How the power flows

```
USB-C ─► BQ25798 ─► SYS ──[ideal diode]──┐
            │                            ├─► VIN_RAIL ─┬─► buck ─► +5V_SYS ─► Board 1, display, 3.3 V
         3S pack (BQ77915)               │             └─► buck ─► +V_PUMP ─► cuff pump
AA pack ───────────────[ideal diode]─────┘
```

- **The AAs are never charged.** Current can only flow into VIN_RAIL through the ideal diodes. The AAs also can't feed back into the charger or the Li-ion pack.
- **Charge interlock.** While a charger is plugged in, RUN_EN is pulled low, which turns off the 5 V system and the display. The pack keeps charging. JP1 is for bench testing only: cut it to defeat the interlock.
- **I²C.** Board 1 can read and configure the charger over I²C (0x6B). If no host talks to it, the charger runs on the PROG defaults: 3S, 12.6 V, 1 A charge.

## Open items (check before ordering)

1. **Board 1 connector (J9).** The pinout is a proposal. Change it once Board 1's input pinout is final. If Board 1 wants a voltage other than 5 V, change R27/R28.
2. **Pump voltage.** The pump rail is set to 5 V because the pump isn't chosen yet. Change R34/R35 to match the pump (for 6 V: 100k / 15.4k).
3. **BQ77915 for 3S.** Check against datasheet Fig. 9-11 how unused VC4/VC5 are handled (here VC3–VC5 are joined to the top cell). Also check which rail the PRES pull-up should go to.
4. **TPS62933 RT pin.** It's left open for 500 kHz. Verify this.
5. **Footprints still missing.** BQ25798 (RQM VQFN-HR, needs a custom footprint), inductors L1–L3, and the protection FETs Q1/Q2. The FETs need Vgs ±20 V, e.g. CSD17578Q3A.
6. **AA pack size.** 6x AA (9 V) is suggested. Fewer cells drop too low for the 5 V buck as they run down.
7. **Keypad pin order.** J8 depends on the keypad vendor. Check it against the keypad you buy.

## Change log

| Rev | Date | Who | What changed |
|---|---|---|---|
| A-draft1 | 2026-12-13 | Arta | First draft of the schematic for review |
| A-draft2 | 2026-12-13 | Arta | Redrawn with wires and power symbols; J9 pinout regrouped |
