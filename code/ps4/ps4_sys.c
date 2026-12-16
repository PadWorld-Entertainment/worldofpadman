#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <orbis/libkernel.h>
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
#include "../client/client.h"
#include "../client/snd_local.h"
#include "../renderercommon/tr_public.h"
#include "../sys/sys_local.h"
int malloc_init(void);

#include "ps4_net.h"
void Sys_Exit(int code); void Sys_Quit(void); void QDECL Sys_SetStatus(const char *fmt, ...); void Sys_SendKeyEvents(void); void Sys_BeginProfiling(void); const char *Sys_DefaultBasePath(void); void DISCORD_Init(void); void DISCORD_Close(void); void DISCORD_EnqueueMessage(const char *m); void HTTP_Init(void); void HTTP_SetTimeouts(int c, int t); void HTTP_Close(void); void IN_Init(void *w); void IN_Frame(void); void IN_Shutdown(void); void IN_Restart(void); void SNDDMA_MasterGain(float v); void SNDDMA_SoundInfo(void);

static int (*p_hide)(void);
static int (*p_exit)(const char *, const char *const *);
static qboolean sys_exiting;

void PS4_HideSplashScreen(void);
void PS4_HideSplashScreen(void) {
	if (p_hide) { p_hide(); p_hide = NULL; }
}

void Q_NORETURN Sys_Exit(int code) {
	printf("[WoP] Sys_Exit(%d)\n", code); fflush(NULL);
	if (p_exit) p_exit("exit", NULL);
	for (;;) sceKernelUsleep(100000);
}
void Q_NORETURN Sys_Quit(void) {
	if (!sys_exiting) {
		sys_exiting = qtrue; PS4_NetShutdown(); NET_Shutdown();
		if (com_cl_running && com_cl_running->integer) CL_Shutdown("", qtrue, qtrue);
	}
	Sys_Exit(0);
}
void Sys_Init(void) { Cvar_Set("arch", OS_STRING " " ARCH_STRING); Cvar_Set("username", "Padman"); }
void Q_NORETURN QDECL Sys_Error(const char *fmt, ...) {
	va_list ap; char text[1024];
	va_start(ap, fmt); Q_vsnprintf(text, sizeof(text), fmt, ap); va_end(ap);
	printf("[WoP] Sys_Error: %s\n", text); fflush(NULL);
	sceKernelUsleep(300000); Sys_Exit(1);
}
void Sys_ErrorDialog(const char *err) { printf("[WoP] ERROR: %s\n", err); }
void Sys_Print(const char *msg) { printf("%s", msg); }
void Sys_AnsiColorPrint(const char *msg) { Sys_Print(msg); }
void QDECL Sys_SetStatus(const char *fmt, ...) { (void)fmt; }
char *Sys_ConsoleInput(void) { return NULL; }
char *Sys_GetClipboardData(void) { return NULL; }
void Sys_SendKeyEvents(void) {}
void Sys_Sleep(int ms) { if (ms > 0) sceKernelUsleep((uint32_t)ms * 1000u); }
qboolean Sys_LowPhysicalMemory(void) { return qfalse; }
void Sys_BeginProfiling(void) {}
void Sys_PlatformInit(void) {}
void Sys_PlatformExit(void) {}
void Q_NORETURN Sys_SigHandler(int s) { (void)s; Sys_Quit(); }
int Sys_PID(void) { return (int)getpid(); }
qboolean Sys_PIDIsRunning(int p) { (void)p; return qtrue; }
const char *Sys_BinaryPath(void) { return "/app0"; }
const char *Sys_BinaryPathRelative(const char *r) { return va("/app0/%s", r); }
const char *Sys_DefaultBasePath(void) { return "/app0"; }
const char *Sys_DefaultAppPath(void) { return "/app0"; }
const char *Sys_DefaultInstallPath(void) { return "/app0"; }
char *Sys_GogPath(void) { static char e[] = ""; return e; }
qboolean Sys_DllExtension(const char *n) { (void)n; return qfalse; }
void Sys_UnloadDll(void *h) { (void)h; }
FILE *Sys_Mkfifo(const char *p) { (void)p; return NULL; }
void Sys_InitPIDFile(const char *g) { (void)g; }
void Sys_RemovePIDFile(const char *g) { (void)g; }
cpuFeatures_t Sys_GetProcessorFeatures(void) { return 0; }
void Sys_SetEnv(const char *n, const char *v) { (void)n; (void)v; }
void Sys_GLimpSafeInit(void) {}
void Sys_GLimpInit(void) {}
void DISCORD_Init(void) {}
void DISCORD_Close(void) {}
void DISCORD_EnqueueMessage(const char *m) { (void)m; }
void HTTP_Init(void) {}
void HTTP_SetTimeouts(int c, int t) { (void)c; (void)t; }
void HTTP_Close(void) {}

void IN_Init(void *w) { (void)w; }
void IN_Frame(void) {}
void IN_Shutdown(void) {}
void IN_Restart(void) {}
qboolean SNDDMA_Init(void) { return qfalse; }
int SNDDMA_GetDMAPos(void) { return 0; }
void SNDDMA_Shutdown(void) {}
void SNDDMA_Submit(void) {}
void SNDDMA_BeginPainting(void) {}
void SNDDMA_MasterGain(float v) { (void)v; }
void SNDDMA_SoundInfo(void) {}

static void PS4_LoadSystemModules(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	const char *mods[] = {"libSceSysCore","libSceMbus","libSceIpmi","libSceSystemService","libSceUserService","libSceAudioOut","libScePad","libSceNet","libSceNetCtl","libSceVideoOut","libSceImeDialog"};
	for (int i = 0; i < 11; i++) {
		char fp[256]; int ret = 0;
		snprintf(fp, sizeof(fp), "/%s/common/lib/%s.sprx", sw ? sw : "system", mods[i]);
		sceKernelLoadStartModule(fp, 0, NULL, 0, NULL, &ret);
	}
}

int main(int argc, char **argv) {
	static char cmdline[512] = "+set fs_basepath /data/wop +set fs_homepath /data/wop +set com_basegame wop +set vm_game 0 +set vm_cgame 0 +set vm_ui 0 +set s_initsound 0 +set com_hunkMegs 256 +set com_zoneMegs 48 +set com_introplayed 1 +set sv_pure 0 +set r_mode -1 +set r_customwidth 1920 +set r_customheight 1080";
	const char *sb; char path[256]; int ret = 0, hSys; (void)argc; (void)argv;
	setvbuf(stdout, NULL, _IONBF, 0);
	malloc_init();
	PS4_LoadSystemModules();
	sb = sceKernelGetFsSandboxRandomWord();
	snprintf(path, sizeof(path), "/%s/common/lib/libSceSystemService.sprx", sb ? sb : "system");
	hSys = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);
	if (hSys >= 0) {
		sceKernelDlsym(hSys, "sceSystemServiceHideSplashScreen", (void **)&p_hide);
		sceKernelDlsym(hSys, "sceSystemServiceLoadExec", (void **)&p_exit);
	}
	printf("[WoP] PS4 Stage 1 starting...\n");
	Sys_PlatformInit(); PS4_NetInit(); Com_Init(cmdline);
	Cvar_Set("vm_game", "0"); Cvar_Set("vm_cgame", "0"); Cvar_Set("vm_ui", "0");
	NET_Init();
	printf("[WoP] PS4 Stage 1 Com_Init + NET_Init OK! entering main loop...\n");
	while (1) { Com_Frame(); }
	Sys_Quit(); return 0;
}

