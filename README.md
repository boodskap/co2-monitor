# Fresh Air Monitor

A small battery sensor that you can print and build yourself. It measures the carbon dioxide (CO2) in a room and tells you when to open a window.

| Closed | Battery pack tipped out to charge |
|---|---|
| ![The closed monitor, with vents in the lid and two sides](docs/images/closed.png) | ![The battery pack tipped out of the case](docs/images/pack_out.png) |

The case is 83 × 75 × 24 mm, plus 1.4 mm where the latch holds on.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!CAUTION]
> **This is not a safety alarm.** It measures carbon dioxide, which people breathe out, to help you air a room. It does **not** detect carbon monoxide (CO), smoke, or gas leaks. A low reading does not mean that the air is safe. Near a gas geyser, a heater, a stove, burning charcoal or a generator, use certified alarms and proper ventilation.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

## What it does

- **Measures CO2** every 15 minutes, with a real CO2 sensor and not an estimate from other gases.
- **Says "open a window"** when the room passes a limit that you choose, and again when the air is better.
- **Temperature and humidity** come with it, from the same sensor.
- **Runs for months on one charge.** The battery pack snaps out and charges from a standard USB charger and cable. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

```mermaid
flowchart LR
  A[Air in the room] --> C[Fresh air monitor]
  C -- LoRa --> R[Home receiver]
  C -- LoRaWAN --> G[Gateway and network server]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

## What the numbers mean

People breathe out CO2, so in a closed room it shows how much of the air has already been breathed. Outdoor air has about 430 ppm (parts per million). A closed bedroom, classroom or meeting room can pass 1000 ppm within an hour or two.

| CO2 | Germany's [guide for indoor air](https://www.umweltbundesamt.de/sites/default/files/medien/4031/bilder/dateien/0_hygienic_guide_values_20220704_en.pdf) |
|---|---|
| below 1000 ppm | harmless |
| 1000 to 2000 ppm | elevated: air the room more |
| above 2000 ppm | unacceptable: ventilation has to improve |

The monitor warns above 1000 ppm. The warning ends below 800 ppm, so that it does not flutter around the limit. Because it measures every 15 minutes, both can come up to 15 minutes late. If the air outside is very smoky or dusty, CO2 alone cannot tell you whether opening a window is a good idea.

## How it fits together

![Cutaway of the fresh air monitor on a wall, with the CO2 sensor between the vents, the regulator, the radio and the battery pack](docs/images/cutaway.png)

![Exploded view of the fresh air monitor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the wires, screws, antenna and battery contacts are not drawn.

## Parts and cost

About **₹5,400** before delivery, more than half of it for the CO2 sensor. Prices were in search results from Indian shops in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Sensirion **SCD41** CO2 board, I2C ([Probots](https://probots.co.in/scd41-co2-temperature-humidity-sensor-module-ndir-photoacoustic.html), or [Robocraze](https://robocraze.com/products/7semi-scd41-co2-mini-temperature-and-humidity-sensor-breakout-module) for 3,286) | 2,999 |
| MCP1700-3302E/TO regulator, 3.3 V, 250 mA | 40 (est.) |
| Two 10 µF ceramic capacitors, 10 V or more | 20 (est.) |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which stops charging when the cell is too hot or cold. Nobody has made or tested that one yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| M2.5 × 8 mm screws: 3 pan head, 4 countersunk | 30 (est.) |
| Wall screws with plugs: 2 pan head of 4 mm with heads under 3.5 mm high, 2 countersunk of 3.5 mm | 30 (est.) |
| About 65 g of PETG or ASA filament | 75 (est.) |
| Wire, heat-shrink tube, foam tape, epoxy | 150 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**It has to be the SCD41.** The cheaper SCD40 looks the same but cannot measure on demand, and this program then reports a sensor fault. "eCO2" boards (CCS811, ENS160, SGP30) do not measure CO2 at all. The board needs its own pull-up resistors on SDA and SCL, which boards of this kind normally have. For the regulator, any 3.3 V type for 250 mA or more that itself takes only a few µA will do.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board and the battery cell before you print. Their sellers do not state every size. If yours differ, change `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one. The CO2 board may be up to 25 mm wide and 28 mm long, with no pin headers fitted.

