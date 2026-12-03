/* Linux-only deterministic tests for the actual x64 telemetry routines.
   Windows calls are mocked with the Microsoft x64 ABI. Not part of the EXE. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MS __attribute__((ms_abi))
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL: %s (line %d)\n",#x,__LINE__); exit(1); } } while(0)
extern void MS init_telemetry(void), sample_all(void), shutdown_telemetry(void);
extern int32_t values[8],history[8][120], next_slot;
static int tick, net_up=1, cpu_ok=1, pdh_ok=1, has_battery=1, ram_ok=1, net_reset=0;
static uint64_t rx,tx;
/* ABI offsets independently derived from the published Windows structure. */
typedef struct { uint64_t luid; uint32_t index; uint8_t guid[16]; uint16_t alias[257],description[257]; uint32_t maclen; uint8_t mac[32], permanent[32]; uint32_t mtu,type,tunnel,media,physical,access,direction; uint8_t flags; uint32_t oper,admin,connect; uint8_t networkguid[16]; uint32_t connection; uint64_t speed_tx,speed_rx,in_octets,in[8],out_octets,out[8]; } Row;
typedef struct { uint32_t n; Row row; } Table;
_Static_assert(sizeof(Row)==1352,"row size");
_Static_assert(offsetof(Row,type)==1128,"type");
_Static_assert(offsetof(Row,flags)==1152,"flags");
_Static_assert(offsetof(Row,oper)==1156,"oper");
_Static_assert(offsetof(Row,in_octets)==1208,"rx");
_Static_assert(offsetof(Row,out_octets)==1280,"tx");
_Static_assert(offsetof(Table,row)==8,"row offset");
int MS PdhOpenQueryA(void *p,uint64_t u,void **q){*q=(void*)1;return 0;}
int MS PdhAddEnglishCounterA(void *q,const char *p,uint64_t u,void **h){*h=(void*)(uintptr_t)(strstr(p,"Read")?2:3);return 0;}
int MS PdhCloseQuery(void *q){return 0;}
int MS PdhCollectQueryData(void *q){return pdh_ok?0:1;}
int MS PdhGetFormattedCounterValue(void *h,uint32_t fmt,void *unused,void *out){*(uint32_t*)out=0;*(uint64_t*)((char*)out+8)=h==(void*)2?2048*1024:512*1024;return 0;}
int MS GetSystemTimes(uint64_t *idle,uint64_t *kernel,uint64_t *user){*idle=400ULL*tick;*kernel=600ULL*tick;*user=400ULL*tick;return cpu_ok;}
int MS GlobalMemoryStatusEx(void *p){CHECK(*(uint32_t*)p==64);((uint32_t*)p)[1]=42;return ram_ok;}
int MS GetIfTable2(Table **p){*p=calloc(1,sizeof(Table));(*p)->n=1;Row *r=&(*p)->row;r->luid=123;r->flags=1;r->oper=net_up?1:2;r->type=6;r->in_octets=rx;r->out_octets=tx;return 0;}
void MS FreeMibTable(void *p){free(p);}
uint64_t MS GetTickCount64(void){return tick*1000ULL;}
int MS GetSystemPowerStatus(uint8_t *p){p[1]=has_battery?0:128;p[2]=80;return 1;}
static void step(void){++tick;rx+=1024*1024;tx+=256*1024;sample_all();}
int main(void){
 init_telemetry(); CHECK(history[0][119]==-1); step();
 CHECK(values[0]==-1&&values[1]==42&&values[2]==-1&&values[4]==-1&&values[6]==80&&values[7]==-1);
 step(); CHECK(values[0]==60&&values[1]==42&&values[2]==2048&&values[3]==512&&values[4]==1024&&values[5]==256&&values[6]==80);
 CHECK(history[0][0]==-1&&history[0][1]==60&&next_slot==2);
 cpu_ok=pdh_ok=ram_ok=net_up=has_battery=0; step(); for(int i=0;i<8;i++)CHECK(values[i]==-1);
 cpu_ok=pdh_ok=ram_ok=net_up=has_battery=1; step(); CHECK(values[0]==-1&&values[2]==-1&&values[4]==-1);
 step(); CHECK(values[0]==60&&values[2]==2048&&values[4]==1024);
 rx=tx=0;step();CHECK(values[4]==-1&&values[5]==-1);step();CHECK(values[4]==1024);
 for(int i=0;i<130;i++)step(); CHECK(next_slot==137%120); CHECK(history[0][(next_slot+119)%120]==60);
 shutdown_telemetry();puts("PASS: ABI offsets, CPU deltas, RAM, PDH rates, network rates/reset, battery, failure/recovery, ring wrap");return 0;
}
