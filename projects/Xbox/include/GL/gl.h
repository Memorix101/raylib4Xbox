#pragma once
/*
 * Desktop OpenGL 1.1 compatibility header for raylib on nxdk-gles11.
 *
 * Wraps OpenGL ES 1.1 (GLES/gl.h) and adds the immediate-mode API and
 * double-precision matrix functions that desktop GL 1.1 programs expect.
 * This allows raylib (GRAPHICS_API_OPENGL_11) to build against an unmodified
 * nxdk-gles11 without changes to rlgl.h. Implemented in src/gl11_xbox.c.
 */

#include <GLES/gl.h>

/* ---- Types only in desktop GL ---- */
typedef double  GLdouble;
typedef double  GLclampd;

/* ---- Constants only in desktop GL ---- */
#ifndef GL_QUADS
#define GL_QUADS    0x0007
#endif
#ifndef GL_POLYGON
#define GL_POLYGON  0x0009
#endif

/* ---- Immediate mode declarations ---- */
#ifdef __cplusplus
extern "C" {
#endif

GL_API void GL_APIENTRY glBegin(GLenum mode);
GL_API void GL_APIENTRY glEnd(void);

GL_API void GL_APIENTRY glVertex2i(GLint x, GLint y);
GL_API void GL_APIENTRY glVertex2f(GLfloat x, GLfloat y);
GL_API void GL_APIENTRY glVertex3f(GLfloat x, GLfloat y, GLfloat z);
GL_API void GL_APIENTRY glVertex3i(GLint x, GLint y, GLint z);

GL_API void GL_APIENTRY glColor3f(GLfloat r, GLfloat g, GLfloat b);
GL_API void GL_APIENTRY glColor3ub(GLubyte r, GLubyte g, GLubyte b);

GL_API void GL_APIENTRY glTexCoord2f(GLfloat s, GLfloat t);
GL_API void GL_APIENTRY glTexCoord2i(GLint s, GLint t);

/* Double-precision matrix / depth functions */
GL_API void GL_APIENTRY glOrtho(GLdouble left, GLdouble right,
                                GLdouble bottom, GLdouble top,
                                GLdouble nearVal, GLdouble farVal);
GL_API void GL_APIENTRY glFrustum(GLdouble left, GLdouble right,
                                  GLdouble bottom, GLdouble top,
                                  GLdouble nearVal, GLdouble farVal);
GL_API void GL_APIENTRY glClearDepth(GLdouble depth);

/* Polygon fill mode (no equivalent in ES 1.1 — stub, NV2A always fills) */
#ifndef GL_POINT
#define GL_POINT 0x1B00
#endif
#ifndef GL_LINE
#define GL_LINE  0x1B01
#endif
#ifndef GL_FILL
#define GL_FILL  0x1B02
#endif
GL_API void GL_APIENTRY glPolygonMode(GLenum face, GLenum mode);

/* Texture image readback (not supported in ES 1.1 — stub) */
GL_API void GL_APIENTRY glGetTexImage(GLenum target, GLint level,
                                      GLenum format, GLenum type,
                                      void *pixels);

/*
 * NPOT texture parameters.
 *
 * nxdk-gles11 implements GL_APPLE_texture_2D_limited_npot: an NPOT texture is
 * incomplete (drawn untextured) unless it uses GL_CLAMP_TO_EDGE and a
 * non-mipmapped minification filter. rlgl defaults to GL_REPEAT like desktop
 * GL, so these wrappers coerce the wrap mode and min filter of NPOT textures
 * to what the NV2A supports. POT textures pass through unchanged.
 */
GL_API void GL_APIENTRY gl11xTexParameteri(GLenum target, GLenum pname, GLint param);
GL_API void GL_APIENTRY gl11xTexParameterf(GLenum target, GLenum pname, GLfloat param);
GL_API void GL_APIENTRY gl11xTexImage2D(GLenum target, GLint level, GLint internalformat,
                                        GLsizei width, GLsizei height, GLint border,
                                        GLenum format, GLenum type, const void *pixels);

#ifndef GL11_XBOX_IMPLEMENTATION
#define glTexParameteri gl11xTexParameteri
#define glTexParameterf gl11xTexParameterf
#define glTexImage2D    gl11xTexImage2D
#endif

#ifdef __cplusplus
}
#endif
