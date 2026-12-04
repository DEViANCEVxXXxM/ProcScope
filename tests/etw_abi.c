/* Compile using the real Windows SDK on an x64 Windows build runner. */
#if defined(_WIN32)
#include <winsock2.h>
#include <ws2ipdef.h>
#endif
#include "etw_abi.h"
#if defined(_WIN32)
#include <iphlpapi.h>
#include <netioapi.h>
#include <psapi.h>
#include <pdh.h>
#include <dxgi.h>
#include <shellapi.h>
/* Additional independent SDK checks for manually addressed provider/UI layouts. */
PS_ASSERT(sizeof(MIB_IF_ROW2) == 1352);
PS_ASSERT(offsetof(MIB_IF_TABLE2, Table) == 8);
PS_ASSERT(offsetof(MIB_IF_ROW2, Alias) == 28);
PS_ASSERT(offsetof(MIB_IF_ROW2, Description) == 542);
PS_ASSERT(offsetof(MIB_IF_ROW2, Type) == 1128);
PS_ASSERT(offsetof(MIB_IF_ROW2, InterfaceAndOperStatusFlags) == 1152);
PS_ASSERT(offsetof(MIB_IF_ROW2, OperStatus) == 1156);
PS_ASSERT(offsetof(MIB_IF_ROW2, TransmitLinkSpeed) == 1192);
PS_ASSERT(offsetof(MIB_IF_ROW2, ReceiveLinkSpeed) == 1200);
PS_ASSERT(offsetof(MIB_IF_ROW2, InOctets) == 1208);
PS_ASSERT(offsetof(MIB_IF_ROW2, InDiscards) == 1232);
PS_ASSERT(offsetof(MIB_IF_ROW2, InErrors) == 1240);
PS_ASSERT(offsetof(MIB_IF_ROW2, OutOctets) == 1280);
PS_ASSERT(offsetof(MIB_IF_ROW2, OutDiscards) == 1304);
PS_ASSERT(offsetof(MIB_IF_ROW2, OutErrors) == 1312);
PS_ASSERT(sizeof(PDH_FMT_COUNTERVALUE_ITEM_A) == 24);
PS_ASSERT(offsetof(PDH_FMT_COUNTERVALUE_ITEM_A, FmtValue) == 8);
PS_ASSERT(offsetof(PDH_FMT_COUNTERVALUE, largeValue) == 8);
PS_ASSERT(sizeof(MEMORYSTATUSEX) == 64);
PS_ASSERT(sizeof(PROCESS_MEMORY_COUNTERS_EX) == 80);
PS_ASSERT(offsetof(PROCESS_MEMORY_COUNTERS_EX, WorkingSetSize) == 16);
PS_ASSERT(offsetof(PROCESS_MEMORY_COUNTERS_EX, PrivateUsage) == 72);
PS_ASSERT(sizeof(PERFORMANCE_INFORMATION) == 104);
PS_ASSERT(offsetof(PERFORMANCE_INFORMATION, PageSize) == 80);
PS_ASSERT(offsetof(PERFORMANCE_INFORMATION, HandleCount) == 88);
PS_ASSERT(offsetof(PERFORMANCE_INFORMATION, ProcessCount) == 92);
PS_ASSERT(offsetof(PERFORMANCE_INFORMATION, ThreadCount) == 96);
PS_ASSERT(sizeof(DXGI_ADAPTER_DESC1) == 312);
PS_ASSERT(offsetof(DXGI_ADAPTER_DESC1, DedicatedVideoMemory) == 272);
PS_ASSERT(offsetof(DXGI_ADAPTER_DESC1, AdapterLuid) == 296);
PS_ASSERT(offsetof(DXGI_ADAPTER_DESC1, Flags) == 304);
PS_ASSERT(sizeof(STORAGE_TEMPERATURE_INFO) == 16);
PS_ASSERT(offsetof(STORAGE_TEMPERATURE_DATA_DESCRIPTOR, TemperatureInfo) == 24);
PS_ASSERT(sizeof(STORAGE_TEMPERATURE_DATA_DESCRIPTOR) == 40);
PS_ASSERT(sizeof(WNDCLASSEXA) == 80);
PS_ASSERT(sizeof(WINDOWPLACEMENT) == 44);
PS_ASSERT(offsetof(WINDOWPLACEMENT, rcNormalPosition) == 28);
PS_ASSERT(sizeof(PAINTSTRUCT) == 72);
PS_ASSERT(sizeof(TRACKMOUSEEVENT) == 24);
PS_ASSERT(sizeof(NOTIFYICONDATAA) == 528);
#endif
int main(void) { return 0; }
