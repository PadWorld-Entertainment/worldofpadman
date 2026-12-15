#pragma once
#include <stdint.h>
void PS4_NetInit(void);
void PS4_NetShutdown(void);
uint32_t PS4_GetLocalIP(void);
uint32_t PS4_GetSubnetMask(void);
uint32_t PS4_GetSubnetBroadcast(void);
int PS4_GetNetPoolId(void);
