---
title: "desk pomodoro clock"
github: "https://github.com/ggpogy123/pomodoro-clock"
description: "A custom PCB Pomodoro timer desk clock powered by an ESP32 and 16x2 I2C LCD, housed in a 3D printed enclosure. made this to help me focus during study hours."
created_at: "2026-12-09"
total_time: "10h"
---

# December 9, 2026: Made the schematic
<!-- fabricate:entry 5644 -->

Made the schematic of my project after checking what all did my project requires, i am using 3 buttons, 1 buzzer, 1 screen and a 30 pin esp(to make the total size of the project smaller).
![](https://fabricate.hackclub-assets.com/712c4b26a1223e68ffb86a7307ab1ecab0687a31d0c63a9aaff7cca5ee4d8dcc/image-png/image.png)
I got stuck when kicad threw these errors and had to browse the internet to fix that. basically this issue tells that kicad doesnt know where the board is being powered from so i just added two pwr flags to remove those issues.
![](https://fabricate.hackclub-assets.com/ec5b60198404c20fd9a75440d3ac2270189dd3018225ea6eaad2a4be56d1e71f/image-png/image.png)
![](https://fabricate.hackclub-assets.com/b959918c14ed9d41b6096bbefc7b3d52b10489fdc0a7eca2e8916e5de79091b5/image-png/image.png)
I will begin with the pcb setup now.

**Total time spent: 1h 12m**

# December 10, 2026: Assigned the footprints and routed the pcb
<!-- fabricate:entry 5724 -->

I assigned all of the footprints and routed the pcb after deciding upon the dimensions i was proceeding with. first i made the edge cuts layer of 90x70 mm and then i made a silkscreen indicating the location of the screen. I then added the mouting screws leaving 2.5mm spacing from the corners both for the lcd and the whole pcb. After this added all the switches at the bottom a a buzzer to the left of it. After this i started routing, it was fairly simple as i have done a little bit of routing earlier and this project isnt that complex. 
![](https://fabricate.hackclub-assets.com/f49829f2673c791a08924511885c51d068ee059770762699663fa7514f66a287/image-png/image.png)

![](https://fabricate.hackclub-assets.com/80bd00bf83212bdd6eec23a8d00182c1a6500c5d0a7c3e25815c52704dea956c/image-png/image.png)
![](https://fabricate.hackclub-assets.com/9b2759233fa845b6f4b296b16d3de5bb6a42ff1ba4330a4b023960c26be57561/image-png/image.png)

![](https://fabricate.hackclub-assets.com/94c4855edd0e9afc55ef59aea46d5c5efe08c7ec3b91d9396f277d4f78c16ace/image-png/image.png)


After routing i discovered some issues when i did a sanity check using an ai which were as follows: 
 ` 2 Quick Fixes Needed in Your Schematic (pomodoro-clk.kicad_sch):

Swap +5V and GND on J2 (CRITICAL — prevents a 5V-to-GND short!):

On a 30-pin ESP32 DevKit V1, Pin 14 is GND and Pin 15 (corner) is VIN (+5V).
Right now your J2 has Pin 14 = +5V and Pin 15 = GND. Swap them!

Move SDA from J1 Pin 4 to J1 Pin 5:

Pin 4 on the DevKit V1 is RX0 (USB Serial), while Pin 5 is GPIO 21 (SDA).
Move the SDA label to J1 Pin 5, and put a No-Connect (Q) on J1 Pin 4. `

I changed whatever was asked and this is the complete routed pcb.

![](https://fabricate.hackclub-assets.com/14bc8348a4b5d3d8261d9ee500a02722510a75c1a2f4a49288ca01af8b00627e/image-png/image.png)
![](https://fabricate.hackclub-assets.com/3a6718fbbcd57ba7df8ac164ae257accd88f36aaceb4b12e62fe370425f5f8eb/image-png/image.png)

The DRC is clean as well ignoring the courtyard overlaps which are just footprints overlapping with one other
![](https://fabricate.hackclub-assets.com/c2d45deb61e7df649ce1ba9a5baf572e7b20a2f1d19dd9dfacb9accf8affb11c/image-png/image.png)

**Total time spent: 3h 30m**

# December 11, 2026: Made the 3d enclosure in fusion 360
<!-- fabricate:entry 5792 -->

After finishing the pcb i exported it from kicad and imported it into fusion 360 to build the case around it. First i sketched a 98x78 mm rectangle around the 90x70 mm pcb, filleted the corners by 4mm and extruded it to make the outer body of the case.
![](https://fabricate.hackclub-assets.com/d634b1c10ee61ecf22934b3afed365f0ee95c79becb5ebf617e26c60a34033cc/image-png/image.png)



Then i made the 3mm front plate with a 72x25 mm cutout for the lcd and projected the button and buzzer spots from the pcb to cut holes for them (9mm for the 3 buttons and 12.6mm for the buzzer). I also made a cutout on the left side wall for the usb cable.
![](https://fabricate.hackclub-assets.com/e6596b5ee3f41aa5fddae5adb9c443062a6637ec32e473bd4d4adac2c2d89009/image-png/image.png)


When i looked at the model from behind i realised the back of the pcb and the esp32 were completely open, so i made a seperate 2.5mm back lid with a small inner lip so it just snaps in snugly from behind.

![](https://fabricate.hackclub-assets.com/f0b2485de4fe92742619b0ec1e21cf26424ea21ed32dae9457247170f2bdba20/image-png/image.png)


![](https://fabricate.hackclub-assets.com/4a83c08ab6c7115e922b133006b081f6aa795c77bb74a0a3d6bcf4bed282bd2e/image-png/image.png)

Finally exported the main enclosure and the back lid as stls along with the step file for the repo.

**Total time spent: 3h**

# December 11, 2026 (entry 2): Made the BOM and readme
<!-- fabricate:entry 5916 -->

Today i spent time making the BOM and checking stock and prices online to fit everything under the $50 grant. I switched from jlcpcb to robu pcb service to avoid customs fees in India. I compared robu.in and electronicscomp to cut down costs and tried to group items together for cheaper shipping and found the soldering iron way cheaper on electronicscomp than on robu. Total came out to around $43.48 including shipping and gst. Also wrote up the readme with the schematic, pcb, cad preview and pinouts.
![](https://fabricate.hackclub-assets.com/f49fe85ada3fa1e61fec21144d51340918a175b7a29d7bd29dbf8ebeb81dfe11/image-png/image.png)
![](https://fabricate.hackclub-assets.com/3844a33f94f2df225401d71c168544f220ef8b802930fcfdcd20e8c1942e8cea/image-png/image.png)

**Total time spent: 2h**

# December 11, 2026 (entry 3): Added the firmware
<!-- fabricate:entry 5932 -->

I have added the firmware in the github repo. It has been completely made with ai and i havent tested it yet as i dont have the means to test it right now.

it uses 3 buttons play pause and skip.

play starts the timer, pause pauses it while skip changes the mode between work and break. it also connects to an online server to display the current time and falls back to only pomodoro without time if wifi isnt available.


![](https://fabricate.hackclub-assets.com/731dd6a125fdd2d1fccba74c13ca3493b5b68e74b70289e53f18522417b9fef6/image-png/image.png)

**Total time spent: 18m**
