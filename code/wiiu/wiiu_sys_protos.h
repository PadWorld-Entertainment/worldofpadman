#ifndef WIIU_SYS_PROTOS_H
#define WIIU_SYS_PROTOS_H
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
void WiiU_SetBasePath(const char *path);
void WiiU_ExtractBundledPak(void);
void CON_SetForeground(qboolean fg);
qboolean CON_IsForeground(void);
void CON_Init(void);
void CON_Shutdown(void);
void CON_Flush(void);
void CON_Print(const char *msg);
char *CON_Input(void);
unsigned int CON_LogSize(void);
unsigned int CON_LogWrite(const char *in);
unsigned int CON_LogRead(char *out, unsigned int outSize);
const char *Sys_Pwd(void);
char *Sys_DefaultHomeConfigPath(void);
char *Sys_DefaultHomeDataPath(void);
char *Sys_DefaultHomeStatePath(void);
char *Sys_MicrosoftStorePath(void);
char *Sys_TempPath(void);
void Sys_SetBinaryPath(const char *path);
int Sys_FileTime(char *path);
void *Sys_LoadDll(const char *name, qboolean useSystemLib);
void Sys_ParseArgs(int argc, char **argv);
qboolean Sys_OpenFolderInPlatformFileManager(const char *path);
qboolean Sys_OpenFolderInFileManager(const char *path, qboolean create);
qboolean Sys_SetMaxFileLimit(void);
void Sys_In_Restart_f(void);
qboolean Sys_StringToAdr(const char *s, netadr_t *a, netadrtype_t family);
int DISCORD_Init(void);
void DISCORD_Close(void);
int DISCORD_EnqueueMessage(const char *user, const char *message);
int HTTP_Init(void);
void HTTP_Close(void);
void HTTP_SetTimeouts(int connectTimeout, int timeout);
fileHandle_t FS_FOpenFileWrite_HomeState(const char *filename);
void SNDDMA_SoundInfo(void);
void SNDDMA_MasterGain(float val);
void SNDDMA_StartCapture(void);
int SNDDMA_AvailableCaptureSamples(void);
void SNDDMA_Capture(int samples, byte *data);
void SNDDMA_StopCapture(void);
void SCR_DrawSmallChar(int x, int y, int ch);
void SCR_DrawBigString(int x, int y, const char *s, float alpha, qboolean noColorEscape);
void SCR_DrawSmallStringExt(int x, int y, const char *string, float *setColor, qboolean forceColor, qboolean noColorEscape);
#endif
