#include "ps4_net.h"
#include <stddef.h>
#include <string.h>
#include <arpa/inet.h>
#include <orbis/libkernel.h>
#include <orbis/Net.h>
#include <orbis/NetCtl.h>
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"

#define NET_HEAP_SIZE (256 * 1024)
static int s_netMemId = -1;
static uint32_t s_localIP = 0, s_subnetMask = 0xFFFFFF00u, s_subnetBcast = 0;

void PS4_NetInit(void) {
	const char *sb = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int ret = 0, hNet, hCtl;
	int (*pNetInit)(void) = NULL, (*pPool)(const char *, int, int) = NULL, (*pCtlInit)(void) = NULL;
	int (*pGetInfo)(int, OrbisNetCtlInfo *) = NULL;
	snprintf(path, sizeof(path), "/%s/common/lib/libSceNet.sprx", sb ? sb : "system");
	hNet = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);
	snprintf(path, sizeof(path), "/%s/common/lib/libSceNetCtl.sprx", sb ? sb : "system");
	hCtl = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, &ret);
	if (hNet >= 0) {
		sceKernelDlsym(hNet, "sceNetInit", (void **)&pNetInit);
		sceKernelDlsym(hNet, "sceNetPoolCreate", (void **)&pPool);
	}
	if (hCtl >= 0) {
		sceKernelDlsym(hCtl, "sceNetCtlInit", (void **)&pCtlInit);
		sceKernelDlsym(hCtl, "sceNetCtlGetInfo", (void **)&pGetInfo);
	}
	if (pNetInit) pNetInit();
	if (pPool) s_netMemId = pPool("wop", NET_HEAP_SIZE, 0);
	if (pCtlInit) pCtlInit();
	if (pGetInfo) {
		OrbisNetCtlInfo info; struct in_addr a;
		memset(&info, 0, sizeof(info));
		if (pGetInfo(ORBIS_NET_CTL_INFO_IP_ADDRESS, &info) == 0 && inet_pton(AF_INET, info.ip_address, &a) == 1)
			s_localIP = ntohl(a.s_addr);
		memset(&info, 0, sizeof(info));
		if (pGetInfo(ORBIS_NET_CTL_INFO_NETMASK, &info) == 0 && inet_pton(AF_INET, info.netmask, &a) == 1)
			s_subnetMask = ntohl(a.s_addr);
		if (s_localIP) s_subnetBcast = htonl((s_localIP & s_subnetMask) | (~s_subnetMask));
	}
	Com_Printf("PS4 Net: initialized (pool=%d)\n", s_netMemId);
}
void PS4_NetShutdown(void) {}
uint32_t PS4_GetLocalIP(void) { return s_localIP; }
uint32_t PS4_GetSubnetMask(void) { return s_subnetMask; }
uint32_t PS4_GetSubnetBroadcast(void) { return s_subnetBcast; }
int PS4_GetNetPoolId(void) { return s_netMemId; }
