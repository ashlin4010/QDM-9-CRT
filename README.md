# QDM-9-CRT NANO Driver #

This repository contains the PCB and software to build a simple TTL video driver using an Arduino Nano.

It also has a Gamepad plug.

![CRT](docs/crt+case.jpg "CRT")

![PCB](docs/pcb.jpg "PCB")

## Firmware

Choose a demo by changing `ACTIVE_DEMO` in [src/demo.h](src/demo.h).

| Demo | Source |
|---|---|
| `GAME_NOVA` | [NOVA arcade game](src/nova.inc) |
| `DEMO_DROP_LAB` | [Falling blocks](src/drop_lab.cpp) |
| `DEMO_WIREFRAME` | [Rotating 3D shapes](src/wireframe.inc) |
| `DEMO_STARFLIGHT` | [Space flight](src/starflight.inc) |
| `DEMO_CONTROLLER` | [SNES controller test](src/controller_test.cpp) |

[main.cpp](src/main.cpp) drives the CRT and calls the selected demo.
The graphical demos share [phosphor.cpp](src/phosphor.cpp) and the graphics tiles in [font.h](src/font.h).

## NOVA

Press **Start** to launch, pause or resume. From the title screen, wait for
autopilot or press **Select** to watch it immediately. Press **Start** during
autopilot for a new game. **Select** during play returns to the title.

Steer with the D-pad and hold **B** or **Y** to fire. **A** releases a pulse
that clears hostile shots and drones, damages the carrier and briefly shields
your ship. The pulse recharges automatically.

Fly through diamond-shaped rescue pods for 250 points and temporary twin fire.
Survive Moon Pass and the Swarm, then hit the carrier's centre. Move off the
dotted line before its beam fires. The high score lasts until reset and only
counts manual runs.

## SNES controller

The [controller driver](src/snes.h) uses A0 for data, D13 for latch and D10 for clock.
Select `DEMO_CONTROLLER` and press each button in turn. Square brackets mark
held buttons and parentheses mark released buttons seen since reset.
The counter reaches `12/12` when all twelve inputs have registered.
An idle or disconnected pad reads `000`.

For game input, call `snes::read()` once at the start of your frame.
The result is a bitmask, so `buttons & snes::A` tests A even when other buttons are held.

## Building

Install GNU Make and the [AVR 8-bit toolchain](https://www.microchip.com/en-us/tools-resources/develop/microchip-studio/gcc-compilers).
Run these commands from the repository root.

- `make` builds the firmware in `build/`, including `main.hex` and the assembly listing `main.lss`.
- `make clean` removes the generated firmware files.
- `make probe` checks the connected Nano with AVRDUDE without writing flash.
- `make upload` flashes the selected demo. Override the serial port with e.g. `make upload PORT=COM6`.

Windows builds use the local tools in `.tools/avr/` and `.tools/avrdude/` when present.
Otherwise the tools must be on your PATH.


## PCB BOM ##

| Quantity | Part | Link |
|:---:|:---:|:---:|
| 1 | 1K Resistor |  |
| 1 | Barrel Jack | https://www.digikey.co.nz/en/products/detail/same-sky-formerly-cui-devices/PJ-037A/1644545 |
| 1 | 74LS165N |  |
| 1 | POT | https://www.digikey.co.nz/en/products/detail/amphenol-piher-sensing-systems/PT10LV10-222A2020-PM-S/9555921 |
| 1 | Screw Terminal 6 POS | https://www.aliexpress.com/item/1005001677869988.html? |
| 1 | LM7805 | https://www.digikey.co.nz/en/products/detail/stmicroelectronics/L7805ABV/634711 |
| 1 | 0.1uF |  |
| 1 | 0.22uF |  |
| 1 | 3mm LED RED |  |
| 1 | Nano |  |
| 1 | DB-9 Female | https://www.digikey.co.nz/en/products/detail/assmann-wsw-components/A-DS-09-A-KG-T2S/1241804 |
| 1 | Game Pad |  https://www.aliexpress.com/item/1005005697321299.html |
