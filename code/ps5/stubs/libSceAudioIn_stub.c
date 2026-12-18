#include <stdint.h>

int sceAudioInInit(void)
{
   return -1;
}

int sceAudioInOpen(int32_t user, int32_t type, int32_t index, uint32_t grain, uint32_t rate,
                   uint32_t format)
{
   (void)user;
   (void)type;
   (void)index;
   (void)grain;
   (void)rate;
   (void)format;
   return -1;
}

int sceAudioInInput(int32_t port, void *samples)
{
   (void)port;
   (void)samples;
   return -1;
}

int sceAudioInClose(int32_t port)
{
   (void)port;
   return -1;
}
