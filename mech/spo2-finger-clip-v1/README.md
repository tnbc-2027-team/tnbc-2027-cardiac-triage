# SpO2 finger clip v1

Wired finger clip for the MAXREFDES117# (MAX30102) SpO2 board, for the first dummy prototype. The board's pins plug into reusable dupont female wires from underneath, so nothing is permanent and the board can be swapped out.

![Assembly](images/assembly_iso.jpg)

## Parts

| File | What it is | Print? |
|---|---|---|
| `SpO2Clip_Assembly.SLDASM` | Full assembly (open this to see everything together) | — |
| `SpO2Clip_Base.SLDPRT` | Bottom jaw: finger channel, fingertip stop, sensor pocket and window | Yes |
| `SpO2Clip_Lid.SLDPRT` | Top jaw: hinged at the fingertip end, side walls block outside light | Yes |
| `SpO2Clip_Retainer.SLDPRT` | 4-prong fork that slides in under the board and holds it in the pocket | Yes |
| `SpO2Clip_HingePin.SLDPRT` | 3 mm hinge pin (an M3 × 25 mm screw and nut also works; holes are 3.3 mm) | Yes |
| `SpO2Clip_TestCoupon.SLDPRT` | Just the sensor pocket, for a quick fit check before printing the full clip | Optional |
| `MAXREFDES117_Dummy.SLDPRT` | Model of the sensor board, only used to check fit in the assembly | No |

Print-ready files are in `STL/`. They're already rotated into print position, so no supports are needed:
- **Base, coupon, retainer:** flat on their bottoms
- **Lid:** upside down on its flat top (finger cavity facing up)
- **Hinge pin:** on its side

Use dark or black filament. Light-coloured plastic lets outside light through and adds noise to the SpO2 reading.

## How it goes together

1. Push the sensor board up into the pocket from underneath, sensor facing up toward the finger.
2. Slide the retainer in from the side (tab end last). Its slots straddle the pin rows and the centre gap.
3. Plug the dupont wires onto the pins from below, through the retainer slots.
4. Fit the lid with the hinge pin, and loop a rubber band through the grooves on the lid top and base bottom for gentle, even pressure.

![Bottom view](images/assembly_bottom.jpg)

## Key dimensions

- Sensor board: 12.7 × 12.7 mm, 3 mm thick with the sensor chip, 2 mm without
- Pocket: 13.2 × 13.2 mm (0.25 mm clearance per side)
- Skin over the board: 1.5 mm, so the sensor chip sits about 0.5 mm below the finger surface
- Sensor window: 6.4 × 6.4 mm; solder-blob relief slots 1.5 mm deep over the pin rows
- Overall clip: about 32.5 × 22 × 23.5 mm

## Not tested yet

These parts haven't been printed or fitted to a real board yet. Print the test coupon first. If the pocket is too tight or loose, the pocket size can be changed and the parts regenerated.

## Versions

| Version | Date | Notes |
|---|---|---|
| v1 | 2026-11-29 | First wired clip for the dummy prototype |
