/* hpglstubs.c - OpenGL entry points that HP's OpenGL 1.1 libGL does not have.

   ystexturemanager_gl uses framebuffer objects (OpenGL 3.0) for shadow-map
   render targets. The OpenGL 1.1 renderer never makes shadow maps
   (FsIsShadowMapAvailable() is YSFALSE), so these are never called. They do
   nothing, and the framebuffer is never complete.
*/
#include <GL/gl.h>

void glGenFramebuffers(GLsizei n,GLuint *ids)
{
	GLsizei i;
	for(i=0; i<n; i++)
	{
		ids[i]=0;
	}
}

void glDeleteFramebuffers(GLsizei n,const GLuint *ids)
{
	(void)n;
	(void)ids;
}

void glBindFramebuffer(GLenum target,GLuint id)
{
	(void)target;
	(void)id;
}

void glFramebufferTexture2D(GLenum target,GLenum attachment,GLenum texTarget,GLuint tex,GLint level)
{
	(void)target;
	(void)attachment;
	(void)texTarget;
	(void)tex;
	(void)level;
}

GLenum glCheckFramebufferStatus(GLenum target)
{
	(void)target;
	return 0;
}
