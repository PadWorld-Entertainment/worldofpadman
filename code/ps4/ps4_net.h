#pragma once
#include <stdint.h>
#include <stddef.h>

void PS4_NetInit(void);
void PS4_NetShutdown(void);
uint32_t PS4_GetLocalIP(void);
uint32_t PS4_GetSubnetMask(void);
uint32_t PS4_GetSubnetBroadcast(void);
int PS4_GetNetPoolId(void);

int PS4_NetSocket(const char *name, int domain, int type, int protocol);
int PS4_NetBind(int s, const void *addr, uint32_t addrlen);
int PS4_NetSendto(int s, const void *buf, size_t len, int flags, const void *to, uint32_t tolen);
int PS4_NetRecvfrom(int s, void *buf, size_t len, int flags, void *from, uint32_t *fromlen);
int PS4_NetSetsockopt(int s, int level, int optname, const void *optval, uint32_t optlen);
int PS4_NetSocketClose(int s);
int PS4_NetSetNonBlocking(int s);
int PS4_NetErrno(void);
int PS4_NetResolveName(const char *hostname, uint32_t *out_addr_net);
