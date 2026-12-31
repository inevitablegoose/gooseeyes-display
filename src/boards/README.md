Things that are specific to particular boards and displays. This is in /src instead of /lib because platformio needs to be able to filter out source files based on the specific hardware

## Tested Boards and Displays
- Adafruit Qualia ESP32-S3 RGB666:
    - 2.8" 480x480 Round
    - 4.0" 720x720 Round
- Waveshare ESP32-S3-LCD-1.85
- Waveshare ESP32-S3-LCD-1.28
- Waveshare ESP32-S3-LCD-2.8C
## Untested Boards that are in the firmware:
- Adafruit Qualia ESP32-S3 RGB666:
    - 2.1" 480x480 Round
    - 3.4" 480x480 Square
    - 4.0" 480x480 Square
    - 4.0" 720x720 Square
    - 3.2" 320x820 Rectangle
    - 3.7" 240x960 Rectangle
    - 4.58" 320x960 Rectangle

canvas::flush_dirty_rect() is in here too. this is because different displays vary based on how they handle dirty rectangles.

there is some AI generated code used mostly verbatim (as of now it's the waveshare board drivers). Everything in tested has been tested on real hardware. 
This is mainly because I don't find writing drivers fun haha
