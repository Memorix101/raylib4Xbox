/*
 * gl11_xbox.c - desktop OpenGL 1.1 layer for raylib on top of nxdk-gles11
 *
 * nxdk-gles11 (https://github.com/Ryzee119/nxdk-gles11) implements OpenGL ES 1.1
 * on the NV2A. raylib's rlgl OpenGL 1.1 backend additionally needs:
 *   - glBegin/glEnd/glVertex* immediate mode, GL_QUADS
 *   - glColor3f / glColor3ub, glTexCoord2f / glTexCoord2i
 *   - glOrtho / glFrustum / glClearDepth (double -> float wrappers)
 *   - NPOT textures that work with desktop-style default parameters
 *
 * Immediate mode uses the same inline NV2A pushbuffer submission as
 * nxdk-gles11's own glColor4f / glNormal3f / glMultiTexCoord4f. GL_QUADS is
 * supported natively by the NV2A, so no quad-to-triangle conversion is needed.
 *
 * This file includes nxdk-gles11's private header and is built into
 * libGLESv1_CM.lib by projects/Xbox/Makefile.
 */

#define GL11_XBOX_IMPLEMENTATION
#include "gles_private.h"
#include <GL/gl.h>

/* Desktop-only primitive mapping (extends gliEnumToNvPrimitive) */
static DWORD imPrimitive(GLenum mode)
{
    switch (mode) {
        case GL_POINTS:         return NV097_SET_BEGIN_END_OP_POINTS;
        case GL_LINES:          return NV097_SET_BEGIN_END_OP_LINES;
        case GL_LINE_STRIP:     return NV097_SET_BEGIN_END_OP_LINE_STRIP;
        case GL_LINE_LOOP:      return NV097_SET_BEGIN_END_OP_LINE_LOOP;
        case GL_TRIANGLES:      return NV097_SET_BEGIN_END_OP_TRIANGLES;
        case GL_TRIANGLE_STRIP: return NV097_SET_BEGIN_END_OP_TRIANGLE_STRIP;
        case GL_TRIANGLE_FAN:   return NV097_SET_BEGIN_END_OP_TRIANGLE_FAN;
        case GL_QUADS:          return NV097_SET_BEGIN_END_OP_QUADS;
        case GL_POLYGON:        return NV097_SET_BEGIN_END_OP_POLYGON;
        default:                return (DWORD)-1;
    }
}

/* ---- glBegin / glEnd ---- */

GL_API void GL_APIENTRY glBegin(GLenum mode)
{
    DWORD prim = imPrimitive(mode);
    if (prim == (DWORD)-1) {
        gliSetError(GL_INVALID_ENUM);
        return;
    }
    /* Flush all pending state (matrices, textures, lighting, fog) before
     * starting the inline vertex stream. */
    gliFlushStateChange();

    uint32_t *pb = pb_begin();
    pb = xgu_begin(pb, (XguPrimitiveType)prim);
    pb_end(pb);
}

GL_API void GL_APIENTRY glEnd(void)
{
    uint32_t *pb = pb_begin();
    pb = xgu_end(pb);
    pb_end(pb);
}

/* ---- Vertex submission ----
 *
 * On NV2A, writing XGU_VERTEX_ARRAY inline triggers vertex processing.
 * All other per-vertex attributes (color, texcoord, normal) must be written
 * to the pushbuffer *before* the position — glColor4f/glNormal3f/glMultiTexCoord4f
 * already do this inline, so ordering is naturally correct for the caller.
 */

GL_API void GL_APIENTRY glVertex3f(GLfloat x, GLfloat y, GLfloat z)
{
    uint32_t *pb = pb_begin();
    pb = xgu_set_vertex_data4f(pb, XGU_VERTEX_ARRAY, x, y, z, 1.0f);
    pb_end(pb);
}

GL_API void GL_APIENTRY glVertex3i(GLint x, GLint y, GLint z)
{
    glVertex3f((GLfloat)x, (GLfloat)y, (GLfloat)z);
}

GL_API void GL_APIENTRY glVertex2f(GLfloat x, GLfloat y)
{
    glVertex3f(x, y, 0.0f);
}

GL_API void GL_APIENTRY glVertex2i(GLint x, GLint y)
{
    glVertex3f((GLfloat)x, (GLfloat)y, 0.0f);
}

/* ---- Color variants missing from ES 1.1 ---- */

GL_API void GL_APIENTRY glColor3f(GLfloat r, GLfloat g, GLfloat b)
{
    glColor4f(r, g, b, 1.0f);
}

GL_API void GL_APIENTRY glColor3ub(GLubyte r, GLubyte g, GLubyte b)
{
    glColor4ub(r, g, b, 255);
}

/* ---- TexCoord shorthand (ES 1.1 only has glMultiTexCoord4f) ---- */

