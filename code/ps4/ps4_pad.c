#include <string.h>
#include <stdio.h>
#include <orbis/libkernel.h>
#include <orbis/_types/pad.h>
#include "../ps5/platform.h"
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"

static int (*p_scePadInit)(void);
static int (*p_scePadOpen)(int userID, int type, int index, void *param);
static int (*p_scePadClose)(int handle);
static int (*p_scePadReadState)(int handle, OrbisPadData *data);
static int (*p_scePadSetLightBar)(int handle, OrbisPadColor *inputColor);
static int (*p_scePadResetLightBar)(int handle);
static int (*p_scePadSetVibration)(int handle, const OrbisPadVibeParam *param);
static int (*p_sceUserServiceInitialize)(void *param);
static int (*p_sceUserServiceGetInitialUser)(int *userId);
static int (*p_sceUserServiceGetUserName)(int userId, char *userName, const size_t size);

static int s_padHandle = -1;
static uint32_t s_prevButtons = 0;

/* Oversize: scePadReadState writes past declared struct on FW 9.00. */
static union {
	OrbisPadData data;
	uint8_t pad[256];
} s_padBuf;

static float NormStick(uint8_t v) {
	float f = ((float)v - 128.0f) / 127.0f;
	if (f < -1.0f) f = -1.0f;
	if (f >  1.0f) f =  1.0f;
	return f;
}

bool pad_open(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hPad, hUser, userId = -1, rcUser = -1, rcInit = -1;

	if (s_padHandle >= 0) return true;

	snprintf(path, sizeof(path), "/%s/common/lib/libScePad.sprx", sw ? sw : "system");
	hPad = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hPad < 0) return false;

	sceKernelDlsym(hPad, "scePadInit", (void **)&p_scePadInit);
	sceKernelDlsym(hPad, "scePadOpen", (void **)&p_scePadOpen);
	sceKernelDlsym(hPad, "scePadClose", (void **)&p_scePadClose);
	sceKernelDlsym(hPad, "scePadReadState", (void **)&p_scePadReadState);
	sceKernelDlsym(hPad, "scePadSetLightBar", (void **)&p_scePadSetLightBar);
	sceKernelDlsym(hPad, "scePadResetLightBar", (void **)&p_scePadResetLightBar);
	sceKernelDlsym(hPad, "scePadSetVibration", (void **)&p_scePadSetVibration);

	if (!p_scePadInit || !p_scePadOpen || !p_scePadReadState) return false;

	snprintf(path, sizeof(path), "/%s/common/lib/libSceUserService.sprx", sw ? sw : "system");
	hUser = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hUser >= 0) {
		sceKernelDlsym(hUser, "sceUserServiceInitialize", (void **)&p_sceUserServiceInitialize);
		sceKernelDlsym(hUser, "sceUserServiceGetInitialUser", (void **)&p_sceUserServiceGetInitialUser);
		sceKernelDlsym(hUser, "sceUserServiceGetUserName", (void **)&p_sceUserServiceGetUserName);
	}

	if (p_sceUserServiceInitialize) {
		p_sceUserServiceInitialize(NULL);
	}
	rcInit = p_scePadInit();
	if (p_sceUserServiceGetInitialUser) {
		rcUser = p_sceUserServiceGetInitialUser(&userId);
	}
	Com_Printf("PS4 Pad init: scePadInit=0x%08X getUser=0x%08X userId=0x%08X\n", rcInit, rcUser, userId);

	s_padHandle = p_scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
	if (s_padHandle < 0 && userId != 1) {
		s_padHandle = p_scePadOpen(1, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
	}
	Com_Printf("PS4 scePadOpen -> handle=%d (0x%08X)\n", s_padHandle, (unsigned)s_padHandle);

	if (s_padHandle >= 0 && p_sceUserServiceGetUserName) {
		char uname[32] = {0};
		if (p_sceUserServiceGetUserName(userId, uname, sizeof(uname)) == 0 && uname[0]) {
			const char *cur = Cvar_VariableString("name");
			if (!cur || !cur[0] || !Q_stricmp(cur, "Padman") || !Q_stricmp(cur, "UnnamedPlayer")) {
				Cvar_Set("name", uname);
			}
		}
	}

	return s_padHandle >= 0;
}

void pad_poll(struct pad *pad) {
	int rc;
	memset(pad, 0, sizeof(*pad));
	if (s_padHandle < 0 || !p_scePadReadState) return;
	memset(&s_padBuf, 0, sizeof(s_padBuf));
	rc = p_scePadReadState(s_padHandle, &s_padBuf.data);
	if (rc != 0 || !s_padBuf.data.connected) {
		s_prevButtons = 0;
		return;
	}
	pad->held    = s_padBuf.data.buttons;
	pad->pressed = s_padBuf.data.buttons & ~s_prevButtons;
	s_prevButtons = s_padBuf.data.buttons;
	pad->left_x  = NormStick(s_padBuf.data.leftStick.x);
	pad->left_y  = NormStick(s_padBuf.data.leftStick.y);
	pad->right_x = NormStick(s_padBuf.data.rightStick.x);
	pad->right_y = NormStick(s_padBuf.data.rightStick.y);
	pad->l2      = (float)s_padBuf.data.analogButtons.l2 / 255.0f;
	pad->r2      = (float)s_padBuf.data.analogButtons.r2 / 255.0f;
}

void pad_vibrate(float large, float small) {
	OrbisPadVibeParam vp;
	if (s_padHandle < 0 || !p_scePadSetVibration) return;
	if (large < 0.0f) large = 0.0f;
	if (large > 1.0f) large = 1.0f;
	if (small < 0.0f) small = 0.0f;
	if (small > 1.0f) small = 1.0f;
	vp.lgMotor = (uint8_t)(large * 255.0f);
	vp.smMotor = (uint8_t)(small * 255.0f);
	p_scePadSetVibration(s_padHandle, &vp);
}

void pad_light_bar(uint8_t r, uint8_t g, uint8_t b) {
	OrbisPadColor c;
	if (s_padHandle < 0 || !p_scePadSetLightBar) return;
	c.r = r; c.g = g; c.b = b; c.a = 255;
	p_scePadSetLightBar(s_padHandle, &c);
}

void pad_player_reset_light_bar(int player) {
	(void)player;
	if (s_padHandle < 0 || !p_scePadResetLightBar) return;
	p_scePadResetLightBar(s_padHandle);
}

bool mouse_open(void) { return false; }
bool mouse_poll(struct mouse *mouse) { memset(mouse, 0, sizeof(*mouse)); return false; }
bool keyboard_open(void) { return false; }
bool keyboard_poll(struct keyboard *keyboard) { memset(keyboard, 0, sizeof(*keyboard)); return false; }
