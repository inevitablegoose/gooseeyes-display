# flushing and dirty rects and framebuffers and displays and Arduino_GFX for stupid people (by the name of Virgil)
mostly a place to dump my understanding of the damn thing haha

## what are these things
- display objects (Arduino_GFX (the object lol), Arduino_Canvas) are wrappers around pixel buffers
- which means they're just an long ass block of memory where pixel data is stored
    - no really it's just all in one block. it's a series (in the common sense) of pixel values that go one after the other
- stride is the number of pixels the start of one row of pixels to the next start. in terms of these displays it's the width (since we're not rotating them)
    - this is important because the pixel buffer itself doesn't mark the beginning and end of rows
- Arduino_GFX (the library) handles a lot of stuff that usually you'd have to figure out by yourself but it doesn't do dirty rectangle optimization which is why I'm writing this guide and implementing it myself

## what the hell is flushing
- we have a framebuffer setup. essentially we have two pixel buffers: we draw on and manipulate the "framebuffer" (canvas::framebuffer) and then when we're done and want to show our nice drawing we "flush" it to the display (canvas::display)
    - we do this because of flickering reasons and because it's way cheaper to draw to memory instead of straight to the display
- we can flush the entire screen! 
    - this is slow. like you can visibly see the frames level of slow which is why we're bothering with flushing only part of it
- we can flush just part of the screen!
    - through the magic of dirty rectangle optimization (waoh) 
    - we define a rectangle surrounding the changes we made and then change just those pixels

## ok so how do we do that
- we have canvas::dirtyBox which is an object of type canvas::dirty_rect in which we pass a position, width and height
    - it keeps track of if there's a dirty region at all and the exact bounds of the box based on previous and current values we give it
- canvas::flush_all() flushes the entire screen
- canvas::flush_dirty() flushes the region in dirtyBox. it checks if there's a dirty region and calls board::flush_rect()
- board::flush_rect() is the meat of the whole thing
    - it's defined by board. because RGB parallel and SPI (QSPI included) interfaces differ based on what you do
### the core of the thing
- we need to transfer pixels from canvas::framebuffer to canvas::display
    - how exactly you do that differs by interface which is why we have both flush_rect_tft() and flush_rect_rgb()
- For RGB. we take the raw pixel buffers of both canvas::display and canvas::framebuffer
    - for the bounds of the rectangle we take the pixel data of what is in canvas::framebuffer and just copy it over to canvas::display
- for QSPI we take whatever's in canvas::framebuffer and put it on the display through writePixels()
- we do this line by line
    - to get to the right y position we multiply y by stride (since each row is just a series of pixels stride long) and then we add x
    - memcpy() and writePixels() (in Arduino_GFX) lets us copy and paste pixel data it needs a starting point, what we're copying and the length (writePixels wants pixels, memcpy wants bytes so w * 2)
- for RGB parallel screens we then need to actually update the cache of the CPU. we just update the dirty rows
    - SPI screens don't need that haha
