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
			if (!cur || !cur[0] || !Q_stricmp(cur, "Padman") || !Q_stricmp(cur, "UnnamedPlayer") || !Q_stricmp(cur, "PadPlayer") || !Q_stricmp(cur, "PS4-Player")) {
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

#define MOUSE_INTERCEPTED 0x80000000u
#define MOUSE_READINGS 64

struct ps4_mouse_sample {
	uint64_t timestamp_us;
	uint8_t connected;
	uint8_t padding[3];
	uint32_t buttons;
	int32_t x, y, wheel, tilt;
	uint8_t reserved[8];
};
_Static_assert(sizeof(struct ps4_mouse_sample) == 40, "mouse sample is 40 bytes");

static int32_t (*p_sceMouseInit)(void);
static int32_t (*p_sceMouseOpen)(int32_t userId, int32_t type, int32_t index, const void *param);
static int32_t (*p_sceMouseRead)(int32_t handle, void *samples, int32_t capacity);
static int32_t s_mouseHandle = -1;

bool mouse_open(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hMouse, userId = -1, rcInit = -1;

	if (s_mouseHandle >= 0) return true;

	snprintf(path, sizeof(path), "/%s/common/lib/libSceMouse.sprx", sw ? sw : "system");
	hMouse = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hMouse < 0) return false;

	sceKernelDlsym(hMouse, "sceMouseInit", (void **)&p_sceMouseInit);
	sceKernelDlsym(hMouse, "sceMouseOpen", (void **)&p_sceMouseOpen);
	sceKernelDlsym(hMouse, "sceMouseRead", (void **)&p_sceMouseRead);
	if (!p_sceMouseInit || !p_sceMouseOpen || !p_sceMouseRead) return false;

	if (p_sceUserServiceInitialize) p_sceUserServiceInitialize(NULL);
	if (p_sceUserServiceGetInitialUser) p_sceUserServiceGetInitialUser(&userId);
	rcInit = p_sceMouseInit();
	s_mouseHandle = p_sceMouseOpen(userId, 0, 0, NULL);
	if (s_mouseHandle < 0 && userId != 1) {
		s_mouseHandle = p_sceMouseOpen(1, 0, 0, NULL);
	}
	Com_Printf("PS4 Mouse: init=0x%08X userId=0x%08X handle=%d (0x%08X)\n",
		(unsigned)rcInit, (unsigned)userId, s_mouseHandle, (unsigned)s_mouseHandle);
	return s_mouseHandle >= 0;
}

bool mouse_poll(struct mouse *mouse) {
	static struct ps4_mouse_sample samples[MOUSE_READINGS];
	static uint32_t held;
	static bool connected;
	bool taken = false;
	int count, i;

	memset(mouse, 0, sizeof(*mouse));
	if (s_mouseHandle < 0 || !p_sceMouseRead) return false;

	count = p_sceMouseRead(s_mouseHandle, samples, MOUSE_READINGS);
	for (i = 0; i < count && i < MOUSE_READINGS; i++) {
		const struct ps4_mouse_sample *s = &samples[i];
		if ((s->connected != 0) != connected) {
			connected = s->connected != 0;
			Com_Printf("PS4 Mouse: %s\n", connected ? "connected" : "disconnected");
		}
		if (!connected || (s->buttons & MOUSE_INTERCEPTED)) continue;
		mouse->dx += s->x;
		mouse->dy += s->y;
		mouse->wheel += s->wheel;
		held = s->buttons;
		taken = true;
	}
	if (!connected) held = 0;
	mouse->buttons = held;
	mouse->connected = connected;
	return taken;
}

#define KEYBOARD_KEYS 16
#define KEYBOARD_READINGS 16

struct ps4_keyboard_sample {
	uint64_t timestamp_us;
	uint8_t unknown;
	uint8_t padding[7];
	uint8_t connected;
	uint8_t padding2[3];
	uint32_t count;
	uint32_t unknown2;
	uint32_t modifiers;
	uint16_t usages[KEYBOARD_KEYS];
};
_Static_assert(sizeof(struct ps4_keyboard_sample) == 64, "keyboard sample is 64 bytes");

