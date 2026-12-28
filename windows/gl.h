// OpenGL for Windows: its own library stops at 1.1, the rest is asked from the driver once there is a context (glLoad in screen.cpp).
// The list has to name every newer call the game makes; the linker tells when one is missing.
#pragma once
#ifndef APIENTRY
#define APIENTRY __stdcall
#define GL_H_APIENTRY
#endif
#ifndef WINGDIAPI
#define WINGDIAPI __declspec(dllimport)
#define GL_H_WINGDIAPI
#endif
#include <GL/gl.h>
#include <GL/glext.h>
#define GL_NEW(X) \
  X(PFNGLACTIVETEXTUREPROC, glActiveTexture) \
  X(PFNGLATTACHSHADERPROC, glAttachShader) \
  X(PFNGLBEGINQUERYPROC, glBeginQuery) \
  X(PFNGLBEGINTRANSFORMFEEDBACKPROC, glBeginTransformFeedback) \
  X(PFNGLBINDBUFFERPROC, glBindBuffer) \
  X(PFNGLBINDBUFFERBASEPROC, glBindBufferBase) \
  X(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) \
  X(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
  X(PFNGLBLENDFUNCSEPARATEPROC, glBlendFuncSeparate) \
  X(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) \
  X(PFNGLBUFFERDATAPROC, glBufferData) \
  X(PFNGLBUFFERSUBDATAPROC, glBufferSubData) \
  X(PFNGLGETBUFFERSUBDATAPROC, glGetBufferSubData) \
  X(PFNGLCOMPILESHADERPROC, glCompileShader) \
  X(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
  X(PFNGLCREATESHADERPROC, glCreateShader) \
  X(PFNGLDELETEBUFFERSPROC, glDeleteBuffers) \
  X(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers) \
  X(PFNGLDELETEQUERIESPROC, glDeleteQueries) \
  X(PFNGLDELETESHADERPROC, glDeleteShader) \
  X(PFNGLDELETEVERTEXARRAYSPROC, glDeleteVertexArrays) \
  X(PFNGLDRAWELEMENTSINSTANCEDPROC, glDrawElementsInstanced) \
  X(PFNGLDRAWELEMENTSBASEVERTEXPROC, glDrawElementsBaseVertex) \
  X(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) \
  X(PFNGLENDQUERYPROC, glEndQuery) \
  X(PFNGLENDTRANSFORMFEEDBACKPROC, glEndTransformFeedback) \
  X(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) \
  X(PFNGLFRAMEBUFFERTEXTURELAYERPROC, glFramebufferTextureLayer) \
  X(PFNGLGENBUFFERSPROC, glGenBuffers) \
  X(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
  X(PFNGLGENQUERIESPROC, glGenQueries) \
  X(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) \
  X(PFNGLGENERATEMIPMAPPROC, glGenerateMipmap) \
  X(PFNGLGETPROGRAMINFOLOGPROC, glGetProgramInfoLog) \
  X(PFNGLGETPROGRAMIVPROC, glGetProgramiv) \
  X(PFNGLGETQUERYOBJECTIVPROC, glGetQueryObjectiv) \
  X(PFNGLGETQUERYOBJECTUI64VPROC, glGetQueryObjectui64v) \
  X(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) \
  X(PFNGLGETSHADERIVPROC, glGetShaderiv) \
  X(PFNGLGETUNIFORMBLOCKINDEXPROC, glGetUniformBlockIndex) \
  X(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) \
  X(PFNGLLINKPROGRAMPROC, glLinkProgram) \
  X(PFNGLMAPBUFFERRANGEPROC, glMapBufferRange) \
  X(PFNGLMULTIDRAWARRAYSPROC, glMultiDrawArrays) \
  X(PFNGLQUERYCOUNTERPROC, glQueryCounter) \
  X(PFNGLFENCESYNCPROC, glFenceSync) \
  X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
  X(PFNGLCLIENTWAITSYNCPROC, glClientWaitSync) \
  X(PFNGLDELETESYNCPROC, glDeleteSync) \
  X(PFNGLSAMPLEMASKIPROC, glSampleMaski) \
  X(PFNGLSHADERSOURCEPROC, glShaderSource) \
  X(PFNGLTEXIMAGE2DMULTISAMPLEPROC, glTexImage2DMultisample) \
  X(PFNGLTEXIMAGE3DPROC, glTexImage3D) \
  X(PFNGLTEXSUBIMAGE3DPROC, glTexSubImage3D) \
  X(PFNGLTRANSFORMFEEDBACKVARYINGSPROC, glTransformFeedbackVaryings) \
  X(PFNGLUNIFORM1FPROC, glUniform1f) \
  X(PFNGLUNIFORM1FVPROC, glUniform1fv) \
  X(PFNGLUNIFORM1IPROC, glUniform1i) \
  X(PFNGLUNIFORM2FPROC, glUniform2f) \
  X(PFNGLUNIFORM3FPROC, glUniform3f) \
  X(PFNGLUNIFORM4FPROC, glUniform4f) \
  X(PFNGLUNIFORM4FVPROC, glUniform4fv) \
  X(PFNGLUNIFORMBLOCKBINDINGPROC, glUniformBlockBinding) \
  X(PFNGLUNIFORMMATRIX4FVPROC, glUniformMatrix4fv) \
  X(PFNGLUNMAPBUFFERPROC, glUnmapBuffer) \
  X(PFNGLUSEPROGRAMPROC, glUseProgram) \
  X(PFNGLVERTEXATTRIB1FPROC, glVertexAttrib1f) \
  X(PFNGLVERTEXATTRIB4FPROC, glVertexAttrib4f) \
  X(PFNGLVERTEXATTRIBDIVISORPROC, glVertexAttribDivisor) \
  X(PFNGLVERTEXATTRIBIPOINTERPROC, glVertexAttribIPointer) \
  X(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer)
#define X(T, F) extern T F;
extern "C" {
GL_NEW(X)
}
#undef X
#ifdef GL_H_APIENTRY
#undef APIENTRY
#endif
#ifdef GL_H_WINGDIAPI
#undef WINGDIAPI
#endif
