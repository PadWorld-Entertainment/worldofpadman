#include "ps4_net.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <orbis/libkernel.h>
#include <orbis/Net.h>
#include <orbis/NetCtl.h>
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"

#define NET_HEAP_SIZE (256 * 1024)
#define PS4_SOL_SOCKET 0xffff
#define PS4_SO_SNDTIMEO 0x1005
#define PS4_SO_NBIO 0x1200

static int s_netMemId = -1;
static uint32_t s_localIP = 0, s_subnetMask = 0xFFFFFF00u, s_subnetBcast = 0;

static int (*p_sceNetInit)(void);
static int (*p_sceNetPoolCreate)(const char *, int, int);
static int (*p_sceNetPoolDestroy)(int);
static int (*p_sceNetSocket)(const char *, int, int, int);
static int (*p_sceNetBind)(int, const void *, uint32_t);
static int (*p_sceNetSendto)(int, const void *, size_t, int, const void *, uint32_t);
static int (*p_sceNetRecvfrom)(int, void *, size_t, int, void *, uint32_t *);
static int (*p_sceNetSetsockopt)(int, int, int, const void *, uint32_t);
static int (*p_sceNetSocketClose)(int);
static int *(*p_sceNetErrnoLoc)(void);
static int (*p_sceNetResolverCreate)(const char *, int, int);
static int (*p_sceNetResolverStartNtoa)(int, const char *, struct in_addr *, int, int, int);
static int (*p_sceNetResolverDestroy)(int);

void PS4_NetInit(void) {
	const char *sb = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int ret = 0, hNet, hCtl;
	int (*pCtlInit)(void) = NULL;
	int (*pGetInfo)(int, OrbisNetCtlInfo *) = NULL;

	snprintf(path, sizeof(path), "/%s/common/lib/libSceNet.sprx", sb ? sb : "system");
	hNet = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);
	snprintf(path, sizeof(path), "/%s/common/lib/libSceNetCtl.sprx", sb ? sb : "system");
	hCtl = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);

	if (hNet >= 0) {
		sceKernelDlsym(hNet, "sceNetInit", (void **)&p_sceNetInit);
		sceKernelDlsym(hNet, "sceNetPoolCreate", (void **)&p_sceNetPoolCreate);
		sceKernelDlsym(hNet, "sceNetPoolDestroy", (void **)&p_sceNetPoolDestroy);
		sceKernelDlsym(hNet, "sceNetSocket", (void **)&p_sceNetSocket);
		sceKernelDlsym(hNet, "sceNetBind", (void **)&p_sceNetBind);
		sceKernelDlsym(hNet, "sceNetSendto", (void **)&p_sceNetSendto);
		sceKernelDlsym(hNet, "sceNetRecvfrom", (void **)&p_sceNetRecvfrom);
		sceKernelDlsym(hNet, "sceNetSetsockopt", (void **)&p_sceNetSetsockopt);
		sceKernelDlsym(hNet, "sceNetSocketClose", (void **)&p_sceNetSocketClose);
		sceKernelDlsym(hNet, "sceNetErrnoLoc", (void **)&p_sceNetErrnoLoc);
		sceKernelDlsym(hNet, "sceNetResolverCreate", (void **)&p_sceNetResolverCreate);
		sceKernelDlsym(hNet, "sceNetResolverStartNtoa", (void **)&p_sceNetResolverStartNtoa);
		sceKernelDlsym(hNet, "sceNetResolverDestroy", (void **)&p_sceNetResolverDestroy);
	}
	if (hCtl >= 0) {
		sceKernelDlsym(hCtl, "sceNetCtlInit", (void **)&pCtlInit);
		sceKernelDlsym(hCtl, "sceNetCtlGetInfo", (void **)&pGetInfo);
	}
	if (p_sceNetInit) p_sceNetInit();
	if (p_sceNetPoolCreate) s_netMemId = p_sceNetPoolCreate("wop", NET_HEAP_SIZE, 0);
	if (pCtlInit) pCtlInit();
	if (pGetInfo) {
		OrbisNetCtlInfo info;
		struct in_addr a;
		memset(&info, 0, sizeof(info));
		if (pGetInfo(ORBIS_NET_CTL_INFO_IP_ADDRESS, &info) == 0 && inet_pton(AF_INET, info.ip_address, &a) == 1) {
			s_localIP = ntohl(a.s_addr);
			Com_Printf("PS4 Net: local IP = %s\n", info.ip_address);
		}
		memset(&info, 0, sizeof(info));
		if (pGetInfo(ORBIS_NET_CTL_INFO_NETMASK, &info) == 0 && inet_pton(AF_INET, info.netmask, &a) == 1) {
			s_subnetMask = ntohl(a.s_addr);
			Com_Printf("PS4 Net: netmask  = %s\n", info.netmask);
		}
		if (s_localIP) {
			struct in_addr ba;
			s_subnetBcast = htonl((s_localIP & s_subnetMask) | (~s_subnetMask));
			ba.s_addr = s_subnetBcast;
			Com_Printf("PS4 Net: broadcast = %s\n", inet_ntoa(ba));
		}
	}
	Com_Printf("PS4 Net: initialized (pool=%d)\n", s_netMemId);
}

