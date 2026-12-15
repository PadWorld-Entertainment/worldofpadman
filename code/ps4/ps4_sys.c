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
void Sys_Exit(int code); void Sys_Quit(void); void QDECL Sys_SetStatus(const char *fmt, ...); void Sys_SendKeyEvents(void); void Sys_BeginProfiling(void); const char *Sys_DefaultBasePath(void); void DISCORD_Init(void); void DISCORD_Close(void); void DISCORD_EnqueueMessage(const char *m); void HTTP_Init(void); void HTTP_SetTimeouts(int c, int t); void HTTP_Close(void); void IN_Init(void *w); void IN_Frame(void); void IN_Shutdown(void); void IN_Restart(void); void SNDDMA_MasterGain(float v); void SNDDMA_SoundInfo(void); refexport_t *GetRefAPI(int apiVersion, refimport_t *rimp);

static int (*p_hide)(void);
static int (*p_exit)(const char *, const char *const *);
static qboolean sys_exiting;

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

static void N_Void(void) {}
static void N_Shut(qboolean d) { (void)d; }
static void N_BeginReg(glconfig_t *c) { if (c) { memset(c,0,sizeof(*c)); c->vidWidth=1920; c->vidHeight=1080; c->windowAspect=16.0f/9.0f; } }
static qhandle_t N_Reg(const char *n) { (void)n; return 1; }
static void N_LoadW(const char *n) { (void)n; }
static void N_Vis(const byte *v) { (void)v; }
static void N_Ent(const refEntity_t *r) { (void)r; }
static void N_Poly(qhandle_t h, int nv, const polyVert_t *v, int n) { (void)h;(void)nv;(void)v;(void)n; }
static int N_Light(vec3_t p, vec3_t a, vec3_t d, vec3_t l) { (void)p;(void)a;(void)d;(void)l; return 0; }
static void N_AddL(const vec3_t o, float i, float r, float g, float b) { (void)o;(void)i;(void)r;(void)g;(void)b; }
static void N_Scene(const refdef_t *f) { (void)f; }
static void N_Col(const float *r) { (void)r; }
static void N_Pic(float x,float y,float w,float h,float s1,float t1,float s2,float t2,qhandle_t s) { (void)x;(void)y;(void)w;(void)h;(void)s1;(void)t1;(void)s2;(void)t2;(void)s; }
static void N_Raw(int x,int y,int w,int h,int c,int r,const byte *d,int cl,qboolean di) { (void)x;(void)y;(void)w;(void)h;(void)c;(void)r;(void)d;(void)cl;(void)di; }
static void N_Cin(int w,int h,int c,int r,const byte *d,int cl,qboolean di) { (void)w;(void)h;(void)c;(void)r;(void)d;(void)cl;(void)di; }
static void N_BFrame(stereoFrame_t s) { (void)s; }
static void N_EFrame(int *f, int *b) { if(f)*f=0; if(b)*b=0; }
static int N_Mark(int np,const vec3_t *p,const vec3_t pr,int mp,vec3_t pb,int mf,markFragment_t *fb) { (void)np;(void)p;(void)pr;(void)mp;(void)pb;(void)mf;(void)fb; return 0; }
static int N_Lerp(orientation_t *t,qhandle_t m,int s,int e,float f,const char *tn) { (void)t;(void)m;(void)s;(void)e;(void)f;(void)tn; return 0; }
static void N_Bounds(qhandle_t m, vec3_t mi, vec3_t ma) { (void)m; if(mi)VectorClear(mi); if(ma)VectorClear(ma); }
static void N_Font(const char *fn, int ps, fontInfo_t *f) { (void)fn;(void)ps; if(f)memset(f,0,sizeof(*f)); }
static void N_Remap(const char *o, const char *n, const char *t) { (void)o;(void)n;(void)t; }
static qboolean N_Tok(char *b, int s) { if(b&&s>0)b[0]=0; return qfalse; }
static qboolean N_PVS(const vec3_t a, const vec3_t b) { (void)a;(void)b; return qtrue; }
static void N_Vid(int w,int h,byte *c,byte *e,qboolean m) { (void)w;(void)h;(void)c;(void)e;(void)m; }

refexport_t *GetRefAPI(int apiVersion, refimport_t *rimp) {
	static refexport_t re; (void)apiVersion; (void)rimp; memset(&re,0,sizeof(re));
	re.Shutdown=N_Shut; re.BeginRegistration=N_BeginReg; re.RegisterModel=N_Reg; re.RegisterSkin=N_Reg;
	re.RegisterShader=N_Reg; re.RegisterShaderNoMip=N_Reg; re.LoadWorld=N_LoadW; re.SetWorldVisData=N_Vis;
	re.EndRegistration=N_Void; re.ClearScene=N_Void; re.AddRefEntityToScene=N_Ent; re.AddPolyToScene=N_Poly;
	re.LightForPoint=N_Light; re.AddLightToScene=N_AddL; re.AddAdditiveLightToScene=N_AddL; re.RenderScene=N_Scene;
	re.SetColor=N_Col; re.DrawStretchPic=N_Pic; re.DrawStretchRaw=N_Raw; re.UploadCinematic=N_Cin;
	re.BeginFrame=N_BFrame; re.EndFrame=N_EFrame; re.MarkFragments=N_Mark; re.LerpTag=N_Lerp;
	re.ModelBounds=N_Bounds; re.RegisterFont=N_Font; re.RemapShader=N_Remap; re.GetEntityToken=N_Tok;
	re.inPVS=N_PVS; re.TakeVideoFrame=N_Vid; return &re;
}

