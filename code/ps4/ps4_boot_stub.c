#include <stdio.h>
#include <unistd.h>
#include <orbis/libkernel.h>

typedef int (*fn_hide_t)(void);
typedef int (*fn_exit_t)(const char *, const char *const *);

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  setvbuf(stdout, NULL, _IONBF, 0);
  const char *sb = sceKernelGetFsSandboxRandomWord();
  char path[256];
  int ret = 0;
  snprintf(path, sizeof(path), "/%s/common/lib/libSceSystemService.sprx", sb ? sb : "system");
  int h = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);
  printf("[World of Padman] PS4 boot stub alive on CUSA99517! handle=0x%X\n", h);
  fn_hide_t p_hide = NULL;
  fn_exit_t p_exit = NULL;
  if (h >= 0) {
    sceKernelDlsym(h, "sceSystemServiceHideSplashScreen", (void **)&p_hide);
    sceKernelDlsym(h, "sceSystemServiceLoadExec", (void **)&p_exit);
  }
  if (p_hide) p_hide();
  sceKernelUsleep(2 * 1000000);
  printf("[World of Padman] ends: clean exit\n");
  if (p_exit) p_exit("exit", NULL);
  for (;;) { sceKernelUsleep(100000); }
  return 0;
}
