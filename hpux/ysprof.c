/* ysprof.c - a flat CPU profiler for HP-UX (no rebuild with -pg needed).

   YSPROF=/tmp/prof.txt ./ysflight64_gl1
   kill -USR1 <pid>      writes the samples ("pc rp mrp" in hex a line) to $YSPROF

   Every 10 ms of process CPU time (ITIMER_PROF) SIGPROF records the PC of the
   thread it hits. Map the PCs to functions with nm. Does nothing without YSPROF.
*/
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <ucontext.h>
#include <stdint.h>
#include <stdio.h>
#include <dlfcn.h>
#include <X11/Xlib.h>
#include <GL/glx.h>
#if defined(__hpux)
#include <dl.h>
#endif

#define YSPROF_MAX 400000

/* 3 words a sample: PC, rp (gr2: return of a normal call), mrp (gr31: return of a millicode call) */
static uint64_t samples[YSPROF_MAX*3];
static volatile int nSample=0;
static const char *outName=NULL;

static void OnProf(int sig,siginfo_t *si,void *ctx)
{
	uint64_t ip=0;
	(void)sig;
	(void)si;
#if defined(__hpux)
	{
		/* HP-UX: uc_mcontext is the save_state; a 64-bit process has wide registers */
		save_state_t *ss=&((ucontext_t *)ctx)->uc_mcontext;
		ip=ss->ss_wide.ss_64.ss_pcoq_head;
		if(nSample<YSPROF_MAX)
		{
			samples[nSample*3  ]=(ip&~(uint64_t)3);
			samples[nSample*3+1]=(ss->ss_wide.ss_64.ss_rp&~(uint64_t)3);
			samples[nSample*3+2]=(ss->ss_wide.ss_64.ss_gr31&~(uint64_t)3);
			nSample++;
		}
	}
#endif
}

static void OnDump(int sig)
{
	char line[20];
	int fd,i,k;
	(void)sig;
	fd=open(outName,O_WRONLY|O_CREAT|O_TRUNC,0644);
	if(fd<0)
	{
		return;
	}
	/* "pc rp mrp" a line */
	for(i=0; i<nSample*3; i++)
	{
		uint64_t v=samples[i];
		for(k=15; k>=0; k--)
		{
			line[k]="0123456789abcdef"[v&15];
			v>>=4;
		}
		line[16]=(2==i%3 ? '\n' : ' ');
		write(fd,line,17);
	}
#if defined(__hpux)
	/* then the shared libraries: "L <text start> <text end> <path>" */
	{
		struct shl_descriptor *desc;
		int idx;
		for(idx=-1; 0==shl_get(idx,&desc); idx++)
		{
			uint64_t a[2];
			int j;
			a[0]=(uint64_t)desc->tstart;
			a[1]=(uint64_t)desc->tend;
			write(fd,"L ",2);
			for(j=0; j<2; j++)
			{
				uint64_t v=a[j];
				for(k=15; k>=0; k--)
				{
					line[k]="0123456789abcdef"[v&15];
					v>>=4;
				}
				line[16]=' ';
				write(fd,line,17);
			}
			write(fd,desc->filename,strlen(desc->filename));
			write(fd,"\n",1);
		}
	}
#endif
	close(fd);
}

static void YsProfStart(void) __attribute__((constructor));
static void YsProfStart(void)
{
	struct sigaction sa;
	struct itimerval it;

	outName=getenv("YSPROF");
	if(NULL==outName || 0==outName[0])
	{
		return;
	}

	memset(&sa,0,sizeof(sa));
	sa.sa_sigaction=OnProf;
	sa.sa_flags=SA_SIGINFO|SA_RESTART;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGPROF,&sa,NULL);

	memset(&sa,0,sizeof(sa));
	sa.sa_handler=OnDump;
	sa.sa_flags=SA_RESTART;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGUSR1,&sa,NULL);

	it.it_interval.tv_sec=0;
	it.it_interval.tv_usec=10000;
	it.it_value=it.it_interval;
	setitimer(ITIMER_PROF,&it,NULL);
}

static void WReport(int nFrame);

/* frames a second: glXSwapBuffers here wins over libGL's, and calls it */
static double NowSec(void)
{
	struct timeval tv;
	gettimeofday(&tv,NULL);
	return (double)tv.tv_sec+(double)tv.tv_usec*1e-6;
}

void glXSwapBuffers(Display *dpy,GLXDrawable drawable)
{
	static void (*realSwap)(Display *,GLXDrawable)=NULL;
	static int fpsOn=-1,nFrame=0;
	static double t0=0.0,inSwap=0.0;
	double a,b;

	if(NULL==realSwap)
	{
		realSwap=(void (*)(Display *,GLXDrawable))dlsym(RTLD_NEXT,"glXSwapBuffers");
		fpsOn=(NULL!=getenv("YSFPS") ? 1 : 0);
		t0=NowSec();
	}
	a=NowSec();
	realSwap(dpy,drawable);
	if(1!=fpsOn)
	{
		return;
	}
	b=NowSec();
	inSwap+=b-a;
	nFrame++;
	if(b-t0>=5.0)
	{
		fprintf(stderr,"YSFPS %.1f fps, %.0f%% in swap\n",(double)nFrame/(b-t0),100.0*inSwap/(b-t0));
		WReport(nFrame);
		nFrame=0;
		inSwap=0.0;
		t0=b;
	}
}