static int32_t (*p_sceKeyboardInit)(void);
static int32_t (*p_sceKeyboardOpen)(int32_t userId, int32_t type, int32_t index, const void *param);
static int32_t (*p_sceKeyboardRead)(int32_t handle, void *samples, int32_t capacity);
static int32_t s_keyboardHandle = -1;

bool keyboard_open(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hKbd, userId = -1, rcInit = -1;

	if (s_keyboardHandle >= 0) return true;

	snprintf(path, sizeof(path), "/%s/common/lib/libSceKeyboard.sprx", sw ? sw : "system");
	hKbd = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hKbd < 0) return false;

	sceKernelDlsym(hKbd, "sceKeyboardInit", (void **)&p_sceKeyboardInit);
	sceKernelDlsym(hKbd, "sceKeyboardOpen", (void **)&p_sceKeyboardOpen);
	sceKernelDlsym(hKbd, "sceKeyboardRead", (void **)&p_sceKeyboardRead);
	if (!p_sceKeyboardInit || !p_sceKeyboardOpen || !p_sceKeyboardRead) return false;

	if (p_sceUserServiceInitialize) p_sceUserServiceInitialize(NULL);
	if (p_sceUserServiceGetInitialUser) p_sceUserServiceGetInitialUser(&userId);
	rcInit = p_sceKeyboardInit();
	s_keyboardHandle = p_sceKeyboardOpen(userId, 0, 0, NULL);
	if (s_keyboardHandle < 0 && userId != 1) {
		s_keyboardHandle = p_sceKeyboardOpen(1, 0, 0, NULL);
	}
	Com_Printf("PS4 Keyboard: init=0x%08X userId=0x%08X handle=%d (0x%08X)\n",
		(unsigned)rcInit, (unsigned)userId, s_keyboardHandle, (unsigned)s_keyboardHandle);
	return s_keyboardHandle >= 0;
}

static bool ps4_kbd_has(const uint16_t *usages, uint16_t usage) {
	int i;
	for (i = 0; i < KEYBOARD_KEYS; i++) {
		if (usages[i] == usage) return true;
	}
	return false;
}

static void ps4_kbd_changes(struct keyboard *keyboard, const uint16_t *from, const uint16_t *to, bool down) {
	int i;
	for (i = 0; i < KEYBOARD_KEYS; i++) {
		if (to[i] < 4 || to[i] > 0xff || ps4_kbd_has(from, to[i])) continue;
		if (keyboard->event_count < (int)(sizeof(keyboard->events) / sizeof(keyboard->events[0]))) {
			keyboard->events[keyboard->event_count++] = (struct keyboard_event){(uint8_t)to[i], down};
		}
	}
}

bool keyboard_poll(struct keyboard *keyboard) {
	static const uint16_t none[KEYBOARD_KEYS];
	static struct ps4_keyboard_sample samples[KEYBOARD_READINGS];
	static uint16_t held[KEYBOARD_KEYS];
	static uint8_t modifiers;
	static bool connected;
	int count, i;

	memset(keyboard, 0, sizeof(*keyboard));
	if (s_keyboardHandle < 0 || !p_sceKeyboardRead) return false;

	count = p_sceKeyboardRead(s_keyboardHandle, samples, KEYBOARD_READINGS);
	for (i = 0; i < count && i < KEYBOARD_READINGS; i++) {
		const struct ps4_keyboard_sample *s = &samples[i];
		const uint16_t *now;
		if ((s->connected != 0) != connected) {
			connected = s->connected != 0;
			Com_Printf("PS4 Keyboard: %s\n", connected ? "connected" : "disconnected");
		}
		now = connected ? s->usages : none;
		if (now[0] >= 1 && now[0] <= 3) continue;
		ps4_kbd_changes(keyboard, now, held, false);
		ps4_kbd_changes(keyboard, held, now, true);
		memcpy(held, now, sizeof(held));
		modifiers = connected ? (uint8_t)s->modifiers : 0;
	}
	keyboard->connected = connected;
	keyboard->modifiers = modifiers;
	return connected;
}
