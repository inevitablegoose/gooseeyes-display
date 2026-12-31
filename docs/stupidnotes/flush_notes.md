# framebuffers and displays and Arduino_GFX for stupid people (by the name of Virgil)
## mostly a place to dump my understanding of the damn thing haha

## what are these things
- display objects (Arduino_GFX (the object lol), Arduino_Canvas) are wrappers around pixel buffers
- which means they're just an long ass block of memory where pixel data is stored
    - no really it's just all in one block. it's a series (in the common sense) of pixel values that go one after the other
- stride is the number of bytes the start of one row of pixels to the next start. in terms of these displays it's the width (since we're not rotating them)
    - this is important because the pixel buffer itself doesn't mark the beginning and end of rows
- Arduino_GFX (the library) handles a lot of stuff that usually you'd have to figure out by yourself but it doesn't do dirty rectangle optimization which is why I'm writing this guide and implementing it myself

## what the hell is flushing
- we have a framebuffer setup. essentially we have two pixel buffers: we draw on and manipulate the "framebuffer" (canvas::framebuffer) and then when we're done and want to show our nice drawing we "flush" it to the display (canvas::display)
    - we do this because of flickering reasons and some other optimization bullshit
- we can flush the entire screen! 
    - this is slow. like you can visibly see the frames level of slow which is why we're bothering with flushing only part of it
- we can flush just part of the screen!
