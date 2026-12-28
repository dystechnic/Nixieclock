Nixieclock: 4 x IN-14 Nixie clock with ESP32

[!CAUTION] Work in progress. Use entirely at your own risk. This design has not been built or tested on hardware. There is no guarantee that it is safe, or that it works at all. The clock uses 170 V DC, which can cause serious injury or death, and faults can cause fire. The author accepts no responsibility or liability whatsoever for injury to people or damage to property resulting from the use of anything in this repository. Only build it if you know how to work safely with high voltage.

Main board

Features
Four IN-14 tubes on removable plug-in modules, so a tube can be replaced without desoldering it from the main board
ESP32 with web interface and Home Assistant integration (MQTT discovery)
NTP time with DS3231 backup clock
Night mode (tubes off) on a schedule or from Home Assistant
Programmable leading zero blanking
"Slot machine" cathode poisoning prevention and a nightly deep-clean cycle
Programmable blue LED tube lighting and neon colon
OTA updates

The web interface and the Home Assistant entity names are currently in Dutch.

Project status
Part	Status
PCBs	Routed. DRC reports no unconnected pads and no electrical clearance errors (HV clearance 0.6 mm). Silkscreen, library and thermal relief warnings remain.
Firmware	All source files compile and the modules resolve against each other. No full PlatformIO build has been verified and it has not run on hardware.
Schematic	Not drawn. hardware/scripts/make_pcb.py serves as the netlist.
Enclosure	Not designed yet.

Check before ordering (print the boards at 1:1 scale): the IN-14 pin pattern on the tube module, the R-78E regulator and PTC fuse footprints, and the row spacing of your ESP32 board (25.4 mm assumed, many clones use 22.86 mm).

Repository layout
Path	Contents
src/, include/	Firmware
hardware/kicad/	KiCad 7 boards and routing files
hardware/gerbers/	Production files
hardware/scripts/	Board generator, routing import and module pin check
hardware/BOM.csv	Bill of materials (Dutch, semicolon separated)
Boards
Gerber file	Board	Size	Quantity
gerber_hoofdprint.zip	Main (tube) board	122 x 56 mm	1
gerber_buismodule.zip	Tube module	22 x 29 mm	4
gerber_stuurprint.zip	Control board	122 x 56 mm	1

2 layers, 1.6 mm, FR4. The two large boards share the same M3 hole positions and are stacked with 35 mm standoffs.

Tube modules
Top side: solder the LED first (flat on the board), then the IN-14.
Bottom side: two machined 1x7 male pin strips. The main board takes female strips X1A to X4B.
The bottom row is offset by 1.27 mm, so a module cannot be inserted rotated by 180 degrees.
Solder the pin strips while they are seated in the sockets, so they stay straight.
Only insert or remove a module with power off and high voltage discharged.
Wiring
From	To
Control board J7	Main board J1: 24-way ribbon cable, 1:1 (bottom side)
Control board J6	Main board J2: pin 1 HV, pin 2 GND
Control board J5	NCH8200HV module: 12V, GND (input), GND, HV (output)
Control board J4	DS3231: 3V3, GND, SDA, SCL (check the pin order on your module)

Power: 12 V DC, at least 1 A, 5.5 x 2.1 mm plug, centre positive.

ESP32 pins: SER 23, SCK 18, RCK 17, OE 16, colon 32, LEDs 25/26/27/33, I2C 21/22.

The NCH8200HV is mounted off-board; insulate and secure it. It has no shutdown pin, so 170 V stays present in night mode. If you use a ZS-042 RTC module with a CR2032 cell, remove its charging diode or resistor.

Assembly and first test

Always disconnect power, wait, and measure that the high voltage is gone (below 30 V) before touching anything. Measure with one hand.

Control board without ESP32 and HV module: apply 12 V and check for 5.0 V.
Flash the ESP32 over USB (see below) before stacking the boards.
Connect the ribbon cable and main board, without HV and tube modules. Check 5 V on pin 5 of each K155ID1.
Connect the HV module and check for about 170 V. Power off, then fit one tube module.
Measure the voltage across R1 and divide by 15000. Aim for 2 to 2.5 mA (30 to 37 V). Use a larger resistor if much higher, or a smaller one (for example 12k) if much lower.
Wrong digits? Change "Cijfercorrectie" (digit correction) in the web interface: at positions 0 to 9, enter the code that shows that digit.
Firmware

Open the repository root in VS Code with PlatformIO, or run:

sh
pio run -t upload
First use
Connect to the Wi-Fi network NixieKlok (password nixie1234) and open http://192.168.4.1.
Log in as admin / nixie1234, then enter your Wi-Fi and MQTT broker details.
Change the admin password. It is also used for OTA updates. The access point password is fixed in src/net_setup.cpp.

After that the clock is available at http://nixie.local. Holding BOOT for 3 seconds reopens the access point. The web interface uses plain HTTP, so keep it on a trusted network and never expose it to the internet.

Home Assistant

With an MQTT broker and the MQTT integration, the device appears automatically with night mode, night schedule, tube lighting, brightness and slot machine. A manual change lasts until the next scheduled transition. To let only Home Assistant control night mode, turn the night schedule off.

Regenerating the boards

Only needed if you change the design. Run the scripts from hardware/kicad/. They expect KiCad 7 on Linux. make_pcb.py build overwrites the routed boards, after which they must be autorouted (Freerouting) and finished with finish.py again. It also writes a new BOM.csv in the current folder.

Credits
Idea: oskar2517/nixie-clock (CC BY-NC-SA; no code copied)
Modular tube concept inspired by the NixieDIY 4-tube modular kit
IN-14 pin positions: judge2005/Eagle-and-KiCAD-Nixie-Libs