/* YSFPS=2: also count and time these GL calls a frame (wrapped like glXSwapBuffers) */
enum
{
	W_CLEAR,W_FLUSH,W_FINISH,W_DRAWPIXELS,W_BITMAP,W_TEXIMAGE,W_TEXSUBIMAGE,W_CALLLIST,W_CALLLISTS,
	W_RASTERPOS,W_GETINTEGERV,W_GETDOUBLEV,W_PUSHATTRIB,W_BEGIN,W_NEWLIST,W_TEXPARAM,W_BINDTEX,W_N
};
static const char *const wName[W_N]=
{
	"Clear","Flush","Finish","DrawPixels","Bitmap","TexImage2D","TexSubImage2D","CallList","CallLists",
	"RasterPos","GetIntegerv","GetDoublev","PushAttrib","Begin","NewList","TexParameter","BindTexture"
};
static long wCount[W_N];
static double wTime[W_N];
static int wOn=-1;

static void *RealGl(const char *name)
{
	return dlsym(RTLD_NEXT,name);
}
static int WOn(void)
{
	if(wOn<0)
	{
		const char *e=getenv("YSFPS");
		wOn=(NULL!=e && '2'==e[0] ? 1 : 0);
	}
	return wOn;
}
static void WReport(int nFrame)
{
	int i;
	if(1!=WOn() || nFrame<=0)
	{
		return;
	}
	fprintf(stderr,"YSGL a frame:");
	for(i=0; i<W_N; i++)
	{
		if(0<wCount[i])
		{
			fprintf(stderr," %s %.1f/%.2fms",wName[i],(double)wCount[i]/nFrame,1000.0*wTime[i]/nFrame);
		}
		wCount[i]=0;
		wTime[i]=0.0;
	}
	fprintf(stderr,"\n");
}

/* timed: the call and its time; counted: the call only */
#define YSW_TIMED(idx,ret,name,params,args) \
ret name params \
{ \
	static ret (*real)params=NULL; \
	double a; \
	if(NULL==real) real=(ret (*)params)RealGl(#name); \
	if(1!=WOn()) { return real args; } \
	a=NowSec(); \
	real args; \
	wTime[idx]+=NowSec()-a; \
	wCount[idx]++; \
}
#define YSW_COUNTED(idx,ret,name,params,args) \
ret name params \
{ \
	static ret (*real)params=NULL; \
	if(NULL==real) real=(ret (*)params)RealGl(#name); \
	wCount[idx]++; \
	real args; \
}

YSW_TIMED(W_CLEAR,void,glClear,(GLbitfield m),(m))
YSW_TIMED(W_FLUSH,void,glFlush,(void),())
YSW_TIMED(W_FINISH,void,glFinish,(void),())
YSW_TIMED(W_DRAWPIXELS,void,glDrawPixels,(GLsizei w,GLsizei h,GLenum f,GLenum t,const GLvoid *p),(w,h,f,t,p))
YSW_TIMED(W_BITMAP,void,glBitmap,(GLsizei w,GLsizei h,GLfloat x0,GLfloat y0,GLfloat xm,GLfloat ym,const GLubyte *b),(w,h,x0,y0,xm,ym,b))
YSW_TIMED(W_TEXIMAGE,void,glTexImage2D,(GLenum t,GLint l,GLint i,GLsizei w,GLsizei h,GLint b,GLenum f,GLenum ty,const GLvoid *p),(t,l,i,w,h,b,f,ty,p))
YSW_TIMED(W_TEXSUBIMAGE,void,glTexSubImage2D,(GLenum t,GLint l,GLint x,GLint y,GLsizei w,GLsizei h,GLenum f,GLenum ty,const GLvoid *p),(t,l,x,y,w,h,f,ty,p))
YSW_TIMED(W_CALLLIST,void,glCallList,(GLuint l),(l))
YSW_TIMED(W_CALLLISTS,void,glCallLists,(GLsizei n,GLenum t,const GLvoid *l),(n,t,l))
YSW_TIMED(W_RASTERPOS,void,glRasterPos2i,(GLint x,GLint y),(x,y))
YSW_COUNTED(W_RASTERPOS,void,glRasterPos2d,(GLdouble x,GLdouble y),(x,y))
YSW_COUNTED(W_RASTERPOS,void,glRasterPos3d,(GLdouble x,GLdouble y,GLdouble z),(x,y,z))
YSW_COUNTED(W_RASTERPOS,void,glRasterPos3dv,(const GLdouble *v),(v))
YSW_TIMED(W_GETINTEGERV,void,glGetIntegerv,(GLenum p,GLint *v),(p,v))
YSW_TIMED(W_GETDOUBLEV,void,glGetDoublev,(GLenum p,GLdouble *v),(p,v))
YSW_TIMED(W_PUSHATTRIB,void,glPushAttrib,(GLbitfield m),(m))
YSW_COUNTED(W_BEGIN,void,glBegin,(GLenum m),(m))
YSW_TIMED(W_NEWLIST,void,glNewList,(GLuint l,GLenum m),(l,m))
YSW_COUNTED(W_TEXPARAM,void,glTexParameteri,(GLenum t,GLenum p,GLint v),(t,p,v))
YSW_COUNTED(W_BINDTEX,void,glBindTexture,(GLenum t,GLuint x),(t,x))
