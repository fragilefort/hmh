#include <X11/Xlib.h>
#include <stdio.h>

int main(int agrc, char * argv[]) {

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
            1, // Border width (in Pixels)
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

    XMapWindow(display, window);
    XSelectInput(
            display, 
            window, 
            ExposureMask | KeyPressMask | StructureNotifyMask
    );
    
    int is_running = 1;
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
                printf("ClientMessage, data.l[0] = %lu\n", (unsigned long)event.xclient.data.l[0]);

                if ((Atom)event.xclient.data.l[0] == wmDELETE)
                {
                    is_running = 0;
                }
            } break;
                case KeyPress:
                    {
                        fprintf(stdout, "Key is %u\n", event.xkey.keycode);
                    } break;
            }
        }
        // Game update goes here
    }

    XCloseDisplay(display);
    return 0;
}