Use PETG or ASA with 4 walls and 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. PLA is not a good choice, because the charger gets warm and the latch bends often.

| File in [`hardware/stl`](hardware/stl) | Copies |
|---|---|
| `case.stl`, `lid.stl` | 1 each |
| `pack_shell.stl`, `pack_cover.stl` | 1 each, and 1 more of each for a spare pack |

[`fresh_air_plate.3mf`](hardware/fresh_air_plate.3mf) holds all four parts together, and [`fresh_air_monitor.step`](hardware/fresh_air_monitor.step) is for changing them in a CAD program.

**Strength.** These are computer simulations in PETG at 40 °C, with a wanted factor of 2. In this case, a pull of 20 N (about 2 kg) on the lid reached a factor of 7.4 with all four wall screws in. With only the two behind the pack, the same kind of case fell below 2, so use all four. The battery pack, its latch and its slots are the ones that our indoor sensors share. There, with the pack pulled at 20 N, the weakest part had a factor of 2.3. None of this is a physical test. It leaves out falls, poor prints, hotter places, wear, and the wall plugs. **Print one pack first and try its latch.** Fix the case to a wall and not to a ceiling, because a ceiling needs a second hold for the pack.

> [!NOTE]
> The case, the pack shell and the pack cover changed on 25 December 2026. Do not mix them with parts printed from earlier files.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads, and regulator VIN, GND |
| First 10 µF capacitor | between regulator VIN and GND |
| Second 10 µF capacitor | between regulator VOUT and GND |
| Regulator VOUT | Sensor board VDD (or VIN, VCC) |
| Regulator GND | Sensor board GND |
| Sensor board SCL | D6 |
| Sensor board SDA | D7 |

The CO2 sensor takes up to 205 mA in short bursts while it measures. It gets a regulator of its own, because it is not clear that the XIAO's 3V3 pin can give that much besides the radio. The regulator's legs are in a different order on other makes, so check the data sheet of yours. Leave the board's other pins open. The radio board uses D1 to D5 and D8 to D10, so leave those free too. The BAT pads are under the XIAO: solder that lead before the radio board covers them.

## Circuit board

