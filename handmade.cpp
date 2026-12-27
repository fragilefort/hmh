#include <X11/Xlib.h>
#include <stdio.h>
#include <sys/mman.h>
#include <errno.h>
#include <string.h>

#define internal static
#define local_persist static 
#define global_variable static


struct BackBuffer {
    void *Address;
    int Width;
    int Height;
    size_t Size;
};

global_variable int is_running = 1;
global_variable int BytesPerPixel = 4;
global_variable BackBuffer GlobalBackBuffer;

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
           perror("munamp");
           return;
       }

        Buffer->Address = NULL;
        Buffer->Width   = 0;
        Buffer->Height  = 0;
        Buffer->Size    = 0;

    }

    if (Width == 0 || Height == 0) 
    {
        // unmapped but not mapped again
        return;
    }

    size_t NewSize = (Width * Height) * BytesPerPixel;


    void *NewAdress = mmap(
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
    Buffer->Size    = NewSize;
}

internal void 
X11UpdateWindow(Window window, int X, int Y, int Width, int Height)
{

}

int main(int agrc, char * argv[]) {

    // A display is basically opening a connection with the X server
    Display * display = XOpenDisplay(NULL);
    if (!display) 
    {
        fprintf(stderr, "Cannot open display\n");
        return 1;
    }

    Window root = DefaultRootWindow(display);
    Window window = XCreateSimpleWindow(
            display, 
            root,
            50,50, // coordinates rel to parent window
            250,250, // Width and Hight
            5, // Border width (in Pixels)
            BlackPixel(display, 0), // Border color
            WhitePixel(display, 0)
    );

    Atom wmDELETE = XInternAtom(
            display,
            "WM_DELETE_WINDOW",
            False
    );
    
    XSetWMProtocols(
            display,
            window,
            &wmDELETE,
            1
    );

    XSelectInput(
            display, 
            window, 
            ExposureMask | KeyPressMask | StructureNotifyMask
    );

    XMapWindow(display, window);
    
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
                case KeyPress:
                {
                    fprintf(stdout, "Key is %u\n", event.xkey.keycode);
                } break;
                case ConfigureNotify:
                {
                    printf("ConfigureNotify: %d x %d\n",
                           event.xconfigure.width, event.xconfigure.height);
                } break;

                case Expose:
                {
                    printf("Expose: x=%d y=%d w=%d h=%d (count=%d)\n",
                           event.xexpose.x, event.xexpose.y,
                           event.xexpose.width, event.xexpose.height,
                           event.xexpose.count);
                    X11UpdateWindow(
                           window, 
                           event.xexpose.x, event.xexpose.y,
                           event.xexpose.width, event.xexpose.height
                    );
                } break;

            }
        }
        // Game update goes here
    }

    XCloseDisplay(display);
    return 0;
}
