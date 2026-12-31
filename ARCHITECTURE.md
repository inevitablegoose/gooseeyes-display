# gooseeyes-display architecture
eyes of goose. gooseeyes.

**Status:** mid-rewrite. here be geese things will change
## current stuff
- there's a plan, a layout and some rudimentary documentation
- each display is connected to one ESP32 (S3 for now)
    - tested on waveshare and adafruit boards see src/boards/README.md
## future stuff
- the display boards are connected to a separate controller that sends commands to each board
    - this is a separate piece of hardware (with different software)
    - rn the controller just sends the same commands to all boards connected
    - both boards run the same firmware, and the rig handles which side it is
- the board spits out an access point which doesn't do anything right now
- custom eye and rig assets
    - make the access point where you can set config and upload eye art
    - CUSTOM EYE ART BEFORE RELEASE!!!!!
- a littlefs filesystem is set up to store eye art and config 
- controls that aren't just putting everything on the serial protocol
- controls that isn't literally just sending the same data to 2 eye boards
    - synchronization?
- state machine defined in the rig asset so we have custom controllers (like unity animation controllers)
## libraries used
[CNMAT/OSC](https://github.com/CNMAT/OSC)

[Arduino_GFX](https://github.com/moononournation/Arduino_GFX)
## current program layout
```mermaid
flowchart TD;
    setup["setup()"] --> board
    setup --> |"littlefs setup"|asset
    
    board["board, board setup"]
    board --> |board specific .cpp file|board
    board --> |"passes *initdisplay"| canvas
    board --> |"gives set_backlight()"| inout
    inout <--> |"settings menu"| rig

    inout[io, Input-Output]
    s["serial protocol"] -->|"(currently the only form of real time control)"|inout
    w["access point"] <-->|config|inout
    b["bluetooth, ESP-NOW"] -.->|"(future) control"|inout 
    inout <--> |"uploading eye assets"| asset

    asset["assets, Eye Assets (rigging info, art)"]
    asset --> |"rig and clean art"|rig
    asset -.-> |"(future) parsing state machine"|asset

    inout --> |"rig, control data"|rig
    rig <--> |"modifies canvas, gets status"|canvas
    canvas <-->|"tracks dirty rects"|canvas
    canvas["canvas, arduino_gfx framebuffer and display"] --> |"flushes framebuffer"|display[the actual physical display]

```
