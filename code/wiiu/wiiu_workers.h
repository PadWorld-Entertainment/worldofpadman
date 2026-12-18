#ifndef WIIU_WORKERS_H
#define WIIU_WORKERS_H

typedef void (*wiiu_job_fn)(int workerIndex, int workerCount, void *userData);

void WiiU_WorkersInit(void);
void WiiU_WorkersShutdown(void);
void WiiU_WorkersRun(wiiu_job_fn fn, void *userData);
void WiiU_WorkersRunAll(wiiu_job_fn fn, void *userData);

#endif
