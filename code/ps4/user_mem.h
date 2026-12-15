/* Override malloc/free onto large mspace (SceLibcInternal too small). */
#ifndef USER_MEM_H
#define USER_MEM_H

#include <stddef.h>

#define USER_MEM_SIZE  (0xA0000000ULL)  /* 2560 MiB */
#define USER_MEM_ALIGN (16ULL * 1024)

#define ORBIS_KERNEL_MAP_FIXED  0x10

/* Force correct PROT_CPU_RW (VM_PROT_RW not in OpenOrbis headers). */
#undef ORBIS_KERNEL_PROT_CPU_RW
#define ORBIS_KERNEL_PROT_CPU_RW 0x03

typedef void *OrbisMspace;

typedef struct OrbisMallocManagedSize {
	unsigned short sz;
	unsigned short ver;
	unsigned int   reserv;
	size_t         maxSysSz;
	size_t         curSysSz;
	size_t         maxUseSz;
	size_t         curUseSz;
} OrbisMallocManagedSize;

/* SceLibcInternal mspace API. */
OrbisMspace sceLibcMspaceCreate(const char *, void *, size_t, unsigned int);
int         sceLibcMspaceDestroy(OrbisMspace);
void       *sceLibcMspaceMalloc(OrbisMspace, size_t);
void       *sceLibcMspaceCalloc(OrbisMspace, size_t, size_t);
void       *sceLibcMspaceRealloc(OrbisMspace, void *, size_t);
void       *sceLibcMspaceReallocalign(OrbisMspace, void *, size_t, size_t);
void       *sceLibcMspaceMemalign(OrbisMspace, size_t, size_t);
size_t      sceLibcMspaceMallocUsableSize(void *);
int         sceLibcMspacePosixMemalign(OrbisMspace, void **, size_t, size_t);
int         sceLibcMspaceFree(OrbisMspace, void *);
int         sceLibcMspaceMallocStats(OrbisMspace, OrbisMallocManagedSize *);
int         sceLibcMspaceMallocStatsFast(OrbisMspace, OrbisMallocManagedSize *);

#ifndef _ORBIS_LIBKERNEL_H_
int sceKernelReserveVirtualRange(void **, size_t, int, size_t);
int sceKernelMapNamedSystemFlexibleMemory(void **, size_t, int, int, const char *);
int sceKernelReleaseFlexibleMemory(void *, size_t);
int sceKernelMunmap(void *, size_t);
#endif

int  malloc_init(void);
int  malloc_get_debug(int *, int *, void **, size_t *);
int  posix_memalign(void **, size_t, size_t);
void *reallocalign(void *, size_t, size_t);
int  malloc_stats(OrbisMallocManagedSize *);
int  malloc_stats_fast(OrbisMallocManagedSize *);
size_t malloc_usable_size(void *);
int  malloc_finalize(void);
void get_user_mem_size(size_t *max_mem, size_t *cur_mem);

#endif /* USER_MEM_H */