GL_API void GL_APIENTRY glTexCoord2f(GLfloat s, GLfloat t)
{
    glMultiTexCoord4f(GL_TEXTURE0, s, t, 0.0f, 1.0f);
}

GL_API void GL_APIENTRY glTexCoord2i(GLint s, GLint t)
{
    glMultiTexCoord4f(GL_TEXTURE0, (GLfloat)s, (GLfloat)t, 0.0f, 1.0f);
}

/* ---- Double-precision matrix wrappers ---- */

GL_API void GL_APIENTRY glOrtho(GLdouble left, GLdouble right,
                                GLdouble bottom, GLdouble top,
                                GLdouble nearVal, GLdouble farVal)
{
    glOrthof((GLfloat)left, (GLfloat)right,
             (GLfloat)bottom, (GLfloat)top,
             (GLfloat)nearVal, (GLfloat)farVal);
}

GL_API void GL_APIENTRY glFrustum(GLdouble left, GLdouble right,
                                  GLdouble bottom, GLdouble top,
                                  GLdouble nearVal, GLdouble farVal)
{
    glFrustumf((GLfloat)left, (GLfloat)right,
               (GLfloat)bottom, (GLfloat)top,
               (GLfloat)nearVal, (GLfloat)farVal);
}

GL_API void GL_APIENTRY glClearDepth(GLdouble depth)
{
    glClearDepthf((GLfloat)depth);
}

/* glPolygonMode: NV2A always renders filled polygons in normal use.
 * Wireframe would require per-draw primitive switching — stub for now. */
GL_API void GL_APIENTRY glPolygonMode(GLenum face, GLenum mode)
{
    (void)face; (void)mode;
}

/* glGetTexImage: ES 1.1 has no texture readback path — stub. */
GL_API void GL_APIENTRY glGetTexImage(GLenum target, GLint level,
                                      GLenum format, GLenum type,
                                      void *pixels)
{
    (void)target; (void)level; (void)format; (void)type; (void)pixels;
}

/* ---- NPOT texture parameters ----
 *
 * See GL/gl.h. NPOT textures are only complete in nxdk-gles11 with
 * GL_CLAMP_TO_EDGE and a non-mipmapped min filter, so coerce both.
 */

static GLboolean gl11xBoundTextureIsNPOT(void)
{
    gli_context_t *context = gliGetContext();
    GLuint unit = context->texture_environment.server_active_texture - GL_TEXTURE0;
    texture_object_t *texture_object = context->texture_environment.texture_units[unit].bound_texture_object;
    if (texture_object == NULL || texture_object->texture_2d == NULL) {
        return GL_FALSE;
    }
    const xgu_texture_t *tex = (const xgu_texture_t *)texture_object->texture_2d;
    return (tex->tex_width & (tex->tex_width - 1)) != 0 || (tex->tex_height & (tex->tex_height - 1)) != 0;
}

static GLint gl11xNPOTParam(GLenum pname, GLint param)
{
    if (pname == GL_TEXTURE_WRAP_S || pname == GL_TEXTURE_WRAP_T) {
        return GL_CLAMP_TO_EDGE;
    }
    if (pname == GL_TEXTURE_MIN_FILTER) {
        if (param == GL_NEAREST_MIPMAP_NEAREST || param == GL_NEAREST_MIPMAP_LINEAR) return GL_NEAREST;
        if (param == GL_LINEAR_MIPMAP_NEAREST || param == GL_LINEAR_MIPMAP_LINEAR) return GL_LINEAR;
    }
    return param;
}

GL_API void GL_APIENTRY gl11xTexParameteri(GLenum target, GLenum pname, GLint param)
{
    if (target == GL_TEXTURE_2D && gl11xBoundTextureIsNPOT()) {
        param = gl11xNPOTParam(pname, param);
    }
    glTexParameteri(target, pname, param);
}

GL_API void GL_APIENTRY gl11xTexParameterf(GLenum target, GLenum pname, GLfloat param)
{
    if (target == GL_TEXTURE_2D && gl11xBoundTextureIsNPOT()) {
        param = (GLfloat)gl11xNPOTParam(pname, (GLint)param);
    }
    glTexParameterf(target, pname, param);
}

/* A new texture object defaults to GL_REPEAT, so fix the parameters up as
 * soon as an NPOT image is attached, in case the caller never sets them. */
GL_API void GL_APIENTRY gl11xTexImage2D(GLenum target, GLint level, GLint internalformat,
                                        GLsizei width, GLsizei height, GLint border,
                                        GLenum format, GLenum type, const void *pixels)
{
    glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels);

    if (target == GL_TEXTURE_2D && level == 0 && gl11xBoundTextureIsNPOT()) {
        GLint min_filter = GL_LINEAR;
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &min_filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, gl11xNPOTParam(GL_TEXTURE_MIN_FILTER, min_filter));
    }
}
