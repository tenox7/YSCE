/* xkey.c - send keys to the YSFlight window, for benchmark scripts.

   xkey [-c] KEY...    KEY: an X keysym name (space, F1, F2, Escape, a)
   -c  first move the pointer to the middle of the window (with no joystick
       the mouse is the stick: the middle is the stick centered)

   Finds the first window whose name has "Main Window" (the YSFlight title), sends KeyPress and
   KeyRelease with XSendEvent (no focus needed).

   HP-UX: gcc -O xkey.c -o xkey -L/usr/lib/pa20_64 -lX11 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

static Window Find(Display *d,Window w)
{
	Window root,parent,*child=NULL,found=0;
	unsigned int n=0,i;
	XTextProperty tp;
	/* the raw bytes of WM_NAME: the title can be COMPOUND_TEXT (XFetchName reads only STRING) */
	if(XGetWMName(d,w,&tp) && NULL!=tp.value)
	{
		int hit=(NULL!=strstr((char *)tp.value,"Main Window"));
		XFree(tp.value);
		if(hit)
		{
			return w;
		}
	}
	if(XQueryTree(d,w,&root,&parent,&child,&n))
	{
		for(i=0; i<n && 0==found; i++)
		{
			found=Find(d,child[i]);
		}
		if(NULL!=child)
		{
			XFree(child);
		}
	}
	return found;
}

int main(int ac,char **av)
{
	Display *d=XOpenDisplay(NULL);
	Window w;
	int i;
	if(NULL==d)
	{
		fprintf(stderr,"xkey: no display\n");
		return 1;
	}
	w=Find(d,DefaultRootWindow(d));
	if(0==w)
	{
		fprintf(stderr,"xkey: no YSFlight window\n");
		return 1;
	}
	for(i=1; i<ac; i++)
	{
		if(0==strcmp(av[i],"-c"))
		{
			XWindowAttributes wa;
			XGetWindowAttributes(d,w,&wa);
			XWarpPointer(d,None,w,0,0,0,0,wa.width/2,wa.height/2);
			XFlush(d);
		}
		else
		{
			XKeyEvent e;
			KeySym ks=XStringToKeysym(av[i]);
			if(NoSymbol==ks)
			{
				fprintf(stderr,"xkey: unknown key %s\n",av[i]);
				continue;
			}
			memset(&e,0,sizeof(e));
			e.display=d;
			e.window=w;
			e.root=DefaultRootWindow(d);
			e.subwindow=None;
			e.time=CurrentTime;
			e.same_screen=True;
			e.keycode=XKeysymToKeycode(d,ks);
			e.type=KeyPress;
			XSendEvent(d,w,True,KeyPressMask,(XEvent *)&e);
			XFlush(d);
			usleep(150000);
			e.type=KeyRelease;
			XSendEvent(d,w,True,KeyReleaseMask,(XEvent *)&e);
			XFlush(d);
			usleep(150000);
		}
	}
	XCloseDisplay(d);
	return 0;
}
