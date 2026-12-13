#include "wiiu_workers.h"
#include <coreinit/thread.h>
#include <coreinit/semaphore.h>
#include <coreinit/memdefaultheap.h>
#include <whb/log.h>
#include <string.h>

#define WIIU_NUM_WORKERS 2
#define WIIU_WORKER_STACK (32 * 1024)

static OSThread s_threads[WIIU_NUM_WORKERS];
static void *s_stacks[WIIU_NUM_WORKERS];
static OSSemaphore s_startSem[WIIU_NUM_WORKERS];
static OSSemaphore s_doneSem;
static volatile int s_quit;
static wiiu_job_fn volatile s_jobFn;
static void *volatile s_jobData;
static int s_inited;

static int WiiU_WorkerEntry(int argc, void *argv)
{
	int id = argc;
	(void)argv;
	for (;;) {
		OSWaitSemaphore(&s_startSem[id]);
		if (s_quit) break;
		if (s_jobFn) s_jobFn(id, WIIU_NUM_WORKERS, s_jobData);
		OSSignalSemaphore(&s_doneSem);
	}
	return 0;
}

void WiiU_WorkersInit(void)
{
	static const OSThreadAttributes aff[WIIU_NUM_WORKERS] = { OS_THREAD_ATTRIB_AFFINITY_CPU0, OS_THREAD_ATTRIB_AFFINITY_CPU2 };
	static const char *names[WIIU_NUM_WORKERS] = { "wop-worker-0", "wop-worker-2" };
	int i;
	if (s_inited) return;
	s_quit = 0;
	OSInitSemaphore(&s_doneSem, 0);
	for (i = 0; i < WIIU_NUM_WORKERS; i++) {
		OSInitSemaphore(&s_startSem[i], 0);
		s_stacks[i] = MEMAllocFromDefaultHeapEx(WIIU_WORKER_STACK, 16);
		if (!s_stacks[i]) return;
		memset(&s_threads[i], 0, sizeof(OSThread));
		if (!OSCreateThread(&s_threads[i], WiiU_WorkerEntry, i, NULL, (uint8_t *)s_stacks[i] + WIIU_WORKER_STACK, WIIU_WORKER_STACK, 16, aff[i])) return;
		OSSetThreadName(&s_threads[i], names[i]);
		OSResumeThread(&s_threads[i]);
	}
	s_inited = 1;
	WHBLogPrintf("[wop-u] Multi-core worker pool ready (Core 0 + Core 2)");
}

void WiiU_WorkersShutdown(void)
{
	int i, res = 0;
	if (!s_inited) return;
	s_quit = 1;
	for (i = 0; i < WIIU_NUM_WORKERS; i++) OSSignalSemaphore(&s_startSem[i]);
	for (i = 0; i < WIIU_NUM_WORKERS; i++) {
		OSJoinThread(&s_threads[i], &res);
		if (s_stacks[i]) { MEMFreeToDefaultHeap(s_stacks[i]); s_stacks[i] = NULL; }
	}
	s_inited = 0;
}

void WiiU_WorkersRun(wiiu_job_fn fn, void *userData)
{
	int i;
	if (!s_inited || !fn) { if (fn) fn(0, 1, userData); return; }
	s_jobFn = fn; s_jobData = userData;
	for (i = 0; i < WIIU_NUM_WORKERS; i++) OSSignalSemaphore(&s_startSem[i]);
	for (i = 0; i < WIIU_NUM_WORKERS; i++) OSWaitSemaphore(&s_doneSem);
	s_jobFn = NULL;
}

void WiiU_WorkersRunAll(wiiu_job_fn fn, void *userData)
{
	int i;
	if (!fn) return;
	if (!s_inited) { fn(0, 1, userData); return; }
	s_jobFn = fn; s_jobData = userData;
	for (i = 0; i < WIIU_NUM_WORKERS; i++) OSSignalSemaphore(&s_startSem[i]);
	fn(WIIU_NUM_WORKERS, WIIU_NUM_WORKERS + 1, userData);
	for (i = 0; i < WIIU_NUM_WORKERS; i++) OSWaitSemaphore(&s_doneSem);
	s_jobFn = NULL;
}