int main(int argc, char **argv) {
	static char cmdline[512] = "+set fs_basepath /data/worldofpadman +set fs_homepath /data/worldofpadman +set com_basegame wop +set vm_game 0 +set vm_cgame 0 +set vm_ui 0 +set s_initsound 0 +set com_hunkMegs 256 +set com_zoneMegs 48 +set com_introplayed 1 +set sv_pure 0";
	const char *sb; char path[256]; int ret = 0, hSys; (void)argc; (void)argv;
	setvbuf(stdout, NULL, _IONBF, 0);
	malloc_init();
	sb = sceKernelGetFsSandboxRandomWord();
	snprintf(path, sizeof(path), "/%s/common/lib/libSceSystemService.sprx", sb ? sb : "system");
	hSys = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);
	if (hSys >= 0) {
		sceKernelDlsym(hSys, "sceSystemServiceHideSplashScreen", (void **)&p_hide);
		sceKernelDlsym(hSys, "sceSystemServiceLoadExec", (void **)&p_exit);
	}
	if (p_hide) p_hide();
	printf("[WoP] PS4 Stage 1 starting...\n");
	Sys_PlatformInit(); PS4_NetInit(); Com_Init(cmdline);
	Cvar_Set("vm_game", "0"); Cvar_Set("vm_cgame", "0"); Cvar_Set("vm_ui", "0");
	NET_Init();
	printf("[WoP] PS4 Stage 1 Com_Init + NET_Init OK! Running 30 frames...\n");
	for (int i = 0; i < 30; i++) { Com_Frame(); sceKernelUsleep(16000); }
	printf("[WoP] PS4 Stage 1 30 frames OK! Clean exit...\n");
	Sys_Quit(); return 0;
}

void qagame_dllEntry(intptr_t (*s)(intptr_t, ...)); intptr_t qagame_vmMain(int c,int a0,int a1,int a2,int a3,int a4,int a5,int a6,int a7,int a8,int a9,int a10,int a11); void cgame_dllEntry(intptr_t (*s)(intptr_t, ...)); intptr_t cgame_vmMain(int c,int a0,int a1,int a2,int a3,int a4,int a5,int a6,int a7,int a8,int a9,int a10,int a11); void ui_dllEntry(intptr_t (*s)(intptr_t, ...)); intptr_t ui_vmMain(int c,int a0,int a1,int a2,int a3,int a4,int a5,int a6,int a7,int a8,int a9,int a10,int a11);
void qagame_dllEntry(intptr_t (*s)(intptr_t, ...)) { (void)s; }
intptr_t qagame_vmMain(int c,int a0,int a1,int a2,int a3,int a4,int a5,int a6,int a7,int a8,int a9,int a10,int a11) { (void)c;(void)a0;(void)a1;(void)a2;(void)a3;(void)a4;(void)a5;(void)a6;(void)a7;(void)a8;(void)a9;(void)a10;(void)a11; return 0; }
char __qagame_data_start[1], __qagame_data_end[1], __qagame_bss_start[1], __qagame_bss_end[1];
void cgame_dllEntry(intptr_t (*s)(intptr_t, ...)) { (void)s; }
intptr_t cgame_vmMain(int c,int a0,int a1,int a2,int a3,int a4,int a5,int a6,int a7,int a8,int a9,int a10,int a11) { (void)c;(void)a0;(void)a1;(void)a2;(void)a3;(void)a4;(void)a5;(void)a6;(void)a7;(void)a8;(void)a9;(void)a10;(void)a11; return 0; }
char __cgame_data_start[1], __cgame_data_end[1], __cgame_bss_start[1], __cgame_bss_end[1];
void ui_dllEntry(intptr_t (*s)(intptr_t, ...)) { (void)s; }
intptr_t ui_vmMain(int c,int a0,int a1,int a2,int a3,int a4,int a5,int a6,int a7,int a8,int a9,int a10,int a11) { (void)c;(void)a0;(void)a1;(void)a2;(void)a3;(void)a4;(void)a5;(void)a6;(void)a7;(void)a8;(void)a9;(void)a10;(void)a11; return 0; }
char __ui_data_start[1], __ui_data_end[1], __ui_bss_start[1], __ui_bss_end[1];