void PS4_NetShutdown(void) {}
uint32_t PS4_GetLocalIP(void) { return s_localIP; }
uint32_t PS4_GetSubnetMask(void) { return s_subnetMask; }
uint32_t PS4_GetSubnetBroadcast(void) { return s_subnetBcast; }
int PS4_GetNetPoolId(void) { return s_netMemId; }

int PS4_NetSocket(const char *name, int domain, int type, int protocol) {
	return p_sceNetSocket ? p_sceNetSocket(name, domain, type, protocol) : -1;
}
int PS4_NetBind(int s, const void *addr, uint32_t addrlen) {
	return p_sceNetBind ? p_sceNetBind(s, addr, addrlen) : -1;
}
int PS4_NetSendto(int s, const void *buf, size_t len, int flags, const void *to, uint32_t tolen) {
	return p_sceNetSendto ? p_sceNetSendto(s, buf, len, flags, to, tolen) : -1;
}
int PS4_NetRecvfrom(int s, void *buf, size_t len, int flags, void *from, uint32_t *fromlen) {
	return p_sceNetRecvfrom ? p_sceNetRecvfrom(s, buf, len, flags, from, fromlen) : -1;
}
int PS4_NetSetsockopt(int s, int level, int optname, const void *optval, uint32_t optlen) {
	return p_sceNetSetsockopt ? p_sceNetSetsockopt(s, level, optname, optval, optlen) : -1;
}
int PS4_NetSocketClose(int s) {
	return p_sceNetSocketClose ? p_sceNetSocketClose(s) : -1;
}
int PS4_NetSetNonBlocking(int s) {
	int nbio = 1;
	struct timeval snd = {0, 50000};
	if (!p_sceNetSetsockopt) return -1;
	p_sceNetSetsockopt(s, PS4_SOL_SOCKET, PS4_SO_NBIO, &nbio, sizeof(nbio));
	p_sceNetSetsockopt(s, PS4_SOL_SOCKET, PS4_SO_SNDTIMEO, &snd, sizeof(snd));
	return 0;
}
int PS4_NetErrno(void) {
	if (p_sceNetErrnoLoc) {
		int *p = p_sceNetErrnoLoc();
		if (p) return *p;
	}
	return 0;
}
int PS4_NetResolveName(const char *hostname, uint32_t *out_addr_net) {
	int pool, rid, rc;
	struct in_addr resolved;
	if (!p_sceNetPoolCreate || !p_sceNetPoolDestroy || !p_sceNetResolverCreate ||
		!p_sceNetResolverStartNtoa || !p_sceNetResolverDestroy || !hostname || !out_addr_net) {
		return -1;
	}
	pool = p_sceNetPoolCreate("wopdns", 64 * 1024, 0);
	if (pool < 0) return -1;
	rid = p_sceNetResolverCreate("wopdns", pool, 0);
	if (rid < 0) {
		p_sceNetPoolDestroy(pool);
		return -1;
	}
	memset(&resolved, 0, sizeof(resolved));
	rc = p_sceNetResolverStartNtoa(rid, hostname, &resolved, 3 * 1000 * 1000, 2, 0);
	p_sceNetResolverDestroy(rid);
	p_sceNetPoolDestroy(pool);
	if (rc == 0) {
		*out_addr_net = resolved.s_addr;
		return 0;
	}
	return -1;
}
