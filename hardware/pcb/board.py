"""Fresh air monitor board for its own version of the shared indoor case. x and y are the case's own (as in case.part.txt)."""
import re, boardkit
from boardkit import Board, run

def with_supply_flag(write):
    """The regulator is fed from BAT+ through the MOSFET. Its flag tells KiCad's check that this line really has a supply."""
    def wrapped(b, folder):
        write(b, folder); f = folder / f"{b.name}.kicad_sch"; s = f.read_text()
        i = s.index('(symbol (lib_id "power:PWR_FLAG")'); flag = s[i:s.index("(instances", i)] + s[s.index("(instances", i):s.index("\n", s.index("(instances", i))]
        x, y = map(float, re.search(r"\(at ([\d.]+) ([\d.]+)", flag).groups()); y += 25.4; id = boardkit.uid
        new = re.sub(r"\(at ([\d.]+) ([\d.]+)", lambda m: f"(at {m[1]} {float(m[2]) + 25.4:.2f}", flag).replace("#FLG01", "#FLG02").replace(id(b.name + "#FLG01"), id(b.name + "#FLG02"))
        new += (f'\n(wire (pts (xy {x:.2f} {y:.2f}) (xy {x:.2f} {y + 2.54:.2f})) (stroke (width 0) (type default)) (uuid "{id(b.name + "flagwire")}"))'
                f'\n(label "BAT+" (at {x:.2f} {y + 2.54:.2f} 270) (effects (font (size 1.27 1.27)) (justify right bottom)) (uuid "{id(b.name + "flaglabel")}"))\n')
        f.write_text(s[:i] + new + s[i:])
    return wrapped
boardkit.write_schematic = with_supply_flag(boardkit.write_schematic)

# The whole board stays on the radio's side of the inner wall, so that its copper carries no heat to the CO2 sensor
b = Board("fresh_air", "Fresh air (CO2) monitor board",
          outline=[(-4.65, 41.6), (32.4, 41.6), (32.4, 70.7), (-4.65, 70.7)],
          radius=0.6, holes=[(-2.4, 43.9, 2.2), (29.6, 43.9, 2.2), (26.6, 64.0, 2.2)],
          texts=[(t, 16.45, y, {"size": 0.8}) for t, y in (("1 V+", 46.9), ("2 G", 45.6), ("3 CL", 44.3), ("4 DA", 43.0))] + [("+", 20.8, 42.2, {"size": 0.8}), ("-", 22.8, 42.2, {"size": 0.8})],
          notes=["Pins as in fresh_air.ino: D6 SCL, D7 SDA. D0 is free.",
                 "The SCD41 board brings its own pull-up resistors on SCL and SDA, to its own 3.3 V."])
b.core(xiao=(4.5, 58.9), wio=(23.1, 58.9), rot=0, d0=None, d6="SCL", d7="SDA")
b.parts[0].ref_at = (2.5, 2.5); b.parts[1].ref_at = (4.0, -4.4)   # each name on its own board
b.battery(plug=(20.8, 45.7), fet=(19.4, 50.6), res=(24.4, 50.6))
b.radio_caps(c10u=(18.75, 64.4), c100n=(22.4, 64.4))
B = "3.3 V supply of the CO2 sensor (bursts of up to 205 mA)"
b.add("U3", "Regulator_Linear:MCP1700x-330xxTT", "Package_TO_SOT_SMD:SOT-23", "MCP1700-3302E/TT", {1: "GND", 2: "SENSOR_PWR", 3: "BAT+"},
      (22.6, 57.4), 0, "MCP1700T-3302E/TT", "Regulator 3.3 V 250 mA, 1.6 uA, SOT-23, pins 1 GND, 2 VOUT, 3 VIN", B)
b.cap("C3", "10uF", {1: "BAT+", 2: "GND"}, (27.0, 57.4), 90, "0805", "X5R 10 V", B)
b.cap("C4", "10uF", {1: "SENSOR_PWR", 2: "GND"}, (18.4, 57.4), 90, "0805", "X5R 10 V", B)
b.jst("J2", "XH", 4, "CO2 SENSOR", {1: "SENSOR_PWR", 2: "GND", 3: "SCL", 4: "SDA"}, (4.4, 45.3), 0, None, "CO2 sensor board (SCD41)")
run(b)
