#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <orbis/libkernel.h>
#include <orbis/_types/audio_out.h>

#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
#include "../client/snd_local.h"

#define PS4_SND_SPEED 48000
#define PS4_SND_CHANNELS 2
#define PS4_SND_GRANULARITY 256
#define PS4_SND_SAMPLES 16384

static int32_t (*p_sceAudioOutInit)(void);
static int32_t (*p_sceAudioOutOpen)(int32_t userId, enum OrbisAudioOutPort type, int32_t index, uint32_t length, uint32_t sampleRate, uint32_t paramType);
static int32_t (*p_sceAudioOutOutput)(int32_t handle, const void *ptr);
static int32_t (*p_sceAudioOutClose)(int32_t handle);
static int32_t (*p_sceUserServiceInitialize)(void *param);
static int32_t (*p_sceUserServiceGetInitialUser)(int32_t *userId);

static qboolean snd_inited;
static volatile qboolean snd_running;
static int32_t snd_handle = -1;
static int dmapos;
static int dmasize;
static pthread_t snd_thread;
static pthread_mutex_t snd_lock = PTHREAD_MUTEX_INITIALIZER;
static int16_t snd_outbuf[PS4_SND_GRANULARITY * PS4_SND_CHANNELS];

static void *PS4_AudioThread(void *arg) {
	(void)arg;
	while (snd_running) {
		int bytes = (int)sizeof(snd_outbuf);
		byte *out = (byte *)snd_outbuf;

		pthread_mutex_lock(&snd_lock);
		if (!snd_inited || !dma.buffer) {
			memset(out, 0, (size_t)bytes);
		} else {
			int pos = dmapos * 2;
			while (bytes > 0) {
				int run = dmasize - pos;
				if (run > bytes) {
					run = bytes;
				}
				memcpy(out, dma.buffer + pos, (size_t)run);
				memset(dma.buffer + pos, 0, (size_t)run);
				out += run;
				bytes -= run;
				pos = (pos + run) % dmasize;
			}
			dmapos = pos / 2;
		}
		pthread_mutex_unlock(&snd_lock);

		if (p_sceAudioOutOutput && snd_handle >= 0) {
			p_sceAudioOutOutput(snd_handle, snd_outbuf);
		}
	}
	return NULL;
}

qboolean SNDDMA_Init(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hAudio, hUser, ret, userId = -1;

	if (snd_inited) {
		return qtrue;
	}

	snprintf(path, sizeof(path), "/%s/common/lib/libSceAudioOut.sprx", sw ? sw : "system");
	hAudio = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hAudio < 0) {
		Com_Printf("PS4 Audio: failed to load libSceAudioOut.sprx (0x%08X)\n", (unsigned)hAudio);
		return qfalse;
	}

	sceKernelDlsym(hAudio, "sceAudioOutInit", (void **)&p_sceAudioOutInit);
	sceKernelDlsym(hAudio, "sceAudioOutOpen", (void **)&p_sceAudioOutOpen);
	sceKernelDlsym(hAudio, "sceAudioOutOutput", (void **)&p_sceAudioOutOutput);
	sceKernelDlsym(hAudio, "sceAudioOutClose", (void **)&p_sceAudioOutClose);

	if (!p_sceAudioOutInit || !p_sceAudioOutOpen || !p_sceAudioOutOutput || !p_sceAudioOutClose) {
		Com_Printf("PS4 Audio: missing sceAudioOut symbols\n");
		return qfalse;
	}

	snprintf(path, sizeof(path), "/%s/common/lib/libSceUserService.sprx", sw ? sw : "system");
	hUser = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hUser >= 0) {
		sceKernelDlsym(hUser, "sceUserServiceInitialize", (void **)&p_sceUserServiceInitialize);
		sceKernelDlsym(hUser, "sceUserServiceGetInitialUser", (void **)&p_sceUserServiceGetInitialUser);
	}
	if (p_sceUserServiceInitialize) {
		p_sceUserServiceInitialize(NULL);
	}
	if (p_sceUserServiceGetInitialUser) {
		p_sceUserServiceGetInitialUser(&userId);
	}

	ret = p_sceAudioOutInit();
	if (ret < 0 && ret != (int32_t)0x8026000E) {
		Com_Printf("PS4 Audio: sceAudioOutInit failed (0x%08X)\n", (unsigned)ret);
		return qfalse;
	}

	snd_handle = p_sceAudioOutOpen(userId, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
		PS4_SND_GRANULARITY, PS4_SND_SPEED, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	if (snd_handle < 0 && userId != 1) {
		snd_handle = p_sceAudioOutOpen(1, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
			PS4_SND_GRANULARITY, PS4_SND_SPEED, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	}
	if (snd_handle < 0) {
		snd_handle = p_sceAudioOutOpen(0xFF, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
			PS4_SND_GRANULARITY, PS4_SND_SPEED, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	}
	if (snd_handle < 0) {
		Com_Printf("PS4 Audio: sceAudioOutOpen failed (0x%08X, userId=0x%08X)\n", (unsigned)snd_handle, (unsigned)userId);
		return qfalse;
	}

	dmapos = 0;
	dma.samplebits = 16;
	dma.isfloat = 0;
	dma.channels = PS4_SND_CHANNELS;
	dma.samples = PS4_SND_SAMPLES;
	dma.fullsamples = dma.samples / dma.channels;
	dma.submission_chunk = 1;
	dma.speed = PS4_SND_SPEED;
	dmasize = dma.samples * (dma.samplebits / 8);
	dma.buffer = (byte *)calloc(1, (size_t)dmasize);
	if (!dma.buffer) {
		p_sceAudioOutClose(snd_handle);
		snd_handle = -1;
		return qfalse;
	}

	snd_inited = qtrue;
	snd_running = qtrue;
	if (pthread_create(&snd_thread, NULL, PS4_AudioThread, NULL) != 0) {
		Com_Printf("PS4 Audio: pthread_create failed\n");
		snd_running = qfalse;
		snd_inited = qfalse;
		free(dma.buffer);
		dma.buffer = NULL;
		p_sceAudioOutClose(snd_handle);
		snd_handle = -1;
		return qfalse;
	}

	Com_Printf("PS4 Audio: %d Hz, %d ch, %d bits (handle=%d, userId=0x%08X)\n",
		dma.speed, dma.channels, dma.samplebits, snd_handle, (unsigned)userId);
	return qtrue;
}

int SNDDMA_GetDMAPos(void) {
	return dmapos;
}

void SNDDMA_Shutdown(void) {
	if (!snd_inited) {
		return;
	}
	snd_running = qfalse;
	pthread_join(snd_thread, NULL);

	pthread_mutex_lock(&snd_lock);
	snd_inited = qfalse;
	if (dma.buffer) {
		free(dma.buffer);
		dma.buffer = NULL;
	}
	dmapos = 0;
	pthread_mutex_unlock(&snd_lock);

	if (snd_handle >= 0 && p_sceAudioOutClose) {
		p_sceAudioOutClose(snd_handle);
		snd_handle = -1;
	}
}

void SNDDMA_BeginPainting(void) {
	pthread_mutex_lock(&snd_lock);
}

void SNDDMA_Submit(void) {
	pthread_mutex_unlock(&snd_lock);
}

void SNDDMA_MasterGain(float val);
void SNDDMA_MasterGain(float val) {
	(void)val;
}

void SNDDMA_SoundInfo(void) {
	Com_Printf("PS4 AudioOut: %d Hz, %d ch, %d bits\n", dma.speed, dma.channels, dma.samplebits);
}
