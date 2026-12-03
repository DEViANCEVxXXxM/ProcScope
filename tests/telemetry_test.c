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
extern int32_t values[9],history[9][120], next_slot,core_count,core_values[64],ram_total_mib,ram_used_mib,ac_state;
static int tick, net_up=1, cpu_ok=1, pdh_ok=1, has_battery=1, ram_ok=1, net_reset=0;
static uint64_t rx,tx;
static int gpu_ok=1, array_overflow=0;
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
int MS PdhAddEnglishCounterA(void *q,const char *p,uint64_t u,void **h){*h=(void*)(uintptr_t)(strstr(p,"Read")?2:strstr(p,"Write")?3:strstr(p,"GPU Engine")?4:strstr(p,"GPU Adapter")?5:6);return 0;}
int MS PdhCloseQuery(void *q){return 0;}
int MS PdhCollectQueryData(void *q){return pdh_ok?0:1;}
int MS PdhGetFormattedCounterValue(void *h,uint32_t fmt,void *unused,void *out){*(uint32_t*)out=0;*(uint64_t*)((char*)out+8)=h==(void*)2?2048*1024:512*1024;return 0;}
typedef struct { const char *name; uint32_t status; uint32_t pad; union { int64_t large; double dbl; } v; } Item;
_Static_assert(sizeof(Item)==24,"PDH item size");
_Static_assert(offsetof(Item,v)==16,"PDH item value offset");
int MS PdhGetFormattedCounterArrayA(void *h,uint32_t fmt,uint32_t *size,uint32_t *count,Item *out){
 CHECK(*size==1048576); if(array_overflow){*size=2097152;return 1;}
 if(h==(void*)4){
  CHECK(fmt==0x1200); if(!gpu_ok)return 1;
  Item a[]={ {"pid_101_luid_0x0_0x1_phys_0_eng_0_engtype_3D",0,0,{.dbl=20.25}},
   {"pid_202_luid_0x0_0x1_phys_0_eng_0_engtype_3D",1,0,{.dbl=40.25}},
   {"pid_303_luid_0x0_0x2_phys_0_eng_0_engtype_3D",0,0,{.dbl=52}},
   {"pid_404_luid_0x0_0x1_phys_0_eng_1_engtype_Copy",0,0,{.dbl=18}},
   {"pid_505_luid_0x0_0x1_phys_0_eng_0_engtype_3D",2,0,{.dbl=99}},
   {"bad_name",0,0,{.dbl=100}}, {"pid_606_luid_0x0_0x3_phys_0_eng_0_engtype_3D",0,0,{.dbl=-1}} };
  *count=sizeof(a)/sizeof(a[0]);memcpy(out,a,sizeof(a));return 0;
 }
 if(h==(void*)5){CHECK(fmt==0x1400);Item a[]={ {"adapter0",0,0,{.large=2LL<<30}}, {"adapter1",1,0,{.large=512LL<<20}}, {"invalid",2,0,{.large=9LL<<30}} };*count=3;memcpy(out,a,sizeof(a));return 0;}
 CHECK(h==(void*)6&&fmt==0x1400);Item a[]={ {"0,_Total",0,0,{.large=99}}, {"0,0",0,0,{.large=37}}, {"0,1",1,0,{.large=72}}, {"0,2",2,0,{.large=33}}, {"_Total",0,0,{.large=99}} };*count=5;memcpy(out,a,sizeof(a));return 0;
}
int MS GetSystemTimes(uint64_t *idle,uint64_t *kernel,uint64_t *user){*idle=400ULL*tick;*kernel=600ULL*tick;*user=400ULL*tick;return cpu_ok;}
int MS GlobalMemoryStatusEx(void *p){CHECK(*(uint32_t*)p==64);((uint32_t*)p)[1]=42;((uint64_t*)p)[1]=32ULL<<30;((uint64_t*)p)[2]=18ULL<<30;return ram_ok;}
int MS GetIfTable2(Table **p){*p=calloc(1,sizeof(Table));(*p)->n=1;Row *r=&(*p)->row;r->luid=123;r->flags=1;r->oper=net_up?1:2;r->type=6;r->in_octets=rx;r->out_octets=tx;return 0;}
void MS FreeMibTable(void *p){free(p);}
uint64_t MS GetTickCount64(void){return tick*1000ULL;}
int MS GetSystemPowerStatus(uint8_t *p){p[0]=1;p[1]=has_battery?0:128;p[2]=80;return 1;}
extern uint32_t MS worker_main(void *), refresh_snapshot(void);
extern uint32_t pause_generation,published_generation,snapshot_ready,worker_generation,sample_count;
extern uint32_t render_snapshot[];
static int lock_held=0, lock_busy=0, waits=0;
void MS AcquireSRWLockExclusive(void *lock){CHECK(!lock_held);lock_held=1;}
void MS ReleaseSRWLockExclusive(void *lock){CHECK(lock_held);lock_held=0;}
uint8_t MS TryAcquireSRWLockExclusive(void *lock){if(lock_busy)return 0;AcquireSRWLockExclusive(lock);return 1;}
void *MS CreateEventA(void *a,int m,int i,void *name){return (void*)7;}
void *MS CreateThread(void *a,uint64_t b,void *fn,void *arg,uint32_t flags,void *tid){return (void*)8;}
int MS CloseHandle(void *h){return 1;}
int MS SetEvent(void *h){return 1;}
uint32_t MS WaitForSingleObject(void *h,uint32_t ms){
 CHECK(!lock_held&&ms==1000);
 ++waits;
 if(waits==1){CHECK(snapshot_ready&&published_generation==0);CHECK(refresh_snapshot()==1);CHECK(refresh_snapshot()==0);pause_generation=1;}
 if(waits==2){CHECK(published_generation==0);CHECK(refresh_snapshot()==0);pause_generation=2;}
 if(waits==3){CHECK(published_generation==2);lock_busy=1;CHECK(refresh_snapshot()==0);lock_busy=0;CHECK(refresh_snapshot()==1);CHECK(render_snapshot[1]==sample_count);return 0;}
 ++tick;rx+=1024*1024;tx+=256*1024;return 258;
}
static void step(void){++tick;rx+=1024*1024;tx+=256*1024;sample_all();}
int main(void){
 init_telemetry(); CHECK(history[0][119]==-1); step();
 CHECK(values[0]==-1&&values[1]==42&&values[2]==-1&&values[4]==-1&&values[6]==80&&values[7]==-1);
 step(); CHECK(values[0]==60&&values[1]==42&&values[2]==2048&&values[3]==512&&values[4]==1024&&values[5]==256&&values[6]==80);
 CHECK(values[7]==61&&values[8]==2560&&core_count==3&&core_values[0]==37&&core_values[1]==72&&core_values[2]==-1);
 CHECK(ram_total_mib==32768&&ram_used_mib==14336&&ac_state==1);
 CHECK(history[0][0]==-1&&history[0][1]==60&&next_slot==2);
 cpu_ok=pdh_ok=ram_ok=net_up=has_battery=0; step(); for(int i=0;i<9;i++)CHECK(values[i]==-1);
 cpu_ok=pdh_ok=ram_ok=net_up=has_battery=1; step(); CHECK(values[0]==-1&&values[2]==-1&&values[4]==-1);
 step(); CHECK(values[0]==60&&values[2]==2048&&values[4]==1024);
 rx=tx=0;step();CHECK(values[4]==-1&&values[5]==-1);step();CHECK(values[4]==1024);
 for(int i=0;i<130;i++)step(); CHECK(next_slot==137%120); CHECK(history[0][(next_slot+119)%120]==60);
 gpu_ok=0;step();CHECK(values[7]==-1&&values[8]==2560);gpu_ok=1;array_overflow=1;step();CHECK(values[7]==-1&&values[8]==-1&&core_count==0&&values[2]==2048);array_overflow=0;step();CHECK(values[7]==61&&values[8]==2560);
 shutdown_telemetry();puts("PASS: ABI offsets, CPU deltas, RAM, PDH rates, network rates/reset, battery, GPU grouping and status, VRAM, core filtering, memory amounts, overflow, failure/recovery, ring wrap");
 next_slot=0;sample_count=0;pause_generation=0;worker_generation=0;CHECK(worker_main(NULL)==0);CHECK(waits==3&&sample_count==3&&next_slot==3);CHECK(history[0][1]==-1&&history[0][2]==-1);CHECK(!lock_held);puts("PASS: worker control flow, publication, pause/resume gap, snapshot generation, non-blocking UI refresh (mocked wait/lock)");return 0;
}
