/* Test-only layout model. Windows job validates actual SDK types independently.
   Sources: evntrace.h / evntcons.h; default Windows x64 packing. */
#ifndef PROCSCOPE_ETW_ABI_H
#define PROCSCOPE_ETW_ABI_H
#include <stddef.h>
#include <stdint.h>
#define PS_ASSERT(e) _Static_assert((e), #e)
#if defined(_WIN32) && !defined(PROCSCOPE_MOCK_ABI)
#include <windows.h>
#include <evntrace.h>
#include <evntcons.h>
#else
/* Public SDK field order, not a padding blob matching the assembly offsets. */
typedef struct { uint32_t a; uint16_t b,c; uint8_t d[8]; } GUID;
typedef struct { uint16_t fields[8]; } SYSTEMTIME;
typedef struct {
 int32_t Bias; uint16_t StandardName[32]; SYSTEMTIME StandardDate;
 int32_t StandardBias; uint16_t DaylightName[32]; SYSTEMTIME DaylightDate; int32_t DaylightBias;
} TIME_ZONE_INFORMATION;
typedef struct {
 uint16_t Size, FieldTypeFlags; uint32_t Version, ThreadId, ProcessId;
 int64_t TimeStamp; GUID Guid; uint64_t ProcessorTime;
} EVENT_TRACE_HEADER;
typedef struct {
 EVENT_TRACE_HEADER Header; uint32_t InstanceId, ParentInstanceId; GUID ParentGuid;
 void *MofData; uint32_t MofLength, ClientContext;
} EVENT_TRACE;
typedef struct {
 uint32_t BufferSize, Version, ProviderVersion, NumberOfProcessors; int64_t EndTime;
 uint32_t TimerResolution, MaximumFileSize, LogFileMode, BuffersWritten;
 GUID LogInstanceGuid; void *LoggerName, *LogFileName; TIME_ZONE_INFORMATION TimeZone;
 int64_t BootTime, PerfFreq, StartTime; uint32_t ReservedFlags, BuffersLost;
} TRACE_LOGFILE_HEADER;
typedef struct {
 char *LogFileName, *LoggerName; int64_t CurrentTime; uint32_t BuffersRead, ProcessTraceMode;
 EVENT_TRACE CurrentEvent; TRACE_LOGFILE_HEADER LogfileHeader;
 void *BufferCallback; uint32_t BufferSize, Filled, EventsLost; void *EventRecordCallback;
 uint32_t IsKernelTrace; void *Context;
} EVENT_TRACE_LOGFILEA;
#endif
PS_ASSERT(sizeof(void*) == 8);
PS_ASSERT(sizeof(EVENT_TRACE_HEADER) == 48);
PS_ASSERT(sizeof(EVENT_TRACE) == 88);
PS_ASSERT(sizeof(TRACE_LOGFILE_HEADER) == 280);
PS_ASSERT(sizeof(EVENT_TRACE_LOGFILEA) == 448);
PS_ASSERT(offsetof(EVENT_TRACE_LOGFILEA, LoggerName) == 8);
PS_ASSERT(offsetof(EVENT_TRACE_LOGFILEA, ProcessTraceMode) == 28);
PS_ASSERT(offsetof(EVENT_TRACE_LOGFILEA, BufferCallback) == 400);
PS_ASSERT(offsetof(EVENT_TRACE_LOGFILEA, EventRecordCallback) == 424);
#if defined(_WIN32) && !defined(PROCSCOPE_MOCK_ABI)
PS_ASSERT(sizeof(EVENT_TRACE_PROPERTIES) == 120);
PS_ASSERT(offsetof(IMAGE_LOAD_CONFIG_DIRECTORY64, DependentLoadFlags) == 0x4e);
PS_ASSERT(offsetof(WNODE_HEADER, Guid) == 24);
PS_ASSERT(offsetof(EVENT_TRACE_PROPERTIES, Wnode) == 0);
PS_ASSERT(offsetof(EVENT_TRACE_PROPERTIES, LoggerNameOffset) == 116);
PS_ASSERT(sizeof(EVENT_RECORD) == 112);
PS_ASSERT(offsetof(EVENT_RECORD, UserDataLength) == 86);
PS_ASSERT(offsetof(EVENT_RECORD, UserData) == 96);
#endif
#endif
