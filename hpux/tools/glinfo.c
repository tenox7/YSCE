/* glinfo.c - GL renderer for the visual YSFlight asks for, and a fill/draw speed test.

   Any GLX machine.  HP-UX 11i, 64-bit:
   gcc -O2 -DHPOGL_SUPPRESS_FAST_API -isystem /opt/graphics/OpenGL/include glinfo.c -o glinfo \
       -L/opt/graphics/OpenGL/lib/pa20_64 -lGL -L/usr/lib/pa20_64 -lXext -lX11 -lm
   (HP's libGL needs -lXext: XShm and Xdbe.)
   DISPLAY=:0 ./glinfo

   Prints the visual, renderer, extensions, then: clear+swap time, triangles a
   second in immediate mode, in a display list and with vertex arrays (20000 small
   2D triangles, color a vertex, 800x600), and the fill rate of blended quads. */
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <X11/Xlib.h>
#include <GL/gl.h>
#include <GL/glx.h>
static double now(void){ struct timeval tv; gettimeofday(&tv,NULL); return tv.tv_sec+tv.tv_usec*1e-6; }
int main(int ac,char **av)
{
	int attr[]={GLX_DOUBLEBUFFER,GLX_RGBA,GLX_DEPTH_SIZE,16,None};
	Display *d=XOpenDisplay(NULL); XVisualInfo *vi; GLXContext c; Window w; XSetWindowAttributes wa;
	int W=800,H=600,i,n,v; double t0,t1;
	if(!d){ printf("no display\n"); return 1; }
	vi=glXChooseVisual(d,DefaultScreen(d),attr);
	if(!vi){ printf("no visual\n"); return 1; }
	printf("visual 0x%lx depth %d class %d\n",(unsigned long)vi->visualid,vi->depth,vi->class);
	glXGetConfig(d,vi,GLX_DEPTH_SIZE,&v); printf("depth bits %d\n",v);
	glXGetConfig(d,vi,GLX_RED_SIZE,&v); printf("red bits %d\n",v);
	wa.colormap=XCreateColormap(d,RootWindow(d,vi->screen),vi->visual,AllocNone); wa.border_pixel=0;
	w=XCreateWindow(d,RootWindow(d,vi->screen),0,0,W,H,0,vi->depth,InputOutput,vi->visual,CWColormap|CWBorderPixel,&wa);
	XMapWindow(d,w); XSync(d,False);
	c=glXCreateContext(d,vi,NULL,True); glXMakeCurrent(d,w,c);
	printf("direct %d\nvendor %s\nrenderer %s\nversion %s\n",(int)glXIsDirect(d,c),glGetString(GL_VENDOR),glGetString(GL_RENDERER),glGetString(GL_VERSION));
	printf("extensions %s\n",glGetString(GL_EXTENSIONS));
	glViewport(0,0,W,H); glMatrixMode(GL_PROJECTION); glLoadIdentity(); glOrtho(0,W,0,H,-1,1); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
	glEnable(GL_DEPTH_TEST);
	/* clear + swap */
	t0=now(); for(i=0;i<100;i++){ glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glXSwapBuffers(d,w);} glFinish(); t1=now();
	printf("clear+swap %.2f ms\n",(t1-t0)*10.0);
	/* small triangles, immediate mode */
	n=20000; t0=now();
	for(i=0;i<5;i++){ int k; glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glBegin(GL_TRIANGLES);
		for(k=0;k<n;k++){ float x=(float)(k%200)*4,y=(float)((k/200)%150)*4; glColor3f(1,(k&255)/255.f,0); glVertex3f(x,y,0); glVertex3f(x+4,y,0); glVertex3f(x,y+4,0);} glEnd(); glXSwapBuffers(d,w);}
	glFinish(); t1=now(); printf("immediate: %.0f tris/s\n",5.0*n/(t1-t0));
	/* same in a display list */
	{ GLuint l=glGenLists(1); int k; glNewList(l,GL_COMPILE); glBegin(GL_TRIANGLES);
		for(k=0;k<n;k++){ float x=(float)(k%200)*4,y=(float)((k/200)%150)*4; glColor3f(1,(k&255)/255.f,0); glVertex3f(x,y,0); glVertex3f(x+4,y,0); glVertex3f(x,y+4,0);} glEnd(); glEndList();
	  t0=now(); for(i=0;i<5;i++){ glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glCallList(l); glXSwapBuffers(d,w);} glFinish(); t1=now(); printf("display list: %.0f tris/s\n",5.0*n/(t1-t0)); }
	/* vertex arrays */
	{ static float vtx[20000*9],col[20000*12]; int k; for(k=0;k<n;k++){ float x=(float)(k%200)*4,y=(float)((k/200)%150)*4; float *p=vtx+k*9,*q=col+k*12; int j;
		p[0]=x;p[1]=y;p[2]=0;p[3]=x+4;p[4]=y;p[5]=0;p[6]=x;p[7]=y+4;p[8]=0; for(j=0;j<3;j++){q[j*4]=1;q[j*4+1]=(k&255)/255.f;q[j*4+2]=0;q[j*4+3]=1;} }
	  glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_COLOR_ARRAY); glVertexPointer(3,GL_FLOAT,0,vtx); glColorPointer(4,GL_FLOAT,0,col);
	  t0=now(); for(i=0;i<5;i++){ glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glDrawArrays(GL_TRIANGLES,0,n*3); glXSwapBuffers(d,w);} glFinish(); t1=now(); printf("vertex arrays: %.0f tris/s\n",5.0*n/(t1-t0)); }
	/* fill rate: full-window quads with blending */
	glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
	t0=now(); for(i=0;i<50;i++){ glColor4f(1,1,1,0.1f); glBegin(GL_QUADS); glVertex2f(0,0); glVertex2f(W,0); glVertex2f(W,H); glVertex2f(0,H); glEnd(); } glFinish(); t1=now();
	printf("blended fill: %.1f Mpix/s\n",50.0*W*H/(t1-t0)/1e6);
	return 0;
}
