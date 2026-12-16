#ifndef PS4_SHADERBIN_H
#define PS4_SHADERBIN_H
#include "../qcommon/q_shared.h"
#include "../renderercommon/qgl.h"
qboolean PS4_ShaccAvailable(void);
qboolean PS4_LoadShaderBinaryNamed(GLuint shader, const char *name, int variant, GLenum shaderType);
void PS4_ShaderBin_Init(void);
void PS4_ShaderBin_Dump(GLuint shader, const char *src, int srcLen, GLenum shaderType);
#endif