The pictures of the board are [at the top of this page](#fresh-air-monitor).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The CO2 sensor stays on its own bought board on the other side of the inner wall, away from the warmth, and gets a plug.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/fresh_air_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

It measures 37 × 29 mm. It also holds the 3.3 V regulator for the CO2 sensor in its flat form (MCP1700T-3302E/TT) and a transistor that keeps a battery with swapped wires away from the electronics. That transistor is new compared with the hand wiring.

| File in [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| `fresh_air.kicad_pro` | Editing in KiCad 9. `board.py` is the short description that the board was made from |
| [`fabrication/fresh_air_gerbers.zip`](hardware/pcb/fabrication/fresh_air_gerbers.zip) | The board maker: 2 layers, 1.6 mm, lead-free finish |
| `fabrication/fresh_air_parts_list.csv`, `fresh_air_placement.csv` | Assembly. Choose the shop's part numbers yourself, and look at the maker's preview for each part's direction |
| [`fabrication/fresh_air_schematic.pdf`](hardware/pcb/fabrication/fresh_air_schematic.pdf), [`fresh_air_assembly_drawing.pdf`](hardware/pcb/fabrication/fresh_air_assembly_drawing.pdf) | Building and reviewing |

| Plug | Goes to |
|---|---|
| J1, JST PH, 2 pins | The spring contacts of the battery pack: + and − |
| J2, JST XH, 4 pins | The CO2 board: 1 V+, 2 GND, 3 SCL, 4 SDA. The order of the pins on CO2 boards differs, so go by their names |

**Putting the board together**

1. Solder the small parts, or have the board maker do it, and then the two sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on the board with these wires through the two inner holes, marked + and −. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of seven pins for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Before the battery comes near, check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. First power it from USB only, without the battery, and load the program. Then check the battery's plus and minus with a meter, and plug it in without USB. Do not connect a battery with swapped wires and USB together: the protection does not cover that.
6. Check that pin 1 of J2 gives 3.3 V before you connect the CO2 board.
7. Take the LoRa board off again, because one screw is under it. Cut the soldered pins under the board to 2 mm or less, and fasten it with three **M2 × 5 mm** screws. Longer ones can come through the floor of the case. Then plug the LoRa board on again, the right way round, with its antenna.

The case is the same for both ways of building. The board stands on three posts and a small rest, which the hand-wired parts fit between. In the 3D model it touches nothing else. To connect USB later, take the board out, because the case has no opening for it.

Not confirmed by a maker's drawing: the height of the LoRa board's sockets (we took 8.5 mm), the thickness of both radio boards, and the length of their pins. Measure a kit before you order boards.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**. The CO2 sensor needs no library.
3. Open `firmware/fresh_air`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Putting it together

First load the firmware and try everything on the table.

![Inside of the case: the sensor on its pillar between the vents, and the radio behind the inner wall](docs/images/inside.png)

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
2. Solder the two capacitors to the regulator's legs, close to it, and insulate each leg with heat-shrink tube. Before you connect the sensor board, power it and check with a meter that VOUT gives 3.3 V.
3. Solder everything else as in the wiring diagram, with the battery disconnected, and insulate every joint. All wires between the two chambers go through the slot in the inner wall. Close the rest of the slot with foam tape.
4. Stick the sensor board onto its pillar with foam tape. The metal box faces up. Keep tape, glue, water and fingers off its top, because the air goes in there.
5. Stick in the regulator and the radio on the other side of that wall, with the antenna flat along the outer wall. The wall keeps their warm air away from the sensor. With the [circuit board](#circuit-board), its three screws replace this step.
6. Fix the case to the wall with all four screws ([where](#where-to-put-it)), and then screw on the lid. The two screws at the ends are under the lid.
7. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, and do not solder onto the cell itself. No screw or wire end may touch the cell.
8. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.
9. Put the pack's two tabs into the slots, and press the other end down until it clicks.

## Where to put it

- On a wall in the shade, 1 to 1.5 m up, where people sit or sleep. Not right beside a face: breath on it gives a high reading.
- Away from windows, fans, the AC and the stove. Direct sun on the sensor disturbs it.
- Use all four screws: two pan head screws behind the battery pack, with heads under 3.5 mm high, and two countersunk ones beside the electronics, under the lid. Do not rely on mounting tape, because the pack is pulled each time you charge it. Leave a hand's width free around the vents.

## It needs fresh air once a week

CO2 sensors drift slowly. This one corrects itself: it takes the lowest CO2 that it met in about a week for outdoor air. So **air the room really well at least once a week**, best with the windows wide open for a few hours. If that is not possible, put the monitor in the shade by an open window or on a dry balcony for half a day.

**In a room that never gets fresh air it will slowly read too low, and then it warns too late or not at all.** A new sensor may also be off by more than usual during its first days.

## Check it

1. Outdoors, in the shade and away from traffic and people, it should show about 400 to 500 ppm after half an hour.
2. In a small closed room with a person in it, the number should climb with every reading. Open the window, and it should fall again.
3. To see the warning sooner, set `co2_high_ppm` a little above the present reading.
4. For the temperature, put it next to a thermometer you trust for an hour. If it differs, set `offset`: 10 adds 1.0 °C, and −5 takes off 0.5 °C. The humidity is corrected to match.

Do not test it with dry ice, a gas cylinder or a flame.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The monitor has its own card there.
2. Open the card's settings to give it a name and to change how it works.
3. If you live high up, set `height_m`. In Bengaluru, at about 900 m, the reading would otherwise be about a tenth too low.

| Name | Meaning |
|---|---|
| `co2_ppm` | carbon dioxide |
| `stuffy` | time to open a window |
| `temperature_c`, `humidity_percent` | temperature and relative humidity |
| `sensor_fault` | the sensor did not answer three times in a row, so look at its wires. The other readings are then left out |
| `battery_mv`, `battery_low` | its battery |

### Settings

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 900 | Time between reports. A warning is told at once |
| `co2_high_ppm` | 1000 | Open a window above this, from 400 to 5000 |
| `height_m` | 0 | Height above the sea, in metres. The sensor uses up to 3000 |
| `offset` | 0 | Added to the temperature, in tenths of a degree |

Change them on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the monitor again.

How often the air is measured is not a setting, because the sensor's own correction depends on it. It is `SAMPLE_EVERY_MIN` in [`config.h`](firmware/fresh_air/config.h).

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"co2_high_ppm": 1200}`. `{"link": "receiver"}` goes back to the home receiver.

## Battery

**Expected life: about five months on one charge.** This is a calculation from the makers' figures and not a measurement. A CO2 sensor needs far more power than a thermometer, so this is less than our other indoor sensors reach.

| What takes it | mAh a day |
|---|---|
| CO2 sensor, waiting (0.15 mA, all the time) | 3.6 |
| CO2 sensor, 96 measurements | 2.1 |
| Radio, controller, and the cell's own loss | 3 |
| **Together** | **8.7**, from about 1400 usable mAh |

Measuring every 5 minutes would leave about three and a half months, and every 30 minutes about six. The sensor could be switched off in between, but then it loses its correction by itself. A weak radio link and a hot room shorten the life.

There is no solar panel, because rooms are too dark for one. To charge:

1. Press the button at the pack's end toward the pack, and lift that end out. The monitor stays on the wall.
2. Plug a standard USB cable and charger into the pack's USB-C socket. It takes two to three hours.
3. Tabs in first, then press the other end down until it clicks.

A second pack avoids the gap. You can also charge the pack in place, but the charger's warmth makes the temperature read too high and the humidity too low meanwhile. The receiver says when the battery is low. When it is almost empty, the monitor stops measuring and only waits, so charge it soon. It cannot show that the pack is charging: the light on the charger board does that.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell.
> - Keep the pack and loose contacts away from small children. The magnets are dangerous if swallowed.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **Not a safety or health device.** It does not notice carbon monoxide, smoke, cooking gas, dust, or missing oxygen. CO2 is a sign of used air and says nothing about germs or other pollution.
- **Accuracy.** Sensirion made the SCD41 for indoor air. We have not measured how well it reads in this case. It depends on fresh air [once a week](#it-needs-fresh-air-once-a-week).
- **It is slow.** It measures every 15 minutes, and the air has to come in through the vents.
- **One spot only.** It knows the air where it hangs.
- **Not for wet places or outdoors.** The vents let water in.
- **Privacy.** The readings show when people are in a room. To the home receiver they are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the fresh air monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 160 x 135 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

What is **untested**: everything on real hardware. That is the fit of the printed parts, the latch and the contacts, the regulator during the sensor's bursts, the radio's range, the battery life, the accuracy in the case, how fast it follows the room, and how well the weekly correction works at one measurement every 15 minutes.

What to **improve**:

- One board with its own certified radio module, the sensor, the regulator and the charger, in place of the [carrier board](#circuit-board) for bought modules.
- Compare the SCD41 with Sensirion's newer STCC4, which is much cheaper and takes far less power, but is less accurate and needs a humidity sensor beside it.
- Calibration of each unit against a reference gas in a laboratory, and a way for the owner to calibrate it outdoors at the press of a button.
- A light on the case, green, yellow and red, that shows the air when somebody presses it.
- An injection-moulded case, with a dust filter over the sensor and a test of its delay.
- A battery pack with keyed contacts that cannot be shorted by a coin, a charger with a temperature sensor and a slower current, and a real fuel gauge.
- A key for each sensor instead of one for all, encryption on the home link, and signed updates.

**Standards and approvals** to look at with a test laboratory. This list is a starting point and not legal advice:

| Subject | Where to look |
|---|---|
| Radio in India | Equipment type approval from the WPC wing, for the 865 to 868 MHz band |
| Radio elsewhere | RED with EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Electrical safety and EMC | IEC 62368-1, EN 301 489 |
| Materials and waste | RoHS, and India's e-waste and battery waste rules |
| Connected products | ETSI EN 303 645 for security, LoRaWAN certification by the LoRa Alliance |
| Accuracy claims | ISO 16000-26 describes how to measure CO2 indoors. Calibration by an accredited laboratory, NABL in India |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/fresh_air`](firmware/fresh_air) | The program. `fresh_air.ino`, `air_logic.h` and `scd41.h` are about the air. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
