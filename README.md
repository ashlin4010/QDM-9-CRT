# QDM-9-CRT NANO Driver #

This repository contains the PCB and software to build a simple TTL video driver using an Arduino Nano.

It also has a Gamepad plug.

![CRT](docs/crt+case.jpg "CRT")

![PCB](docs/pcb.jpg "PCB")

## Firmware

The Nano boots into the [arcade menu](src/menu.cpp). Use **Up / Down** to
highlight a program and **A** or **Start** to launch it. Hold **Start + Select**
together to return from any program, then release both buttons. The menu
remembers your selection. Launching a program starts a fresh session.

| Menu entry | Program |
|---|---|
| NOVA | [Arcade game](src/nova.inc) |
| SELENE | [Lunar lander](src/selene.inc) and [orbital docking](src/apollo.inc) |
| RELAY | [First-person maze](src/relay.cpp) |
| DROP LAB | [Falling blocks with autoplay](src/drop_lab.inc) |
| STARFLIGHT | [Space flight](src/starflight.inc) |

[Wireframe](src/wireframe.inc), [Night Run](src/racer.inc) and [Controller Test](src/controller_test.cpp)
remain in the source tree but are excluded from this firmware build.

[main.cpp](src/main.cpp) drives the CRT. [phosphor.cpp](src/phosphor.cpp)
shares one block of SRAM between the games, graphics demos and Relay's ray
buffer. NOVA's high score and Drop Lab's best line count survive menu visits.

## Horizontal centring

Set `HORIZONTAL_OFFSET` in [main.cpp](src/main.cpp) and rebuild. The default is
zero. Use even values from -8 to +20 CPU cycles. Two cycles move the image
one dot, left for negative values and right for positive values.

## Night Run (excluded from this build)

Steer with Left and Right. Hold B to accelerate or Down to brake. Avoid
traffic and the road edges. Start retries after a crash. BEST tracks the
longest run until you return to the menu.

## Drop Lab

Drop Lab opens in autoplay. Press **Start** for a fresh manual game and
**Select** to return to autoplay. **Start + Select** returns to the arcade.

| Control | Action |
|---|---|
| Left / Right | Move sideways. Hold to repeat. |
| A / B | Rotate clockwise / anticlockwise |
| Down | Soft drop |
| Up | Drop immediately to the dotted guide and lock |
| Start | Pause, resume or retry after the stack fills |

Pieces fall faster as you clear rows. The BEST counter tracks the most lines
cleared in one run, separately for manual play and autoplay.

## Selene

Land between the flashing lights at three increasingly narrow sites.
Fly off the right edge to reach the next site or left to reach the previous
one. The three sites loop. Crossing preserves momentum, fuel and score.
Press **Start** to fly or **Select** to watch the demonstration pilot.
Start takes over a demonstration in progress. During manual flight, Start
pauses or resumes. After a crash, Start retries the current site or docking approach.
Select returns to the title screen except during docking, when it restarts the approach.

### Landing and launch

| Control | Action |
|---|---|
| Left / Right | Rotate at a fixed speed. Release to hold the current angle. |
| A | Hold to stop rotation and level the craft. |
| B | Fire the main engine to brake a fall or climb. |
| Y | Apply trim thrust. When upright this balances gravity and preserves vertical speed. |
| L / R | Fire side jets to accelerate left or right relative to the craft. |

Keep both feet over the pad and clear all four **!** warnings before
touchdown. Drift and sink are measured in 1/256 dot per step, positive
right and down. Limits are 48 drift, 64 sink, about 10 degrees of tilt
and 3 spin units (1/1024 turn each) per step. ALT is height above the
pad, so watch for ridges. Crossing a screen boundary does not refill fuel.
Gentle landings and unused fuel earn more points.

After a soft landing, release **B**, then press and hold it to launch with
fresh fuel. You can also skip landing and hold **B** to climb straight
into orbit. Docking begins when the lander's centre crosses the top edge.
You enter orbit at the same horizontal position with both components of
velocity intact. Ease off **B** before crossing and use **Down** in orbit
to slow your climb. **Select** still resets to a gentle docking approach.

### Docking and Earth return

The orbital view shows motion relative to the command module. The lander
stays upright. Tap the **D-pad** to thrust in any direction, release to
coast and tap the opposite direction to slow down. **A** and **B** have
no function in orbit. **Select** restarts the docking approach with full fuel.
Fly through the bottom of the orbital screen to descend over the same lunar
site. Your horizontal position, velocity and remaining fuel carry over.
Gravity and landing controls resume, so use **B** to slow your fall.
Each burn uses fuel. **Start** retries after a collision or loss of contact.

Move right until OFFSET approaches zero and tap Left to cancel drift. Tap Up to close
the GAP from below. Keep the lander within two dots of the flashing port,
with at most 48 units of sideways drift and 64 units of upward speed.
After docking, the command and service modules fly nose-first towards a
rotating Earth with moving cloud bands. The command module descends by parachute.
Press **Start** after splashdown for the next site. The demo flies the
whole mission and continues automatically.

## Relay

Restore power to Deck 09. Activate the three panels marked with a bright
cross, then return to the exit behind your starting position.

| SNES control | Action |
|---|---|
| Up / Down | Walk forwards / backwards |
| Left / Right | Turn |
| L / R | Strafe |
| Hold B | Run |
| X | Start a looping walkthrough from the entrance |
| A | Open the bulkhead, activate a relay or use the exit |
| Select | Toggle the station map |
| Start | Restart the mission |

Press any button during the walkthrough to take over at the current position.
Start + Select still returns to the arcade menu.

Face a panel at close range to see its prompt. The map shows relays 1–3,
powered panels (+), the door (D) and the exit (E).

Relay casts 80 rays per view. Each character combines two 4-pixel-wide
strips with independent shading. The shared font includes both the dither patterns and
the other programs' graphics tiles.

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
In builds that include **Controller Test**, press each button in turn. Square brackets mark
held buttons and parentheses mark released buttons seen since entering the test.
The counter reaches `12/12` when all twelve inputs have registered.
An idle or disconnected pad reads `000`.

The menu calls `snes::read()` once per update and passes the buttons to the active program.
The result is a bitmask, so `buttons & snes::A` tests A even when other buttons are held.

## Building

Install GNU Make and the [AVR 8-bit toolchain](https://www.microchip.com/en-us/tools-resources/develop/microchip-studio/gcc-compilers).
Run these commands from the repository root.

- `make` builds the firmware in `build/`, including `main.hex` and the assembly listing `main.lss`.
- `make clean` removes the generated firmware files.
- `make probe` checks the connected Nano with AVRDUDE without writing flash.
- `make upload` flashes the menu and all five programs. Override the serial port with e.g. `make upload PORT=COM6`.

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
