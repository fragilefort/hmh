#include <X11/Xlib.h>
#include <stdio.h>
#include <sys/mman.h>

#define internal static
#define local_persist static 
#define global_variable static

global_variable int is_running = 1;

internal void
XUpdateBackBuffer(int Width, int Height)
{

    int BytesPerPixel = 4;
    int MmapMemorySize = (Width*Height) * BytesPerPixel;
    mmap(
        NULL,
        MmapMemorySize,
        PROT_READ | PROT_WRITE,
        MAP_ANON,
        -1,
        0,
    );
}

internal void 
X11UpdateWindow(Window window, int X, int Y, int Width, int Height)
{

};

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
                    )
                } break;

            }
        }
        // Game update goes here
    }

    XCloseDisplay(display);
    return 0;
}
