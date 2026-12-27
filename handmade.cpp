#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <sys/mman.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>

#define internal static
#define local_persist static 
#define global_variable static


struct BackBuffer {
    void    *Address;
    int     Width;
    int     Height;
    int     Pitch;
    size_t  Size;
};

struct X11Window {
    Display             *display;
    Window              window;
    GC                  gc;
    XWindowAttributes   *WA;

};

global_variable int is_running = 1;
global_variable int BytesPerPixel = 4;
global_variable BackBuffer GlobalBackBuffer;
global_variable X11Window MainWindow;

internal void
XUpdateBackBuffer(int Width, int Height, BackBuffer *Buffer)
{
    if (Height == Buffer->Height && Width == Buffer->Width) 
    {
        return;
    }


    if (Buffer->Address) 
    {
       if (munmap(Buffer->Address, Buffer->Size) == -1)
       {
           perror("munmap");
           return;
       }

        Buffer->Address = NULL;
        Buffer->Width   = 0;
        Buffer->Height  = 0;
        Buffer->Pitch   = 0;
        Buffer->Size    = 0;


    }

    if (Width == 0 || Height == 0) 
    {
        // unmapped but not mapped again
        return;
    }

    size_t NewSize = (size_t)Width * Height * BytesPerPixel;


    void *NewAddress = mmap(
        NULL,
        NewSize,
        PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1,
        0
    );

    // invalidate BackBuffer so it will not get unmapped
    if (NewAddress == MAP_FAILED) 
    {
        perror("mmap");
        return;
    }

    Buffer->Address = NewAddress;
    Buffer->Width   = Width;
    Buffer->Height  = Height;
    Buffer->Pitch   = Width*BytesPerPixel;
    Buffer->Size    = NewSize;

}

internal void 
X11UpdateWindow(X11Window *Win, BackBuffer* Buffer)
{
    if(!Buffer->Address) 
    {
        return;
    }

    XImage *Image = XCreateImage(
            Win->display,
            Win->WA->visual,
            Win->WA->depth,
            ZPixmap,
            0,
            (char *)Buffer->Address,
            Buffer->Width,
            Buffer->Height,
            (BytesPerPixel*8),
            Buffer->Pitch
        );

    if (!Image) 
    {
        fprintf(stderr, "ERROR: XCreateImage failed (returned NULL)\n");
        return;
    }

    XPutImage(
            Win->display,
            Win->window,
            Win->gc,
            Image,
            0, 0,
            0, 0,
            Buffer->Width,
            Buffer->Height
        );

    // We free the pixels memory in updatebackbuffer
    Image->data = NULL;
    XDestroyImage(Image);
}

internal void
RenderWeirdGradient(BackBuffer *Buffer, int XOffset, int YOffset)
{

    uint8_t *Row = (uint8_t *)Buffer->Address;
    for(int Y = 0;
        Y < Buffer->Height;
        ++Y)
    {
        uint32_t *Pixel = (uint32_t *)Row;
        for(int X = 0;
            X < Buffer->Width;
            ++X)
        {
            uint8_t Blue = (X + XOffset);
            uint8_t Green = (Y + YOffset);

            *Pixel++ = ((Green << 8) | Blue);
        }

        Row += Buffer->Pitch;
    }
}


int main(int agrc, char * argv[]) {

    // A display is basically opening a connection with the X server
    Display * display = XOpenDisplay(NULL);
    if (!display) 
    {
        fprintf(stderr, "ERROR: cannot open display\n");
        return 1;
    }

    Window root = DefaultRootWindow(display);
    Window window = XCreateSimpleWindow(
            display, 
            root,
            50,50,          // coordinates rel to parent window
            250,250,        // Width and Hight
            3,              // Border width
            0,
            0 
    );

    XWindowAttributes WA = {0};
    XGetWindowAttributes(display, window, &WA);

    GC gc = XCreateGC(display, window, 0, NULL);

    MainWindow.display = display;
    MainWindow.window = window;
    MainWindow.gc = gc;
    MainWindow.WA = &WA;


    // Thank you stack overflow
    Atom wmDELETE = XInternAtom(
            MainWindow.display,
            "WM_DELETE_WINDOW",
            False
    );
    
    XSetWMProtocols(
            MainWindow.display,
            MainWindow.window,
            &wmDELETE,
            1
    );

    XSelectInput(
            MainWindow.display, 
            MainWindow.window, 
            ExposureMask | KeyPressMask | StructureNotifyMask
    );

    XMapWindow(MainWindow.display, MainWindow.window);
    int XOffset = 0;
    int YOffset = 0;

    while(is_running) 
    {
        while(XPending(display)) 
        {
            XEvent event;
            XNextEvent(display, &event);

            switch(event.type)
            {
                case ClientMessage:
                {
                    fprintf(stdout, "ClientMessage, data.l[0] = %lu\n", 
                            (unsigned long)event.xclient.data.l[0]);

                    if ((Atom)event.xclient.data.l[0] == wmDELETE)
                    {
                        is_running = 0;
                    }
                } break;
                case ConfigureNotify:
                {
                    printf("ConfigureNotify: %d x %d\n",
                           event.xconfigure.width, event.xconfigure.height);

                    XUpdateBackBuffer(event.xconfigure.width,
                                      event.xconfigure.height,
                                      &GlobalBackBuffer);
                } break;

                case Expose:
                {
                    printf("Expose: x=%d y=%d w=%d h=%d (count=%d)\n",
                           event.xexpose.x, event.xexpose.y,
                           event.xexpose.width, event.xexpose.height,
                           event.xexpose.count);

                    // TODO(frile): is redrawing the whole thing a performance bottleneck?
                    if (event.xexpose.count == 0)
                    {
                        X11UpdateWindow(&MainWindow, &GlobalBackBuffer);
                    }

                } break;

            }
        }

        RenderWeirdGradient(&GlobalBackBuffer, XOffset, YOffset);

        X11UpdateWindow(&MainWindow, &GlobalBackBuffer);
        XSync(display, False);

        YOffset +=2;
        ++XOffset;
    }

    XCloseDisplay(display);
    return 0;
}
