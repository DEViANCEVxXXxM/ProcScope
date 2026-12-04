#include "etw_abi.h"
/* Linux/Windows deterministic tests for the actual x64 telemetry routines.
   Windows calls are mocked with the Microsoft x64 ABI. Not part of the EXE. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iconv.h>
#define MS __attribute__((ms_abi))
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL: %s (line %d)\n",#x,__LINE__); exit(1); } } while(0)
extern void MS init_telemetry(void), sample_all(void), shutdown_telemetry(void);
extern int32_t values[9],history[9][120], next_slot,core_count,ram_total_mib,ram_used_mib,ac_state;
static int tick, net_up=1, cpu_ok=1, pdh_ok=1, has_battery=1, ram_ok=1, net_reset=0;
static uint64_t rx,tx;
static int shared_ok=1, bad_ram=0;
static int gpu_ok=1, array_overflow=0, net_two=0, reverse_order=0;
static int unicode_meta,net_qpc_pending,net_qpc_fail,heap_fail,heap_allocs,heap_frees;
static int64_t net_qpc_offset;
void* MS GetProcessHeap(void){return (void*)123;}
void* MS HeapAlloc(void*h,unsigned flags,size_t n){CHECK(h==(void*)123&&!flags&&n>1048576&&n<=8388608);if(heap_fail)return NULL;heap_allocs++;return malloc(n);}
int MS HeapFree(void*h,unsigned flags,void*p){CHECK(h==(void*)123&&!flags&&p);heap_frees++;free(p);return 1;}
/* ABI offsets independently derived from the published Windows structure. */
typedef struct { uint64_t luid; uint32_t index; uint8_t guid[16]; uint16_t alias[257],description[257]; uint32_t maclen; uint8_t mac[32], permanent[32]; uint32_t mtu,type,tunnel,media,physical,access,direction; uint8_t flags; uint32_t oper,admin,connect; uint8_t networkguid[16]; uint32_t connection; uint64_t speed_tx,speed_rx,in_octets,in[8],out_octets,out[8]; } Row;
typedef struct { uint32_t n; Row row; } Table;
_Static_assert(sizeof(Row)==1352,"row size");
_Static_assert(offsetof(Row,type)==1128,"type");
_Static_assert(offsetof(Row,description)==542,"description");
_Static_assert(offsetof(Row,flags)==1152,"flags");
_Static_assert(offsetof(Row,oper)==1156,"oper");
_Static_assert(offsetof(Row,in_octets)==1208,"rx");
_Static_assert(offsetof(Row,out_octets)==1280,"tx");
_Static_assert(offsetof(Table,row)==8,"row offset");
int MS PdhOpenQueryA(void *p,uint64_t u,void **q){*q=(void*)1;return 0;}
int MS PdhAddEnglishCounterA(void *q,const char *p,uint64_t u,void **h){*h=(void*)(uintptr_t)(strstr(p,"Disk Transfers/sec")?9:strstr(p,"Avg. Disk sec/Transfer")?10:strstr(p,"% Idle Time")?11:strstr(p,"Read")?(strstr(p,"(*)")?7:2):strstr(p,"Write")?(strstr(p,"(*)")?8:3):strstr(p,"GPU Engine")?4:strstr(p,"Shared Usage")?12:strstr(p,"GPU Adapter")?5:6);return 0;}
int MS PdhCloseQuery(void *q){return 0;}
int MS PdhCollectQueryData(void *q){return pdh_ok?0:1;}
int MS PdhGetFormattedCounterValue(void *h,uint32_t fmt,void *unused,void *out){*(uint32_t*)out=0;*(uint64_t*)((char*)out+8)=h==(void*)2?2048*1024:512*1024;return 0;}
typedef struct { const char *name; uint32_t status; uint32_t pad; union { int64_t large; double dbl; } v; } Item;
_Static_assert(sizeof(Item)==24,"PDH item size");
_Static_assert(offsetof(Item,v)==16,"PDH item value offset");
int MS PdhGetFormattedCounterArrayA(void *h,uint32_t fmt,uint32_t *size,uint32_t *count,Item *out){
 CHECK(*size>=1048576&&*size<=8388608);
 if(array_overflow==1){*size=2097152;return 1;}
 if(array_overflow==2&&*size<2097152){*size=2097152;return 0x800007d2;}
 if(array_overflow==3){*size=9000000;return 0x800007d2;}
 if(array_overflow==4){*size=4194304;return 0x800007d2;}
 if((uintptr_t)h>=9&&(uintptr_t)h<=11){CHECK(fmt==0x1200);double v=h==(void*)9?123.75:h==(void*)10?0.0025:75.0;Item a[]={{"0 C:",0,0,{.dbl=v}},{"1 D:",2,0,{.dbl=10}},{"_Total",0,0,{.dbl=100}}};*count=3;memcpy(out,a,sizeof a);return 0;}
 if(h==(void*)7||h==(void*)8){CHECK(fmt==0x1400);Item a[]={ {"0 C:",0,0,{.large=(h==(void*)7?1024:256)*1024}}, {"1 D:",0,0,{.large=(h==(void*)7?512:128)*1024}}, {"_Total",0,0,{.large=999999}} };*count=3;memcpy(out,a,sizeof(a));return 0;}
 if(h==(void*)4){
  CHECK(fmt==0x1200); if(!gpu_ok)return 1;
  Item a[]={ {"pid_101_luid_0x0_0x1_phys_0_eng_0_engtype_3D",0,0,{.dbl=20.25}},
   {"pid_202_luid_0x0_0x1_phys_0_eng_0_engtype_3D",1,0,{.dbl=40.25}},
   {"pid_303_luid_0x0_0x2_phys_0_eng_0_engtype_3D",0,0,{.dbl=52}},
   {"pid_404_luid_0x0_0x1_phys_0_eng_1_engtype_Copy",0,0,{.dbl=18}},
   {"pid_405_luid_0x0_0x1_phys_0_eng_2_engtype_Compute_0",0,0,{.dbl=33}},
   {"pid_406_luid_0x0_0x1_phys_0_eng_3_engtype_VideoEncode",0,0,{.dbl=2}},
   {"pid_407_luid_0x0_0x1_phys_0_eng_4_engtype_VideoDecode",0,0,{.dbl=3}},
   {"pid_408_luid_0x0_0x1_phys_0_eng_5_engtype_VideoProcessing",0,0,{.dbl=4}},
   {"pid_505_luid_0x0_0x1_phys_0_eng_0_engtype_3D",2,0,{.dbl=99}},
   {"bad_name",0,0,{.dbl=100}}, {"pid_606_luid_0x0_0x3_phys_0_eng_0_engtype_3D",0,0,{.dbl=-1}} };
  *count=sizeof(a)/sizeof(a[0]);memcpy(out,a,sizeof(a));return 0;
 }
 if(h==(void*)12){CHECK(fmt==0x1400);if(!shared_ok)return 1;Item a[]={ {"luid_0x0_0x1_phys_0",0,0,{.large=128LL<<20}}, {"luid_0x0_0x2_phys_0",1,0,{.large=64LL<<20}} };*count=2;memcpy(out,a,sizeof a);return 0;}
 if(h==(void*)5){CHECK(fmt==0x1400);Item a[]={ {"luid_0x0_0x1_phys_0",0,0,{.large=2LL<<30}}, {"luid_0x0_0x2_phys_0",1,0,{.large=512LL<<20}}, {"invalid",2,0,{.large=9LL<<30}} };*count=3;memcpy(out,a,sizeof(a));return 0;}
 CHECK(h==(void*)6&&fmt==0x1400);Item a[]={ {"0,_Total",0,0,{.large=99}}, {"0,0",0,0,{.large=37}}, {"0,1",1,0,{.large=72}}, {"0,2",2,0,{.large=33}}, {"_Total",0,0,{.large=99}} };*count=5;memcpy(out,a,sizeof(a));return 0;
}
int MS GetSystemTimes(uint64_t *idle,uint64_t *kernel,uint64_t *user){*idle=400ULL*tick;*kernel=600ULL*tick;*user=400ULL*tick;return cpu_ok;}
int MS GlobalMemoryStatusEx(void *p){CHECK(*(uint32_t*)p==64);((uint32_t*)p)[1]=42;((uint64_t*)p)[1]=32ULL<<30;((uint64_t*)p)[2]=(bad_ram?33ULL:18ULL)<<30;return ram_ok;}
int MS GetIfTable2(Table **p){net_qpc_pending=1;*p=calloc(1,sizeof(Table)+(net_two?sizeof(Row):0));(*p)->n=net_two?2:1;Row *r=&(*p)->row;r->luid=123;r->alias[0]='E';r->alias[1]='T';r->alias[2]='H';if(unicode_meta){r->alias[0]=0x421;r->alias[1]=0x435;r->alias[2]=0x442;r->alias[3]=0x44c;}r->description[0]='N';r->description[1]='I';r->description[2]='C';r->flags=1;r->oper=net_up?1:2;r->type=6;r->in_octets=rx;r->out_octets=tx;r->speed_rx=1000000000ULL;r->speed_tx=100000000ULL;r->in[3]=7;r->out[3]=8;r->in[2]=9;r->out[2]=10;if(net_two){Row *s=r+1;*s=*r;s->luid=456;s->alias[0]='W';s->type=71;s->in_octets=rx*2;s->out_octets=tx*3;if(reverse_order){Row tmp=*r;*r=*s;*s=tmp;}}return 0;}
void MS FreeMibTable(void *p){net_qpc_pending=0;free(p);}
uint64_t MS GetTickCount64(void){return tick*1000ULL;}
static int self_fail_mock;
int MS GetProcessTimes(void*p,uint64_t*c,uint64_t*e,uint64_t*k,uint64_t*u){CHECK(p==(void*)-1);*c=*e=0;*k=60000ULL*tick;*u=30000ULL*tick;return !self_fail_mock;}
int MS K32GetProcessMemoryInfo(void*p,void*buf,unsigned n){CHECK(p==(void*)-1&&n==80&&*(uint32_t*)buf==80);if(self_fail_mock)return 0;uint64_t*q=buf;q[2]=7ULL<<20;q[9]=3ULL<<20;return 1;}
int MS GetCursorPos(void*p){return 0;}
static int screen_ok;
int MS ScreenToClient(void*w,int*p){if(!screen_ok)return 0;p[0]+=1920;return 1;}
extern int32_t self_cpu_bp,self_ws_mib,self_private_mib,instrument_records[128][8],inspect_x,inspect_y,disk_sensor_on;
extern void MS graph_stats(const int32_t*,int32_t*);
extern int32_t MS graph_pick(const int32_t*,unsigned,unsigned);
static void test_stats(void){int32_t a[120],v[4];for(int i=0;i<120;i++)a[i]=-1;graph_stats(a,v);CHECK(v[0]==-1&&v[1]==-1&&v[2]==-1&&v[3]==0);a[119]=2147483647;a[0]=0;a[1]=2147483647;graph_stats(a,v);CHECK(v[0]==0&&v[1]==1431655764&&v[2]==2147483647&&v[3]==3);CHECK(graph_pick(a,0,119)==2147483647&&graph_pick(a,1,119)==0&&graph_pick(a,2,119)==2147483647&&graph_pick(a,3,119)==-1&&graph_pick(a,120,0)==-1);puts("PASS: graph statistics, missing values, wide sum, ring inspector wrap");}
int MS GetSystemPowerStatus(uint8_t *p){p[0]=1;p[1]=has_battery?0:128;p[2]=80;return 1;}
extern uint32_t MS worker_main(void *), refresh_snapshot(void);
extern uint32_t pause_generation,published_generation,snapshot_ready,worker_generation,sample_count;
extern uint32_t render_snapshot[];
static int lock_held=0, lock_busy=0, waits=0, worker_qpc_mock,worker_qpc_calls;
static unsigned mutex_first,mutex_second,mutex_waits,mutex_releases,mutex_fail;
void MS AcquireSRWLockExclusive(void *lock){CHECK(!lock_held);lock_held=1;}
void MS ReleaseSRWLockExclusive(void *lock){CHECK(lock_held);lock_held=0;}
static void (*before_try_lock)(void);
uint8_t MS TryAcquireSRWLockExclusive(void *lock){if(lock_busy)return 0;if(before_try_lock){void (*fn)(void)=before_try_lock;before_try_lock=NULL;fn();}AcquireSRWLockExclusive(lock);return 1;}
void *MS CreateEventA(void *a,int m,int i,void *name){return (void*)7;}
void *MS CreateThread(void *a,uint64_t b,void *fn,void *arg,uint32_t flags,void *tid){return (void*)8;}
int MS CloseHandle(void *h){return 1;}
int MS SetEvent(void *h){return 1;}
void *MS CreateMutexA(void *sec,int own,const char*name){CHECK(!sec&&!own&&!strcmp(name,"Local\\ProcScope-Instance-7A32D28E"));return mutex_fail?NULL:(void*)19;}
int MS ReleaseMutex(void*h){CHECK(h==(void*)19);mutex_releases++;return 1;}
uint32_t MS WaitForSingleObject(void *h,uint32_t ms){
 if(h==(void*)19){mutex_waits++;CHECK(ms==0||ms==15000);return ms?mutex_second:mutex_first;}
 if(ms==0xffffffffU)return 0;
 CHECK(!lock_held&&ms==(worker_qpc_mock?750:1000));
 ++waits;
 if(waits==1){CHECK(snapshot_ready&&published_generation==0);CHECK(refresh_snapshot()==1);CHECK(refresh_snapshot()==0);pause_generation=1;}
 if(waits==2){CHECK(published_generation==0);CHECK(refresh_snapshot()==0);pause_generation=2;}
 if(waits==3){CHECK(published_generation==2);lock_busy=1;CHECK(refresh_snapshot()==0);lock_busy=0;CHECK(refresh_snapshot()==1);CHECK(render_snapshot[1]==sample_count);return 0;}
 ++tick;rx+=1024*1024;tx+=256*1024;return 258;
}
typedef struct {int32_t kind,a,b,seen;char key[96];int32_t hist[2][120];uint64_t rx,tx,ms;uint32_t seq,pad;char name[96];int32_t capacity,attempted;char reserved[4];uint32_t age;} Device;
_Static_assert(sizeof(Device)==1216,"registry ABI");
extern Device registry_records[128];extern uint32_t registry_count,registry_overflow;
extern Device *MS registry_get(int,const char*);
extern void MS registry_clear(void),registry_publish(void);
extern unsigned MS worker_delay(uint64_t,uint64_t,uint64_t);
extern int32_t disk_sensor_cache[128];
extern uint32_t published[];
extern Device published_registry_records[128];
static Device *find_dev(int kind,const char* key){for(unsigned i=0;i<registry_count;i++)if(registry_records[i].kind==kind&&!strcmp(registry_records[i].key,key))return &registry_records[i];CHECK(0);return NULL;}
/* DXGI vtable mocks; deliberately reversed enumeration vs PDH. */
typedef struct { void **vt; unsigned index; } Com;
static int dxgi_fail, dxgi_releases, storage_fail, disk_handles, mock_software;
static uint32_t MS mock_release(Com *p){++dxgi_releases;return 0;}
static void *adapter_vt[11];static Com adapters[2]={{adapter_vt,0},{adapter_vt,1}};
static int MS mock_enum(Com *p,uint32_t index,Com **out){if(index>=2)return (int)0x887A0002;*out=&adapters[index];return 0;}
static int MS mock_desc(Com *p,void *out){memset(out,0,312);const char *name=p->index?"Mock GPU A":"Mock GPU B";for(unsigned i=0;name[i];i++)((uint16_t*)out)[i]=name[i];if(unicode_meta){uint16_t u[]={0x7f51,0xd83d,0xde00,0};memcpy(out,u,sizeof u);}*(uint64_t*)((char*)out+272)=(p->index?8ULL:4ULL)<<30;*(uint64_t*)((char*)out+296)=p->index?1:2;*(uint32_t*)((char*)out+304)=(p->index&&mock_software)?2:0;return 0;}
static void *factory_vt[14];static Com factory={factory_vt,0};
int MS CreateDXGIFactory1(const void *iid,Com **out){CHECK(*(const uint32_t*)iid==0x770aae78);if(dxgi_fail)return -1;factory_vt[2]=mock_release;factory_vt[12]=mock_enum;adapter_vt[2]=mock_release;adapter_vt[10]=mock_desc;*out=&factory;return 0;}
int MS wsprintfA(char *out,const char *fmt,...){__builtin_ms_va_list ap;__builtin_ms_va_start(ap,fmt);char *q=out;for(;*fmt;fmt++){if(*fmt!='%'){*q++=*fmt;continue;}++fmt;if(*fmt=='%'){*q++='%';continue;}if(*fmt=='s'){q+=sprintf(q,"%s",__builtin_va_arg(ap,char*));continue;}CHECK(*fmt=='u');q+=sprintf(q,"%u",__builtin_va_arg(ap,unsigned));}*q=0;__builtin_ms_va_end(ap);return q-out;}
void *MS CreateFileA(const char *name,uint32_t access,uint32_t share,void *sec,uint32_t mode,uint32_t flags,void *templ){CHECK(!access&&share==3&&mode==3&&!flags);CHECK(strstr(name,"PhysicalDrive")!=NULL);++disk_handles;return storage_fail?(void*)-1:(void*)9;}
int MS DeviceIoControl(void *h,uint32_t code,void *in,uint32_t inlen,void *out,uint32_t outlen,uint32_t *returned,void *ov){CHECK(h==(void*)9&&code==0x2d1400&&inlen==12&&outlen==1024&&!ov);CHECK(!((uint32_t*)in)[1]);memset(out,0,1024);if(((uint32_t*)in)[0]==52){((uint32_t*)out)[1]=40;((uint16_t*)out)[6]=1;((uint16_t*)out)[13]=44;*returned=40;return 1;}CHECK(!((uint32_t*)in)[0]);((uint32_t*)out)[1]=64;((uint32_t*)out)[4]=36;strcpy((char*)out+36,"Mock NVMe");*returned=64;return 1;}
/* GDI mocks: run actual Explorer paint paths and validate geometry and strings.
   This tests calls and clipping bounds, not Windows rasterization. */
extern void MS render_explorer(void);
extern int MS explorer_key(int),explorer_click(int,int);
extern uint32_t explorer_category,winw,winh;
extern uintptr_t drawdc,font_small,font_medium,font_big;
static unsigned paint_rects,paint_texts,paint_lines,bitmap_allocs,dc_allocs,dc_frees,paint_blits;
static int fail_bitmap, hud_paint_test, fail_save_dc;
static unsigned hud_ops, hud_presented;
static void hud_check_draw(void *d){if(hud_paint_test){CHECK(d==(void*)72&&!hud_presented);++hud_ops;}}
static int headline_y=-1,interval_y=-1,cpu_label_y=-1;
static int capture_hud_text,capture_hud_bounds;
static int release_text_check;
static unsigned hud_pdh_seen,hud_nvml_seen,hud_nvml_missing_seen;
static unsigned compare_seen,compare_na_seen;
extern int32_t hud_logical_w,hud_logical_h;
static int capture_inspector_text;
static unsigned inspector_text_count;
static char inspector_text[16][128];
static unsigned inspector_matches(const char *value){unsigned n=0;for(unsigned i=0;i<inspector_text_count;i++)if(!strcmp(inspector_text[i],value))n++;return n;}
void *MS CreateFontA(int a,int b,int c,int d,int e,int f,int g,int h,int i,int j,int k,int l,int m,const char*n){return (void*)1;}
int MS DeleteObject(void *p){return 1;}
void *MS SelectObject(void *d,void *o){return (void*)1;}
uint32_t MS SetDCBrushColor(void *d,uint32_t c){return c;}
int MS PatBlt(void *d,int x,int y,int w,int h,uint32_t op){if(hud_paint_test||capture_hud_bounds)CHECK(x+w<=hud_logical_w&&y+h<=hud_logical_h);CHECK(x>=0&&y>=0&&w>=0&&h>=0&&x+w<=(int)winw&&y+h<=(int)winh);hud_check_draw(d);++paint_rects;return 1;}
uint32_t MS SetTextColor(void *d,uint32_t c){return c;}
int MS lstrlenA(const char *s){return strlen(s);}
/* Independent libc UTF conversion oracle for the mocked Win32 boundary. */
static int convert(const char *from,const char *to,const void *in,size_t bytes,void *out,size_t cap){iconv_t cv=iconv_open(to,from);CHECK(cv!=(iconv_t)-1);char *a=(char*)in,*b=out;size_t left=cap;size_t r=iconv(cv,&a,&bytes,&b,&left);iconv_close(cv);return r==(size_t)-1?0:(int)(cap-left);}
int MS WideCharToMultiByte(unsigned cp,unsigned flags,const uint16_t *in,int n,char *out,int cap,void *def,void *used){CHECK(cp==65001&&!flags&&n>0&&!def&&!used);return convert("UTF-16LE","UTF-8",in,n*2,out,cap);}
int MS MultiByteToWideChar(unsigned cp,unsigned flags,const char *in,int n,uint16_t *out,int cap){CHECK(cp==65001&&!flags&&n==-1);return convert("UTF-8","UTF-16LE",in,strlen(in)+1,out,cap*2)/2;}
static int record_text(void *d,int x,int y,const char*s,int n){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh&&n>=0&&n<128);CHECK((int)strlen(s)==n);if(release_text_check){CHECK(!strstr(s,"FG N/A"));CHECK(x+n*8<=(int)winw&&y+14<=(int)winh);}hud_check_draw(d);++paint_texts;if(!strcmp(s,"PDH ENGINE (SYSTEM) 14% / NVML #0 BELOW"))compare_seen++;if(!strcmp(s,"PDH ENGINE (SYSTEM) N/A / NVML #0 BELOW"))compare_na_seen++;if(capture_inspector_text){CHECK(inspector_text_count<16);strcpy(inspector_text[inspector_text_count++],s);}if(capture_hud_text){if(!strcmp(s,"60 FPS~"))headline_y=y;if(!strcmp(s,"1% 60"))interval_y=y;if(!strcmp(s,"CPU"))cpu_label_y=y;if(!strcmp(s,"GPUe 14%"))hud_pdh_seen++;if(!strcmp(s,"GPU0 33%"))hud_nvml_seen++;if(!strcmp(s,"GPU0 N/A"))hud_nvml_missing_seen++;}return 1;}
static char last_wide_text[1024];
int MS TextOutW(void *d,int x,int y,const uint16_t *s,int n){if(hud_paint_test||capture_hud_bounds)CHECK(x+n*8<=hud_logical_w&&y+14<=hud_logical_h);CHECK(n>=0&&n<=255);int len= n?convert("UTF-16LE","UTF-8",s,n*2,last_wide_text,sizeof(last_wide_text)-1):0;CHECK(!n||len>0);last_wide_text[len]=0;return record_text(d,x,y,last_wide_text,len);}
int MS GetTextExtentPoint32W(void *d,const uint16_t *s,int n,int *size){size[0]=0;size[1]=14;for(int i=0;i<n;i++){if(s[i]>=0xd800&&s[i]<=0xdbff){CHECK(i+1<n&&s[i+1]>=0xdc00&&s[i+1]<=0xdfff);i++;size[0]+=16;}else{CHECK(s[i]<0xdc00||s[i]>0xdfff);size[0]+=s[i]>=0x2e80?16:8;}}return 1;}

void *MS CreateCompatibleDC(void *d){++dc_allocs;return hud_paint_test?(void*)72:(void*)1;}
void *MS CreateCompatibleBitmap(void *d,int w,int h){CHECK(w>0&&h>0);++bitmap_allocs;return fail_bitmap?NULL:(void*)1;}
int MS SaveDC(void *d){return !fail_save_dc;}
void *MS GetStockObject(int n){return (void*)1;}
int MS SetBkMode(void *d,int m){return 1;}
int MS RestoreDC(void *d,int n){return 1;}
int MS BitBlt(void *d,int x,int y,int w,int h,void*s,int sx,int sy,uint32_t op){if(hud_paint_test){CHECK(d==(void*)71&&s==(void*)72&&x==0&&y==0&&sx==0&&sy==0&&w>0&&h>0&&op==0x00cc0020&&hud_ops>0&&!hud_presented);++hud_presented;}++paint_blits;return 1;}
int MS DeleteDC(void *d){++dc_frees;return 1;}
uint32_t MS SetDCPenColor(void *d,uint32_t c){return c;}
int MS MoveToEx(void *d,int x,int y,void *p){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh);return 1;}
int MS SetPixelV(void *d,int x,int y,uint32_t c){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh);return 1;}
int MS LineTo(void *d,int x,int y){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh);hud_check_draw(d);++paint_lines;return 1;}
void *MS CreatePen(int style,int w,uint32_t c){return (void*)1;}
extern int32_t nav_selected,nav_thread_id,nav_matrix_ids[64],nav_matrix_count,nav_matrix_top,nav_cellw,nav_cellh,nav_count,nav_pos;
extern int32_t nav_core_total,ui_dpi,nav_rows,nav_first;
int MS Polygon(void *d,const int *pts,int n){CHECK(n>=4&&n<=122);for(int i=0;i<n;i++){CHECK(pts[i*2]>=0&&pts[i*2]<(int)winw&&pts[i*2+1]>=0&&pts[i*2+1]<(int)winh);}return 1;}
static int mock_dpi=96;
int MS GetDpiForWindow(void *w){return mock_dpi;}
int MS SetMapMode(void *d,int m){return 1;}
int MS SetWindowExtEx(void *d,int x,int y,void *p){return 1;}
int MS SetViewportExtEx(void *d,int x,int y,void *p){return 1;}
extern void MS setup_ui_scale(void),hardware_gpu_total(void),hardware_vram_total(void);
extern int32_t physical_w,physical_h;
extern Device render_registry_records[128];extern uint32_t render_registry_count;
static void test_dense(void){
 Device backup[128];memcpy(backup,render_registry_records,sizeof backup);unsigned count=render_registry_count;
 memset(render_registry_records,0,sizeof backup);render_registry_count=64;
 for(int i=0;i<64;i++){Device*d=render_registry_records+i;d->kind=1;d->a=i;d->seen=1;snprintf(d->key,96,"0,%d",63-i);strcpy(d->name,d->key);for(int j=0;j<120;j++)d->hist[0][j]=i;}
 for(int n=16;n<=32;n+=16){render_registry_count=n;CHECK(explorer_key('1'));render_explorer();CHECK(nav_matrix_count==n&&nav_cellh>=50);}
 render_registry_count=64;CHECK(explorer_key('1'));render_explorer();CHECK(nav_matrix_count==64);for(int i=0;i<64;i++)CHECK(nav_matrix_ids[i]==63-i);
 CHECK(explorer_click(305,nav_matrix_top+3));CHECK(nav_thread_id==63);render_explorer();
 memcpy(render_registry_records,backup,sizeof backup);render_registry_count=count;CHECK(explorer_key('0'));
 for(int i=0;i<3;i++){mock_dpi=96+i*24;physical_w=1600;physical_h=1000;setup_ui_scale();CHECK(winw>=1020&&winh>=750&&ui_dpi<=mock_dpi);render_explorer();}
 mock_dpi=96;physical_w=900;physical_h=700;setup_ui_scale();CHECK(winw>=1020&&winh>=750);render_explorer();CHECK(explorer_key('0'));render_explorer();CHECK(explorer_click(900,120)&&nav_selected==-3);render_explorer();CHECK(explorer_key('0'));
 for(unsigned i=0;i<count;i++){Device*d=render_registry_records+i;if(d->kind==4){*(uint32_t*)d->reserved=2;}}
 render_explorer();CHECK(!explorer_key('4'));memcpy(render_registry_records,backup,sizeof backup);render_registry_count=count;
 puts("PASS: 64-thread numerical sort, dense layout, simulated DPI scaling, software GPU navigation exclusion");
}
static void test_explorer(void){
 winw=1020;winh=750;drawdc=font_small=font_medium=font_big=1;nav_core_total=3;
 CHECK(explorer_key('0')&&nav_selected==-1);render_explorer();CHECK(nav_count>=6);CHECK(explorer_click(350,120)&&nav_selected==-2);render_explorer();CHECK(explorer_key('0'));render_explorer();CHECK(explorer_click(900,120)&&nav_selected==-3);render_explorer();
 CHECK(explorer_key('1')&&nav_selected==-2);render_explorer();CHECK(nav_matrix_count==3);CHECK(explorer_click(305,nav_matrix_top+3));CHECK(nav_thread_id==nav_matrix_ids[0]);render_explorer();CHECK(explorer_click(305,nav_matrix_top+3)&&nav_thread_id==-1);
 for(int category=2;category<=4;category++){CHECK(explorer_key('0'+category));inspect_x=600;inspect_y=380;render_explorer();CHECK(nav_selected>=0&&explorer_category==category);}
 inspect_x=inspect_y=-1;winw=1800;winh=1000;CHECK(explorer_key('0'));inspect_x=1400;inspect_y=540;render_explorer();inspect_x=inspect_y=-1;for(int category=2;category<=4;category++){CHECK(explorer_key('0'+category));inspect_x=650;inspect_y=450;render_explorer();inspect_x=1350;render_explorer();}inspect_x=inspect_y=-1;winw=1020;winh=750;
 CHECK(explorer_click(25,126)&&nav_selected==-1);render_explorer();CHECK(explorer_click(25,210)&&nav_selected==-3);render_explorer();CHECK(explorer_key(0x22));render_explorer();CHECK(nav_pos<nav_count);CHECK(explorer_key(0x21));render_explorer();CHECK(explorer_key('0')&&nav_selected==-1);
 CHECK(explorer_key('S')&&nav_selected==-5);render_explorer();CHECK(explorer_key('H')&&nav_selected==-6);render_explorer();CHECK(explorer_key('0'));
 CHECK(explorer_click(30,winh-175)&&nav_selected==-5);CHECK(!explorer_click(30,winh-136));CHECK(explorer_click(30,winh-133)&&nav_selected==-6);CHECK(explorer_key('0'));
 Device saved[128];memcpy(saved,render_registry_records,sizeof saved);unsigned saved_n=render_registry_count;
 memset(render_registry_records,0,sizeof saved);render_registry_count=128;
 for(int i=0;i<128;i++){render_registry_records[i].kind=2;render_registry_records[i].a=0;render_registry_records[i].b=0;strcpy(render_registry_records[i].name,"Disk");}
 CHECK(explorer_key('0'));render_explorer();CHECK(nav_count>=133&&nav_first==0);
 CHECK(explorer_click(30,winh-133)&&nav_selected==-6&&nav_first==0);render_explorer();
 CHECK(explorer_key(0x26)&&nav_selected==-5&&nav_first==0);CHECK(explorer_key(0x26)&&nav_selected==127&&nav_first>0);
 render_explorer();CHECK(explorer_click(30,winh-175)&&nav_selected==-5);CHECK(explorer_click(30,winh-133)&&nav_selected==-6);
 memcpy(render_registry_records,saved,sizeof saved);render_registry_count=saved_n;CHECK(explorer_key('0'));
 puts("PASS: pinned bottom tools, click gaps, keyboard navigation and full registry scrolling");
 const int widths[]={1020,1021,1279,1280,1800,2400};
 for(unsigned j=0;j<sizeof widths/sizeof widths[0];j++){
  winw=widths[j];winh=750+(j*101);int half=(winw-332)/2, row=(winh-168)/3;
  CHECK(explorer_key('0'));render_explorer();
  CHECK(!explorer_click(310,96+3*row+24));
  CHECK(!explorer_click(300+half,110));CHECK(explorer_click(300+half+12,110)&&nav_selected==-3);
  CHECK(explorer_key('0'));CHECK(!explorer_click(310,96+row));
  CHECK(explorer_click(310,96+row+12));render_explorer();CHECK(explorer_category==4);
  CHECK(explorer_key('0'));CHECK(!explorer_click(300+half+14,96+2*row+12));
  CHECK(explorer_click(300+half+14,96+2*row+24));render_explorer();CHECK(explorer_category==3);
  CHECK(explorer_key('0'));CHECK(explorer_click(300+half+14,96+row+12));render_explorer();CHECK(explorer_category==2);
  release_text_check=1;
  CHECK(explorer_key('0'));render_explorer();CHECK(explorer_click(300+half+12,110)&&nav_selected==-3);render_explorer();
  const char pages[]={'0','1','2','3','4','S','H'};
  for(unsigned n=0;n<sizeof pages;n++){CHECK(explorer_key(pages[n]));render_explorer();}
  release_text_check=0;
 }
 winw=1020;winh=750;CHECK(explorer_key('0'));
 puts("PASS: RC overview click geometry and all eight page families across six sizes, mocked text extents");

 CHECK(paint_rects>100&&paint_texts>100);puts("PASS: unified shell, CPU matrix click, device navigation, minimum geometry, area polygons (GDI mocked)");
}
extern void MS paint_dashboard(void),free_frame_buffers(void),draw_inspection(void);
extern int MS inspect_mouse(int,int);
extern uint32_t frame_valid,inspect_region_count;
extern int32_t clientrect[4];
extern uintptr_t paintdc;
typedef struct {int32_t x,y,w,h,scale,unit; const int32_t *a,*b;const char *l1,*l2;uint32_t c1,c2;} InspectRegion;
extern InspectRegion inspect_regions[16];
static void test_hover_cache(void){
 free_frame_buffers();paintdc=1;clientrect[2]=1800;clientrect[3]=1000;mock_dpi=96;
 CHECK(explorer_key('0'));inspect_mouse(-1,-1);
 unsigned alloc0=bitmap_allocs;paint_dashboard();CHECK(frame_valid&&bitmap_allocs==alloc0+1&&inspect_region_count>=6);
 unsigned paired=0;for(unsigned i=0;i<inspect_region_count;i++)if(inspect_regions[i].b)paired++;
 CHECK(paired==2);
 InspectRegion r=inspect_regions[0];CHECK(r.a&&r.w>=260&&r.h>=66);
 unsigned lines=paint_lines;unsigned blits=paint_blits;
 CHECK(inspect_mouse(r.x+12,r.y+3));CHECK(inspect_x==r.x+12);paint_dashboard();
 CHECK(paint_lines==lines&&bitmap_allocs==alloc0+2&&paint_blits==blits+2);
 for(int i=13;i<100;i++){CHECK(inspect_mouse(r.x+i,r.y+5));CHECK(inspect_x==r.x+i);unsigned before=paint_rects;paint_dashboard();CHECK(paint_lines==lines&&bitmap_allocs==alloc0+2&&paint_rects>=before+3&&paint_rects<=before+4);}
 CHECK(!inspect_mouse(r.x+99,r.y+6));
 for(unsigned i=0;i<inspect_region_count;i++)if(inspect_regions[i].b){r=inspect_regions[i];CHECK(r.l1&&r.l2);CHECK(inspect_mouse(r.x+10,r.y+3));paint_dashboard();CHECK(paint_lines==lines);}
 CHECK(inspect_mouse(-1,-1)&&inspect_x==-1);paint_dashboard();CHECK(paint_lines==lines);
 unsigned rects=paint_rects;frame_valid=0;paint_dashboard();CHECK(paint_rects>rects+20&&bitmap_allocs==alloc0+2);
 clientrect[2]=1900;clientrect[3]=1050;paint_dashboard();CHECK(frame_valid&&bitmap_allocs==alloc0+3);
 free_frame_buffers();CHECK(!frame_valid);
 fail_bitmap=1;paint_dashboard();CHECK(!frame_valid);fail_bitmap=0;paint_dashboard();CHECK(frame_valid);
 // Fit-down DPI uses the same inverse scale as layout.
 clientrect[2]=2000;clientrect[3]=1200;mock_dpi=120;paint_dashboard();CHECK(ui_dpi==120);r=inspect_regions[0];
 CHECK(inspect_mouse((r.x+20)*120/96,(r.y+10)*120/96));CHECK(inspect_x>=r.x+19&&inspect_x<=r.x+20);paint_dashboard();
 free_frame_buffers();inspect_mouse(-1,-1);mock_dpi=96;
 CHECK(dc_allocs==dc_frees);puts("PASS: hover event hit-test, continuous x, dual channels, cached base across 88 pointer moves, resize/DPI, allocation failure and GDI buffer cleanup");
}
extern int32_t render_sensor_history[2][120];
extern int32_t render_values[];
static void test_sensor_inspector(void){
 int32_t backup[2][120];memcpy(backup,render_sensor_history,sizeof backup);
 int oldgpu=render_values[7];render_values[7]=14;unsigned before=compare_seen;
 for(int i=0;i<120;i++){render_sensor_history[0][i]=44;render_sensor_history[1][i]=41;}
 render_sensor_history[0][0]=47;render_sensor_history[1][0]=50;
 for(int width=1020;width<=1800;width+=780){
  free_frame_buffers();clientrect[2]=width;clientrect[3]=900;mock_dpi=96;paintdc=1;
  CHECK(explorer_key('0'));inspect_mouse(-1,-1);paint_dashboard();
  unsigned paired=0;for(unsigned i=0;i<inspect_region_count;i++)if(inspect_regions[i].b){paired++;InspectRegion r=inspect_regions[i];CHECK(r.unit==1);CHECK(inspect_mouse(r.x+12,r.y+3));paint_dashboard();}
  CHECK(paired==2);
  CHECK(explorer_key('S'));frame_valid=0;inspect_mouse(-1,-1);paint_dashboard();
  CHECK(inspect_region_count==2);
  for(int k=0;k<2;k++){
   InspectRegion r=inspect_regions[k];CHECK(r.unit==3+k&&r.a==render_sensor_history[k]&&!r.b);
   CHECK(r.scale==(k?50:100));CHECK(inspect_mouse(r.x+r.w-2,r.y+5));
   inspector_text_count=0;capture_inspector_text=1;paint_dashboard();capture_inspector_text=0;
   CHECK(inspector_text_count==7);
   CHECK(strstr(inspector_text[0],k?" W":" \302\260C")&&!strstr(inspector_text[0],"/s"));
   CHECK(inspector_matches(k?"41 W":"44 \302\260C")==2);
   CHECK(inspector_matches(k?"50 W":"47 \302\260C")==1);
   CHECK(inspector_matches("MIN")&&inspector_matches("AVG")&&inspector_matches("PEAK"));
  }
 }
 CHECK(compare_seen>before);render_values[7]=-1;unsigned before_na=compare_na_seen;frame_valid=0;inspect_mouse(-1,-1);paint_dashboard();CHECK(compare_na_seen>before_na);render_values[7]=oldgpu;
 for(int i=0;i<120;i++)render_sensor_history[0][i]=-1;
 frame_valid=0;inspect_mouse(-1,-1);paint_dashboard();InspectRegion r=inspect_regions[0];
 CHECK(inspect_mouse(r.x+12,r.y+4));inspector_text_count=0;capture_inspector_text=1;paint_dashboard();capture_inspector_text=0;
 CHECK(inspector_matches("N/A")==3&&strstr(inspector_text[0],"N/A"));
 memcpy(render_sensor_history,backup,sizeof backup);free_frame_buffers();inspect_mouse(-1,-1);CHECK(explorer_key('0'));
 CHECK(dc_allocs==dc_frees);puts("PASS: sensor hover units and statistics, paired-to-sensor navigation, missing samples, compact/wide layout");
}
static void step(void){++tick;rx+=1024*1024;tx+=256*1024;sample_all();}
/* Variable-length records, duplicate NUMA IDs, split L1 and multiple caches. */
extern void MS init_topology(void), sample_cpu_extra(void), sample_memory_extra(void);
extern int MS parse_topology(void*,uint32_t);
extern uint32_t topo_valid,topo_counts[9];
extern int32_t cpu_mhz,cpu_max_mhz,uptime_min,mem_extra[9];
static unsigned char topo_fixture[1024];
static unsigned topo_n;
static int topology_fail,frequency_fail,performance_fail;
static void record(unsigned kind,unsigned size,unsigned flags,unsigned cache_kib){
 CHECK(topo_n+size<=sizeof topo_fixture);unsigned char *p=topo_fixture+topo_n;memset(p,0,size);memcpy(p,&kind,4);memcpy(p+4,&size,4);memcpy(p+8,&flags,4);unsigned bytes=cache_kib*1024;memcpy(p+12,&bytes,4);topo_n+=size;
}
int MS GetLogicalProcessorInformationEx(unsigned kind,void*buf,unsigned*size){CHECK(kind==65535);if(!buf){*size=topo_n;return 0;}CHECK(*size>=topo_n);if(topology_fail)return 0;memcpy(buf,topo_fixture,topo_n);*size=topo_n;return 1;}
int MS CallNtPowerInformation(unsigned kind,void*input,unsigned inlen,void*output,unsigned len){CHECK(kind==11&&!input&&!inlen&&len==nav_core_total*24);if(frequency_fail)return -1;uint32_t*p=output;for(unsigned i=0;i<len/24;i++){p[6*i]=i;p[6*i+1]=4000;p[6*i+2]=2000+i*100;}return 0;}
int MS K32GetPerformanceInfo(void*output,unsigned len){CHECK(len==104&&*(uint32_t*)output==104);if(performance_fail)return 0;uint64_t*p=output;memset(p,0,len);p[1]=4096;p[2]=8192;p[3]=6144;p[6]=1024;p[8]=512;p[9]=256;p[10]=4096;uint32_t*q=output;q[22]=777;q[23]=88;q[24]=999;return 1;}
static void test_topology(void){
 topo_n=0;record(0,48,0,0);record(0,48,1,0);record(1,48,7,0);record(6,48,7,0);record(1,48,12,0);record(2,56,1,32);record(2,56,1,32);record(2,56,2,512);record(2,56,3,32768);record(3,48,0,0);record(4,80,65536,0);record(5,48,0,0);
 nav_core_total=3;init_topology();CHECK(topo_valid==1);CHECK(topo_counts[0]==2&&topo_counts[1]==1&&topo_counts[2]==1&&topo_counts[3]==2&&topo_counts[4]==1&&topo_counts[5]==1&&topo_counts[6]==64&&topo_counts[7]==512&&topo_counts[8]==32768);
 topo_fixture[48+8]=0;init_topology();CHECK(topo_valid&&topo_counts[1]==0);topo_fixture[48+8]=1;init_topology();CHECK(topo_counts[1]==1);
 sample_cpu_extra();CHECK(cpu_mhz==2100&&cpu_max_mhz==4000);frequency_fail=1;sample_cpu_extra();CHECK(cpu_mhz==-1&&cpu_max_mhz==-1);frequency_fail=0;
 topo_counts[4]=2;sample_cpu_extra();CHECK(cpu_mhz==-1);topo_counts[4]=1;
 CHECK(!parse_topology(topo_fixture,topo_n-1)&&!topo_valid);CHECK(!parse_topology(topo_fixture,7));topology_fail=1;init_topology();CHECK(!topo_valid);topology_fail=0;init_topology();CHECK(topo_valid);
 sample_memory_extra();CHECK(mem_extra[0]==16&&mem_extra[1]==32&&mem_extra[2]==4&&mem_extra[3]==2&&mem_extra[4]==1&&mem_extra[5]==88&&mem_extra[6]==999&&mem_extra[7]==777&&mem_extra[8]==24);performance_fail=1;sample_memory_extra();for(int i=0;i<9;i++)CHECK(mem_extra[i]==-1);performance_fail=0;
 puts("PASS: topology record bounds, SMT, unique NUMA, aggregate caches, group guard, reported clock and performance information");
}
static void test_new_sensors(void);
static void test_background(void);
static void test_frames(void);
static void test_elevation(void);
static void test_hardening(void);
static void test_unicode_dpi(void);
static void test_mouse_coordinates(void);
static void test_app_state(void);
int main(void){
 test_mouse_coordinates();
 test_app_state();
 test_unicode_dpi();
 test_topology();test_stats();test_new_sensors();test_background();test_frames();test_elevation();test_hardening();
 init_telemetry(); CHECK(history[0][119]==-1); step();
 CHECK(values[0]==-1&&values[1]==42&&values[2]==-1&&values[4]==-1&&values[6]==80&&values[7]==-1);
 step(); CHECK(values[0]==60&&values[1]==42&&values[2]==2048&&values[3]==512&&values[4]==1024&&values[5]==256&&values[6]==80);
 CHECK(values[7]==61&&values[8]==2560&&core_count==3);
 CHECK(registry_count==8);Device *gpu=find_dev(4,"luid_0x0_0x1_phys_0"),*gpu2=find_dev(4,"luid_0x0_0x2_phys_0"),*disk=find_dev(2,"0 C:"),*net=find_dev(3,"000000000000007B"),*core=find_dev(1,"0,0");
 CHECK(self_cpu_bp==30&&self_ws_mib==7&&self_private_mib==3);
 CHECK(instrument_records[disk-registry_records][0]==123&&instrument_records[disk-registry_records][1]==2500&&instrument_records[disk-registry_records][2]==25);
 CHECK(instrument_records[net-registry_records][0]==1000&&instrument_records[net-registry_records][1]==100&&instrument_records[net-registry_records][4]==7&&instrument_records[net-registry_records][5]==8&&instrument_records[net-registry_records][6]==9&&instrument_records[net-registry_records][7]==10);
 self_fail_mock=1;
 CHECK(instrument_records[gpu-registry_records][0]==61&&instrument_records[gpu-registry_records][2]==18&&instrument_records[gpu-registry_records][1]==33&&instrument_records[gpu-registry_records][3]==2&&instrument_records[gpu-registry_records][4]==3&&instrument_records[gpu-registry_records][5]==4&&instrument_records[gpu2-registry_records][1]==-1);
 CHECK(gpu->a==61&&gpu->b==2048&&gpu2->a==52&&gpu2->b==512);CHECK(instrument_records[gpu-registry_records][6]==128&&instrument_records[gpu2-registry_records][6]==64);
 CHECK(gpu->capacity==8192&&gpu2->capacity==4096&&!strcmp(gpu->name,"Mock GPU A")&&!strcmp(gpu2->name,"Mock GPU B")&&dxgi_releases==3);
 CHECK(!strcmp(disk->name,"0 C: / Mock NVMe")&&disk_handles==2);
 CHECK(disk->a==1024&&disk->b==256&&disk->hist[0][0]==-1&&disk->hist[0][1]==1024);
 CHECK(net->a==1024&&net->b==256&&!strcmp(net->name,"ETH / NIC"));CHECK(core->a==37&&core->hist[0][1]==37);
 CHECK(ram_total_mib==32768&&ram_used_mib==14336&&ac_state==1);
 CHECK(history[0][0]==-1&&history[0][1]==60&&next_slot==2);
 cpu_ok=pdh_ok=ram_ok=net_up=has_battery=0; step(); for(int i=0;i<9;i++)CHECK(values[i]==-1);CHECK(self_cpu_bp==-1&&self_ws_mib==-1&&self_private_mib==-1);CHECK(instrument_records[disk-registry_records][0]==-1&&instrument_records[net-registry_records][0]==-1);self_fail_mock=0;
 CHECK(gpu->a==-1&&gpu->b==-1&&gpu->seen==0&&net->a==-1&&net->hist[0][2]==-1);
 cpu_ok=pdh_ok=ram_ok=net_up=has_battery=1; step(); CHECK(values[0]==-1&&values[2]==-1&&values[4]==-1);
 step(); CHECK(values[0]==60&&values[2]==2048&&values[4]==1024);
 rx=tx=0;step();CHECK(values[4]==-1&&values[5]==-1);step();CHECK(values[4]==1024);
 for(int i=0;i<130;i++)step(); CHECK(disk_handles==2); CHECK(next_slot==137%120); CHECK(history[0][(next_slot+119)%120]==60);
 gpu_ok=0;step();CHECK(values[7]==-1&&values[8]==2560);gpu_ok=1;array_overflow=1;step();CHECK(values[7]==-1&&values[8]==-1&&core_count==0&&values[2]==2048);array_overflow=0;step();CHECK(values[7]==61&&values[8]==2560);
 array_overflow=2;step();CHECK(heap_allocs==1&&values[7]==61&&values[8]==2560&&core_count==3);
 array_overflow=3;step();CHECK(heap_allocs==1&&values[7]==-1);
 array_overflow=4;heap_fail=1;step();CHECK(heap_allocs==1&&values[7]==-1);heap_fail=0;step();CHECK(heap_allocs==2&&heap_frees==1&&values[7]==-1);
 array_overflow=0;step();CHECK(values[7]==61&&values[8]==2560);
 net_qpc_offset=250000;step();CHECK(values[4]==819&&values[5]==204&&net->a==819&&net->b==204);net_qpc_offset=0;step();CHECK(values[4]==1365&&net->a==1365);
 net_qpc_fail=1;step();CHECK(values[4]==-1&&net->a==-1);net_qpc_fail=0;step();CHECK(values[4]==-1&&net->a==-1);step();CHECK(values[4]==1024&&net->a==1024);
 puts("PASS: bounded PDH growth, retry cap/allocation failure/recovery, shared QPC network timing and clock failure gaps");
 shared_ok=0;bad_ram=1;step();CHECK(instrument_records[gpu-registry_records][6]==-1&&values[8]==2560&&values[1]==-1&&ram_used_mib==-1&&ram_total_mib==0);shared_ok=1;bad_ram=0;step();CHECK(instrument_records[gpu-registry_records][6]==128&&values[1]==42);puts("PASS: shared GPU usage isolated from dedicated usage; invalid RAM rejected and recovery");
 shutdown_telemetry();CHECK(heap_allocs==heap_frees);puts("PASS: ABI offsets, CPU deltas, RAM, PDH rates, network rates/reset, battery, GPU grouping and status, VRAM, core filtering, memory amounts, overflow, failure/recovery, ring wrap");
 CHECK(worker_delay(0,250000,1000000)==750);
 CHECK(worker_delay(10,11,1000000)==1000&&worker_delay(0,999999,1000000)==1);
 CHECK(worker_delay(0,1000000,1000000)==1000&&worker_delay(0,2000000,1000000)==1000);
 CHECK(worker_delay(100,99,1000000)==1000&&worker_delay(100,100,1000000)==1000&&worker_delay(0,100,0)==1000);
 CHECK(worker_delay(0,1,UINT64_C(0x7fffffffffffffff))==1000);
 next_slot=0;sample_count=0;pause_generation=0;worker_generation=0;worker_qpc_mock=1;CHECK(worker_main(NULL)==0);worker_qpc_mock=0;CHECK(worker_qpc_calls==6);CHECK(waits==3&&sample_count==3&&next_slot==3);CHECK(history[0][1]==-1&&history[0][2]==-1);CHECK(!lock_held);test_explorer();test_dense();test_hover_cache();test_sensor_inspector();CHECK(find_dev(4,"luid_0x0_0x1_phys_0")==gpu);CHECK(registry_get(4,"luid_0x0_0x1_phys_0")==gpu);
 init_telemetry();net_two=1;step();Device *wifi=find_dev(3,"00000000000001C8");CHECK(wifi->a==-1);reverse_order=1;step();CHECK(wifi->a==2048&&wifi->b==768&&net->a==1024&&net->b==256);net_two=0;step();CHECK(wifi->seen==0&&wifi->a==-1&&net->a==1024);shutdown_telemetry();
 puts("PASS: self overhead, disk IOPS/latency/active time, network link/totals/errors and missing data");
 puts("PASS: multiple network devices, reorder, removal and independent baselines; DXGI reversed enumeration, numeric LUID join, disk metadata");
 mock_software=1;unicode_meta=1;init_telemetry();sample_count=0;step();step();CHECK(!strcmp(gpu->name,"网😀")&&!strcmp(net->name,"Сеть / NIC"));CHECK((*(uint32_t*)gpu->reserved&2)&&values[8]==512&&values[7]==52);
 disk_sensor_on=1;step();CHECK(instrument_records[disk-registry_records][3]==44);int temp_handles=disk_handles;step();CHECK(disk_handles==temp_handles&&instrument_records[disk-registry_records][3]==44);disk_sensor_on=0;step();CHECK(instrument_records[disk-registry_records][3]==-1);puts("PASS: opt-in disk sensor sampling, cached sample and disable");shutdown_telemetry();puts("PASS: DXGI software flag propagated and excluded from aggregates");
 for(unsigned i=registry_count;i<128;i++){char k[32];snprintf(k,sizeof k,"test-%u",i);CHECK(registry_get(2,k)!=NULL);}CHECK(registry_count==128);CHECK(!registry_get(2,"overflow")&&registry_overflow==1);CHECK(registry_get(2,"0 C:")==disk);puts("PASS: stable device registry, per-device rates, adapter grouping, independent histories, missing gaps, capacity bounds");puts("PASS: worker control flow, publication, pause/resume gap, snapshot generation, non-blocking UI refresh (mocked wait/lock)");
 puts("PASS: QPC worker wait budget, fractional milliseconds, invalid clocks, overruns and actual mocked 750ms wait");
 // Full registry: retain devices until 120 absent publications. CPU slots never recycled.
 Device *old=&registry_records[127]; CHECK(old->kind==2);char oldkey[96];memcpy(oldkey,old->key,96);
 unsigned oldhist=(next_slot+119)%120;old->hist[0][oldhist]=42;old->hist[1][oldhist]=99;old->rx=123;old->tx=456;old->ms=789;old->capacity=9;old->attempted=1;
 for(unsigned n=0;n<119;n++){registry_clear();for(unsigned j=0;j<127;j++)registry_records[j].seen=1;registry_publish();next_slot=(next_slot+1)%120;}
 CHECK(old->age==119&&!registry_get(3,"replacement")&&registry_overflow==1);
 // The device returning before expiry keeps its identity/history and resets age.
 CHECK(registry_get(2,oldkey)==old&&old->age==0&&old->hist[0][oldhist]==42);
 for(unsigned n=0;n<120;n++){registry_clear();for(unsigned j=0;j<127;j++)registry_records[j].seen=1;registry_publish();next_slot=(next_slot+1)%120;}
 CHECK(old->age==120&&!registry_overflow);for(unsigned j=0;j<120;j++)CHECK(old->hist[0][j]==-1&&old->hist[1][j]==-1);disk_sensor_cache[127]=88;instrument_records[127][3]=88;
 // Simulate previous UI snapshot and a later recycled slot.
 memcpy(render_registry_records,registry_records,sizeof registry_records);memcpy(published_registry_records,registry_records,sizeof registry_records);
 nav_selected=127;published_generation=pause_generation;snapshot_ready=1;published[1]=render_snapshot[1]+1;
 CHECK(refresh_snapshot()==1&&nav_selected==127);
 Device *replacement=registry_get(3,"replacement");CHECK(replacement==old&&registry_count==128&&!registry_overflow);
 CHECK(replacement->kind==3&&replacement->age==0&&replacement->seen==1&&replacement->a==-1&&replacement->b==-1);
 CHECK(!strcmp(replacement->key,"replacement")&&!strcmp(replacement->name,"replacement")&&!replacement->rx&&!replacement->tx&&!replacement->ms&&!replacement->capacity&&!replacement->attempted);
 for(unsigned j=0;j<120;j++)CHECK(replacement->hist[0][j]==-1&&replacement->hist[1][j]==-1);
 CHECK(disk_sensor_cache[127]==-1);for(unsigned j=0;j<8;j++)CHECK(instrument_records[127][j]==-1);
 memcpy(published_registry_records,registry_records,sizeof registry_records);published[1]=render_snapshot[1]+1;
 CHECK(refresh_snapshot()==1&&nav_selected==-1);
 // Same kind, different key also invalidates selection.
 nav_selected=127;strcpy(published_registry_records[127].key,"other network");published[1]=render_snapshot[1]+1;
 CHECK(refresh_snapshot()==1&&nav_selected==-1);
 registry_clear();for(unsigned j=0;j<128;j++){registry_records[j].age=120;registry_records[j].seen=1;}core->seen=0;
 CHECK(!registry_get(3,"cannot replace CPU")&&registry_overflow==1&&core->kind==1);
 puts("PASS: expired registry slot reuse, protected CPU/current devices, complete history/baseline/cache reset, selected identity guard");return 0;
}
/* Optional vendor DLL: deterministic MS ABI callbacks. */
extern void MS init_sensors(void),shutdown_sensors(void),sample_sensors(void);
extern int32_t sensor_values[8],sensor_history[2][120];
extern void MS publish_sample(void);
extern int MS parse_disk_temperature(void*,unsigned),query_disk_temperature(const char*);
static int nvml_present,nvml_init_fail,nvml_temp_fail,nvml_missing_fan,nvml_bad_metrics,nvml_missing_metrics,nvml_shutdowns,nvml_frees;
static int MS nv_init(void){return nvml_init_fail;}
static int MS nv_shutdown(void){++nvml_shutdowns;return 0;}
static int MS nv_count(unsigned *n){*n=1;return 0;}
static int MS nv_handle(unsigned i,void **h){CHECK(!i);*h=(void*)123;return 0;}
static int MS nv_temp(void*h,unsigned sensor,unsigned*v){CHECK(h==(void*)123&&!sensor);*v=69;return nvml_temp_fail;}
static int MS nv_power(void*h,unsigned*v){CHECK(h==(void*)123);*v=315000;return 0;}
static int MS nv_clock(void*h,unsigned type,unsigned*v){CHECK(h==(void*)123&&(type==0||type==2));*v=type?9751:1815;return 0;}
static int MS nv_fan(void*h,unsigned*v){CHECK(h==(void*)123);*v=52;return 0;}
static int MS nv_util(void*h,unsigned*v){CHECK(h==(void*)123);v[0]=nvml_bad_metrics?101:57;v[1]=42;return 0;}
static int MS nv_mem(void*h,uint64_t*v){CHECK(h==(void*)123);v[0]=24ULL<<30;v[1]=22ULL<<30;v[2]=(nvml_bad_metrics?25ULL:2ULL)<<30;return 0;}
void *MS LoadLibraryExA(const char*n,void*h,unsigned flags){CHECK(!strcmp(n,"nvml.dll")&&!h&&flags==0x800);return nvml_present?(void*)1234:0;}
void *MS GetProcAddress(void*h,const char*n){CHECK(h==(void*)1234);if(!strcmp(n,"nvmlInit_v2"))return nv_init;if(!strcmp(n,"nvmlShutdown"))return nv_shutdown;if(!strcmp(n,"nvmlDeviceGetCount_v2"))return nv_count;if(!strcmp(n,"nvmlDeviceGetHandleByIndex_v2"))return nv_handle;if(!strcmp(n,"nvmlDeviceGetTemperature"))return nv_temp;if(!strcmp(n,"nvmlDeviceGetPowerUsage"))return nv_power;if(!strcmp(n,"nvmlDeviceGetClockInfo"))return nv_clock;if(!strcmp(n,"nvmlDeviceGetFanSpeed"))return nvml_missing_fan?0:nv_fan;if(!strcmp(n,"nvmlDeviceGetUtilizationRates"))return nvml_missing_metrics?0:nv_util;if(!strcmp(n,"nvmlDeviceGetMemoryInfo"))return nvml_missing_metrics?0:nv_mem;return 0;}
int MS FreeLibrary(void*h){CHECK(h==(void*)1234);++nvml_frees;return 1;}
static void test_new_sensors(void){
 init_sensors();sample_sensors();for(int i=0;i<8;i++)CHECK(sensor_values[i]==-1);shutdown_sensors();
 nvml_present=1;nvml_init_fail=1;init_sensors();sample_sensors();CHECK(sensor_values[0]==-1&&nvml_frees==1);nvml_init_fail=0;
 nvml_missing_fan=1;init_sensors();sample_sensors();CHECK(sensor_values[0]==1&&sensor_values[1]==69&&sensor_values[2]==315000&&sensor_values[3]==1815&&sensor_values[4]==9751&&sensor_values[5]==-1&&sensor_values[6]==57&&sensor_values[7]==2048);nvml_bad_metrics=1;sample_sensors();CHECK(sensor_values[6]==-1&&sensor_values[7]==-1&&sensor_values[1]==69);nvml_bad_metrics=0;
 nvml_temp_fail=1;sample_sensors();CHECK(sensor_values[1]==-1&&sensor_values[2]==315000);unsigned saved_slot=next_slot,saved_count=sample_count;publish_sample();CHECK(sensor_history[0][saved_slot]==-1&&sensor_history[1][saved_slot]==315);next_slot=saved_slot;sample_count=saved_count;shutdown_sensors();CHECK(nvml_shutdowns==1&&nvml_frees==2);nvml_missing_metrics=1;init_sensors();sample_sensors();CHECK(sensor_values[6]==-1&&sensor_values[7]==-1&&sensor_values[2]==315000);shutdown_sensors();nvml_missing_metrics=0;nvml_present=0;puts("PASS: independent NVML utilization/framebuffer, missing functions and invalid values");
 unsigned char b[64]={0};*(uint32_t*)(b+4)=56;*(uint16_t*)(b+12)=2;*(uint16_t*)(b+24)=1;*(int16_t*)(b+26)=70;*(uint16_t*)(b+40)=0;*(int16_t*)(b+42)=42;
 CHECK(parse_disk_temperature(b,56)==42);CHECK(parse_disk_temperature(b,39)==-1);CHECK(parse_disk_temperature(b,55)==-1);*(int16_t*)(b+42)=-32768;CHECK(parse_disk_temperature(b,56)==-1);*(int16_t*)(b+42)=151;CHECK(parse_disk_temperature(b,56)==-1);*(uint16_t*)(b+12)=99;CHECK(parse_disk_temperature(b,56)==-1);CHECK(query_disk_temperature("_Total")==-1);CHECK(query_disk_temperature("0oops")==-1);CHECK(query_disk_temperature("0 C:")==44);disk_handles=0;
 puts("PASS: optional NVML load/init/partial failure/shutdown; bounded disk temperature descriptor parser");
}
/* Window lifecycle and HUD layout with mock Win32. No claims about compositor behavior. */
extern void MS init_background(void),cleanup_background(void),toggle_background(void),toggle_hud(void),hud_cycle_preset(void),hud_cycle_alpha(void),hud_cycle_corner(void),hud_draw(void);
extern int32_t hud_visible,hud_preset,hud_alpha,hud_corner,hotkey_mask,tray_ready;
extern uintptr_t hud_window,window,hud_backdc[3];
extern int32_t hud_buffer_w,hud_buffer_h;
extern intptr_t MS hud_proc(void*,unsigned,uintptr_t,uintptr_t);
static void paint_test_hud(int present){hud_ops=hud_presented=0;hud_paint_test=1;CHECK(hud_proc((void*)22,15,0,0)==0);hud_paint_test=0;CHECK(hud_presented==(unsigned)present);if(!present)CHECK(!hud_ops);}
static int tray_fail,main_visible=1,hud_mock_visible,hotkeys,unregistered,tray_adds,tray_deletes,overlay_destroyed,overlay_h,overlay_x,overlay_y,alpha_flags,alpha_value;
static int main_iconic,main_show_cmd;
uint32_t MS RegisterWindowMessageA(const char*n){CHECK(!strcmp(n,"TaskbarCreated"));return 0xc101;}
void* MS LoadIconA(void*h,uintptr_t i){CHECK(i==101||(!h&&i==32512));return (void*)2;}
int MS Shell_NotifyIconA(unsigned msg,void*data){unsigned char*p=data;CHECK(*(uint32_t*)p==528);if(!msg){++tray_adds;CHECK(*(uint32_t*)(p+16)==1&&*(uint32_t*)(p+24)==0x8001);CHECK(!strcmp((char*)p+40,"ProcScope"));return !tray_fail;}CHECK(msg==2);++tray_deletes;return 1;}
int MS RegisterHotKey(void*w,int id,unsigned mod,unsigned key){CHECK(w==(void*)11&&((id>=1&&id<=5)||id==7)&&mod==0x4006);++hotkeys;return id!=3;}
int MS UnregisterHotKey(void*w,int id){CHECK(w==(void*)11&&((id>=1&&id<=5)||id==7));++unregistered;return 1;}
int MS IsWindowVisible(void*w){return w==(void*)11?main_visible:hud_mock_visible;}
int MS IsIconic(void*w){CHECK(w==(void*)11);return main_iconic;}
int MS ShowWindow(void*w,int cmd){if(w==(void*)11){main_show_cmd=cmd;main_visible=!!cmd;}else{CHECK(w==(void*)22&&(cmd==0||cmd==4));hud_mock_visible=!!cmd;}return 1;}
int MS SetForegroundWindow(void*w){CHECK(w==(void*)11);return 1;}
static uintptr_t mock_foreground=99;
void* MS GetForegroundWindow(void){return (void*)mock_foreground;}
void* MS MonitorFromWindow(void*w,unsigned flags){CHECK((w==(void*)99&&flags==1)||(w==(void*)11&&flags==2));return (void*)3;}
int MS GetMonitorInfoA(void*m,int*p){CHECK(m==(void*)3&&p[0]==40);p[1]=p[5]=-1920;p[2]=p[6]=0;p[3]=p[7]=0;p[4]=1080;p[8]=1040;return 1;}
unsigned short MS RegisterClassExA(void*p){CHECK(*(unsigned*)p==80);return 1;}
void* MS CreateWindowExA(unsigned ex,const char*c,const char*t,unsigned style,int x,int y,int w,int h,void*parent,void*menu,void*instance,void*param){CHECK(ex==0x080800a8&&style==0x80000000&&!parent&&!menu&&!param);return (void*)22;}
int MS SetWindowPos(void*w,void*after,int x,int y,int width,int height,unsigned flags){if(w==(void*)11){CHECK(!after&&flags==20);CHECK(width>0&&width<=1920&&height>0&&height<=1040);CHECK(x>=-1920&&x+width<=0&&y>=0&&y+height<=1040);return 1;}CHECK(w==(void*)22&&after==(void*)-1&&width>=132&&width<=528&&flags==16);overlay_x=x;overlay_y=y;overlay_h=height;return 1;}
int MS SetLayeredWindowAttributes(void*w,unsigned c,unsigned a,unsigned flags){CHECK(w==(void*)22);alpha_flags=flags;alpha_value=a;return 1;}
int MS InvalidateRect(void*w,void*r,int erase){CHECK((w==(void*)11||w==(void*)22)&&!r&&!erase);return 1;}
static unsigned main_destroyed;
int MS DestroyWindow(void*w){if(w==(void*)22)++overlay_destroyed;else if(w==(void*)11)++main_destroyed;return 1;}
void* MS CreatePopupMenu(void){return (void*)4;}
int MS AppendMenuA(void*m,unsigned f,uintptr_t i,const char*n){return 1;}
unsigned MS TrackPopupMenu(void*m,unsigned f,int x,int y,int r,void*w,void*p){return 0;}
int MS DestroyMenu(void*m){return 1;}
static int find_mock,post_mock=1;
void* MS FindWindowA(const char*c,const char*t){CHECK(!strcmp(c,"ProcScopeNative")&&!t);return find_mock?(void*)11:NULL;}
int MS PostMessageA(void*w,unsigned m,uintptr_t wp,uintptr_t lp){if(m==0x8002){CHECK(w==(void*)11&&!wp&&!lp);return post_mock;}return 1;}
void* MS BeginPaint(void*w,void*p){return hud_paint_test?(void*)71:(void*)1;}
int MS EndPaint(void*w,void*p){return 1;}
intptr_t MS DefWindowProcA(void*w,unsigned m,uintptr_t wp,uintptr_t lp){return 0;}
extern int32_t hud_mask,hud_scale,hud_monitor_index,hud_offset_x,hud_offset_y,close_to_tray,studio_status;
extern uint32_t profile[10];
extern int MS profile_validate(void*),studio_click(int,int);
extern void MS profile_load(void),profile_save(void),render_studio(void);
static unsigned stored[10],stored_v1[10]; static int has_profile,has_v1,save_fail;
static int32_t app_stored[8],mock_wp[11]={44,0,1,0,0,0,0,-1800,30,-800,800};
static unsigned app_writes; static int app_has,app_fail,app_short,wp_get_fail,wp_set_fail,wp_set_calls;
int MS GetWindowPlacement(void*w,int32_t*p){CHECK(w==(void*)11&&p[0]==44);if(wp_get_fail)return 0;memcpy(p,mock_wp,44);return 1;}
int MS SetWindowPlacement(void*w,int32_t*p){CHECK(w==(void*)11&&p[0]==44&&p[1]==0&&(p[2]==1||p[2]==3));++wp_set_calls;if(wp_set_fail)return 0;memcpy(mock_wp,p,44);return 1;}
int MS RegGetValueA(uintptr_t key,const char *sub,const char *name,unsigned flags,void *type,void *data,unsigned *size){CHECK(key==0xffffffff80000001ULL&&!strcmp(sub,"Software\\ProcScope")&&flags==8);if(!strcmp(name,"AppStateV1")){CHECK(*size==32);if(!app_has)return 2;memcpy(data,app_stored,32);if(app_short)*size=28;return 0;}CHECK(*size==40);if(!strcmp(name,"OverlayProfileV1")){if(!has_v1)return 2;memcpy(data,stored_v1,40);return 0;}CHECK(!strcmp(name,"OverlayProfileV2"));if(!has_profile)return 2;memcpy(data,stored,40);return 0;}
static unsigned profile_writes;
int MS RegSetKeyValueA(uintptr_t key,const char *sub,const char *name,unsigned type,void *data,unsigned size){CHECK(key==0xffffffff80000001ULL&&!strcmp(sub,"Software\\ProcScope")&&type==3);if(!strcmp(name,"AppStateV1")){CHECK(size==32);++app_writes;if(app_fail)return 5;memcpy(app_stored,data,32);app_has=1;return 0;}CHECK(!strcmp(name,"OverlayProfileV2")&&size==40);++profile_writes;if(save_fail)return 5;memcpy(stored,data,40);has_profile=1;return 0;}
typedef int (MS *monitor_cb)(void*,void*,void*,void*);
int MS EnumDisplayMonitors(void*d,void*r,monitor_cb cb,void*p){CHECK(!d&&!r&&!p);CHECK(cb((void*)3,NULL,NULL,NULL));return 1;}
extern int32_t studio_map_x,studio_map_y,studio_map_w,studio_map_h,studio_dragging,studio_gpu_y,studio_pin_y;
extern void MS studio_map_geometry(void);
extern void MS studio_drag(int,int);
extern void MS profile_autosave(void),profile_mark_clean(void);
static void test_background(void){
 window=11;winw=1020;winh=750;tray_fail=1;init_background();CHECK(!tray_ready&&hotkeys==6&&hotkey_mask==59);toggle_background();CHECK(main_visible);cleanup_background();
 tray_fail=0;init_background();CHECK(tray_ready);toggle_background();CHECK(!main_visible);toggle_background();CHECK(main_visible&&main_show_cmd==5);
 /* Showing a non-iconic window preserves maximization; only minimized windows restore. */
 main_iconic=1;toggle_background();toggle_background();CHECK(main_visible&&main_show_cmd==9);main_iconic=0;
 puts("PASS: dashboard show preserves non-iconic/maximized placement and restores minimized windows");
 toggle_hud();CHECK(hud_visible&&hud_mock_visible&&overlay_h==128&&overlay_x==-1908&&overlay_y==12&&alpha_flags==2&&alpha_value==210);paint_test_hud(1);
 unsigned ba=bitmap_allocs, da=dc_allocs, df=dc_frees, bl=paint_blits;
 for(int i=0;i<120;i++)paint_test_hud(1);
 CHECK(bitmap_allocs==ba&&dc_allocs==da&&dc_frees==df&&paint_blits==bl+120&&hud_buffer_w==264&&hud_buffer_h==128);
 fail_save_dc=1;paint_test_hud(0);fail_save_dc=0;
 hud_cycle_preset();CHECK(hud_preset==3&&overlay_h==248);fail_bitmap=1;paint_test_hud(0);CHECK(!hud_backdc[0]&&!hud_backdc[1]&&!hud_backdc[2]);fail_bitmap=0;paint_test_hud(1);hud_cycle_preset();CHECK(hud_preset==0&&overlay_h==24);paint_test_hud(1);hud_cycle_preset();CHECK(hud_preset==1&&overlay_h==48);paint_test_hud(1);
 hud_cycle_corner();CHECK(hud_corner==1&&overlay_x==-276);hud_cycle_corner();CHECK(hud_corner==2&&overlay_y==1020);hud_cycle_alpha();CHECK(hud_alpha==0&&alpha_flags==1);hud_cycle_alpha();CHECK(hud_alpha==255&&alpha_flags==2);toggle_hud();CHECK(!hud_visible&&!hud_mock_visible&&!hud_backdc[0]&&!hud_buffer_w&&!hud_buffer_h);CHECK(dc_allocs==dc_frees);puts("PASS: HUD offscreen draw, one final blit, 120 paints without allocation, resize, failures and hide cleanup");cleanup_background();CHECK(!hud_window&&overlay_destroyed==1&&tray_deletes==2&&unregistered==12);window=0;
 CHECK(profile_validate(profile));unsigned tmp[10];memcpy(tmp,profile,40);tmp[1]=4;CHECK(profile_validate(tmp));tmp[1]=5;CHECK(!profile_validate(tmp));tmp[1]=0;tmp[2]=0;CHECK(!profile_validate(tmp));tmp[2]=3;tmp[5]=201;CHECK(!profile_validate(tmp));
 window=11;CHECK(studio_click(455,374));CHECK(hud_preset==2&&hud_mask==63&&hud_scale==100);CHECK(studio_click(455,164));CHECK(hud_scale==125);CHECK(studio_click(305,442));CHECK(hud_mask==62);CHECK(studio_click(305,374));CHECK(studio_status==1&&has_profile);hud_scale=75;profile_load();CHECK(hud_scale==125&&hud_mask==62);save_fail=1;profile_save();CHECK(studio_status==2);save_fail=0;stored[5]=999;profile_load();CHECK(hud_scale==125);has_profile=0;
 CHECK(studio_click(455,374));CHECK(studio_click(305,164));CHECK(hud_mask==0x1eff);render_studio();CHECK(studio_click(305,248));CHECK(hud_monitor_index==1);CHECK(studio_click(305,290));CHECK(hud_offset_x==24);CHECK(studio_click(455,248));CHECK(close_to_tray==1);render_studio();CHECK(studio_click(studio_map_x+studio_map_w-1,studio_map_y+studio_map_h-1));CHECK(hud_corner==0&&hud_offset_x>1000&&hud_offset_y>500);render_studio();CHECK(studio_click(455,374)); CHECK(studio_click(586,198));CHECK(hud_scale==200);studio_drag(458,198);CHECK(hud_scale==75);studio_dragging=0;winw=1800;winh=1000;render_studio();CHECK(studio_map_x==898&&studio_map_w==360&&studio_map_h>=200);CHECK(studio_click(studio_map_x,studio_map_y));studio_drag(studio_map_x+studio_map_w-1,studio_map_y+studio_map_h-1);CHECK(hud_offset_x>1000&&hud_offset_y>500);studio_dragging=0;CHECK(studio_click(455,374));window=0;
 puts("PASS: tray fallback, hotkey registration, HUD lifecycle, four presets, negative monitor coordinates and alpha modes (mocked Win32)");
 winw=1020;winh=750;studio_map_geometry();CHECK(studio_gpu_y==176+hud_logical_h&&studio_pin_y==studio_gpu_y+32&&studio_map_y==studio_pin_y+48);
 puts("PASS: studio controls, custom metrics, profile validation, load/save failure, monitor index and offset, adaptive preview geometry");
 profile_mark_clean();unsigned writes=profile_writes;profile_autosave();CHECK(profile_writes==writes);
 hud_scale=125;studio_dragging=2;profile_autosave();CHECK(profile_writes==writes);studio_dragging=0;profile_autosave();CHECK(profile_writes==writes+1&&studio_status==1&&stored[5]==125);
 profile_autosave();CHECK(profile_writes==writes+1);hud_scale=150;save_fail=1;profile_autosave();CHECK(studio_status==2&&stored[5]==125);save_fail=0;profile_autosave();CHECK(studio_status==1&&stored[5]==150);
 stored[1]=4;stored[2]=0x3fff;profile_load();CHECK(hud_preset==3&&hud_mask==0x1eff);stored[2]=0x2100;profile_load();CHECK(hud_mask==3);
 has_profile=0;studio_click(455,374);profile_mark_clean();
 memcpy(stored_v1,profile,40);stored_v1[1]=4;stored_v1[2]=7;has_v1=1;writes=profile_writes;profile_load();CHECK(hud_preset==3&&hud_mask==7&&profile_writes==writes);profile_autosave();CHECK(profile_writes==writes);
 studio_map_geometry();CHECK(studio_click(620,studio_gpu_y+4));profile_autosave();CHECK(has_profile&&stored[2]==0x4007&&stored_v1[1]==4&&stored_v1[2]==7);profile_load();CHECK(hud_mask==0x4007);stored[5]=999;profile_load();CHECK(hud_mask==7&&hud_preset==3);has_profile=has_v1=0;studio_click(455,374);profile_mark_clean();
 puts("PASS: profile autosave only on changed input, deferred drag, retry, retired metric migration");
}

/* ETW layout mocks; no actual OS event delivery tested. */
extern int MS frame_buffer(void*);
extern void MS frame_start(void),frame_stop(void),frame_event(void*),frame_stats(unsigned,unsigned*),frame_accept(uint64_t,uint64_t);
extern int MS frame_refresh(void);
extern uint64_t frame_freq,frame_chain,frame_last;
extern unsigned frame_sample_count_ui;
static uint64_t mock_frame_frequency=1000000;
extern uint32_t frame_pid,frame_on,frame_count,frame_head,frame_samples[2048],frame_error,frame_lost,frame_plot_count;
extern int32_t frame_rate,frame_ms,frame_low,frame_current,frame_low01;
extern unsigned frame_stage,frame_dx_raw,frame_dx_type,frame_dx_pid,frame_dx_accept,frame_k_raw,frame_k_type,frame_k_pid,frame_k_accept;
extern unsigned frame_source,frame_source_ui,frame_mode,frame_kernel_error,frame_dxgi_error;
extern void MS frame_cycle_mode(void),frame_pin_toggle(void);
extern uint32_t frame_pinned,frame_target_tid;
extern uint64_t frame_target_hwnd;
extern void MS render_hud_card(int,int);
extern int32_t render_values[],render_sensors[];
extern const char* MS frame_format(void);
static unsigned etw_fail,etw_close,etw_stop,etw_pid=42,etw_loss;
static unsigned collision,collision_queries,collision_stops,collision_starts,session_fail;
static unsigned expected_guid[4]={0x7a32d28e,0x4e0ab097,0xf0ab7599,0x317cab62^7};
static uint64_t etw_qpc=1000000;
static unsigned frame_qpc_fail;
uint32_t MS GetCurrentProcessId(void){return 123;}
int MS ProcessIdToSessionId(unsigned pid,unsigned *out){CHECK(pid==123);*out=7;return !session_fail;}
uint32_t MS GetLastError(void){return 5;}
int MS QueryPerformanceFrequency(uint64_t*p){*p=mock_frame_frequency;return 1;}
int MS QueryPerformanceCounter(uint64_t*p){if(net_qpc_pending){*p=tick*1000000ULL+net_qpc_offset;return !net_qpc_fail;}if(worker_qpc_mock){unsigned i=worker_qpc_calls++;*p=(i/2)*1000000ULL+(i%2)*250000ULL;return 1;}*p=etw_qpc;return !frame_qpc_fail;}
static unsigned pinned_mock_pid,pinned_mock_tid=1,pinned_mock_invalid;
uint32_t MS GetWindowThreadProcessId(void*w,uint32_t*p){if(w==(void*)99&&pinned_mock_pid){if(pinned_mock_invalid)return 0;*p=pinned_mock_pid;return pinned_mock_tid;}*p=etw_pid;return 1;}
uint32_t MS StartTraceA(uint64_t*h,const char*n,unsigned*p){CHECK(!strcmp(n,"ProcScope-Frames-Session-7")&&p[0]==256&&p[10]==1&&p[11]==0x20000&&p[16]==0x100&&p[29]==120);CHECK(!memcmp(p+6,expected_guid,16));if(etw_fail==1)return 5;if(collision){collision_starts++;return 183;}*h=77;return 0;}
uint64_t MS OpenTraceA(EVENT_TRACE_LOGFILEA*p){CHECK(!strcmp(p->LoggerName,"ProcScope-Frames-Session-7")&&p->ProcessTraceMode==0x10001100&&p->EventRecordCallback==(void*)frame_event&&p->BufferCallback==(void*)frame_buffer&&p->BufferSize==0&&p->IsKernelTrace==0);return etw_fail==2?UINT64_MAX:88;}
uint32_t MS EnableTraceEx2(uint64_t h,unsigned*g,unsigned code,unsigned level,uint64_t any,uint64_t all,unsigned timeout,void*p){CHECK(h==77&&code==1&&level==5&&!all&&!timeout&&!p);if(g[0]==0xca11c036){CHECK(any==2);return (etw_fail==3||etw_fail==4)?5:0;}CHECK(g[0]==0x802ec45a&&g[1]==0x4b831e99&&g[2]==0xc9872099&&g[3]==0x9dba7782&&any==0x08000000);return (etw_fail==3||etw_fail==5)?5:0;}
uint32_t MS ProcessTrace(uint64_t*h,unsigned n,void*s,void*e){CHECK(*h==88&&n==1&&!s&&!e);return 0;}
uint32_t MS CloseTrace(uint64_t h){CHECK(h==88);etw_close++;return 0;}
uint32_t MS ControlTraceA(uint64_t h,const char*n,unsigned*p,unsigned code){if(!h){CHECK(n&&!strcmp(n,"ProcScope-Frames-Session-7")&&p[0]==256&&p[29]==120&&p[11]==0x20000);if(!code){collision_queries++;if(collision==3)return 5;if(collision==4){collision=0;return 4201;}memcpy(p+6,expected_guid,16);if(collision==2)p[6]^=1;return 0;}CHECK(code==1&&collision!=2&&collision!=3);collision_stops++;if(collision==5)return 5;if(collision!=6)collision=0;return 0;}
 CHECK(h==77&&!n&&(code==0||code==1));if(code)etw_stop++;else p[22]=etw_loss;return 0;}
static void emit_frame(unsigned pid,uint64_t ts,uint64_t chain,int flags,int bits,int len,int id){unsigned char rec[112]={0},payload[24]={0};*(uint16_t*)(rec+4)=bits==32?0x20:0x40;*(unsigned*)(rec+12)=pid;*(uint64_t*)(rec+16)=ts;unsigned g[]={0xca11c036,0x4a2d0102,0x3cf0ada6,0xc9d3d5fe};memcpy(rec+24,g,16);*(uint16_t*)(rec+40)=id;*(uint16_t*)(rec+86)=len;*(void**)(rec+96)=payload;*(uint64_t*)payload=chain;*(unsigned*)(payload+bits/8)=flags;frame_event(rec);}
static void emit_kernel(unsigned pid,unsigned tid,uint64_t ts,int id,int version,int task){unsigned char rec[112]={0};unsigned g[]={0x802ec45a,0x4b831e99,0xc9872099,0x9dba7782};*(unsigned*)(rec+8)=tid;*(unsigned*)(rec+12)=pid;*(uint64_t*)(rec+16)=ts;memcpy(rec+24,g,16);*(uint16_t*)(rec+40)=id;rec[42]=version;*(uint16_t*)(rec+46)=task;frame_event(rec);}
static void arrival_during_refresh(void){etw_qpc+=4167;emit_frame(42,etw_qpc,1234,0,64,12,42);}
static void test_frames(void){
 mock_frame_frequency=0;frame_start();CHECK(!frame_on&&frame_error);mock_frame_frequency=1000000;
 pause_generation=0; for(int i=1;i<=3;i++){etw_fail=i;frame_start();CHECK(!frame_on&&frame_error==5&&frame_stage==(unsigned)i);}CHECK(etw_stop==2&&etw_close==1);etw_fail=0;frame_start();CHECK(frame_on&&!frame_error);frame_refresh();CHECK(frame_pid==42&&frame_rate==-1);
 emit_frame(42,1000000,1234,0,64,12,42);CHECK(frame_chain==1234&&frame_count==0);
 emit_frame(99,1001000,1234,0,64,12,42);emit_frame(42,1002000,999,0,64,12,42);emit_frame(42,1003000,1234,1,64,12,42);emit_frame(42,1003000,1234,0,64,4,42);emit_frame(42,1003000,1234,0,64,12,43);CHECK(frame_count==0);CHECK(frame_dx_raw==6&&frame_dx_type==5&&frame_dx_pid==4&&frame_dx_accept==0);
 for(int i=1;i<=2200;i++)emit_frame(42,1000000+i*4167ULL,1234,0,64,12,42);
 CHECK(frame_count==2048&&frame_head==152&&frame_samples[0]==4167&&frame_dx_accept==2200);etw_qpc=1000000+2200*4167ULL;frame_refresh();CHECK(frame_rate==240&&frame_ms==4167&&frame_low==240&&frame_plot_count==120&&frame_sample_count_ui==2048);
 before_try_lock=arrival_during_refresh;frame_refresh();CHECK(frame_rate==240&&frame_dx_accept==2201);
 /* A held lock never publishes a different target, stale FPS or pre-pause data. */
 uint64_t saved_hwnd=frame_target_hwnd;unsigned saved_tid=frame_target_tid;
 lock_busy=1; CHECK(!frame_refresh()&&frame_rate==240&&frame_sample_count_ui==2048);
 etw_pid=55;mock_foreground=100;CHECK(frame_refresh()&&frame_pid==42&&frame_rate==-1&&!frame_plot_count&&!frame_sample_count_ui);
 CHECK(frame_target_hwnd==saved_hwnd&&frame_target_tid==saved_tid);
 frame_pin_toggle();CHECK(!frame_pinned);etw_pid=42;mock_foreground=99;lock_busy=0;frame_refresh();CHECK(frame_rate==240&&frame_count==2048);
 lock_busy=1;etw_qpc+=3000001;CHECK(frame_refresh()&&frame_rate==-1&&!frame_plot_count);etw_qpc-=3000001;lock_busy=0;frame_refresh();CHECK(frame_rate==240);
 lock_busy=1;pause_generation=1;CHECK(frame_refresh()&&frame_rate==-1&&!frame_sample_count_ui);pause_generation=0;lock_busy=0;frame_refresh();CHECK(frame_rate==240&&frame_count==2048);
 lock_busy=1;frame_qpc_fail=1;CHECK(frame_refresh()&&frame_rate==-1&&!frame_plot_count);frame_qpc_fail=0;lock_busy=0;frame_refresh();CHECK(frame_rate==240);
 puts("PASS: frame snapshot freshness and target/pause invalidation on lock contention");
 /* Own dashboard does not steal the capture; a new foreign PID resets the ring. */
 etw_pid=123;frame_refresh();CHECK(frame_pid==42&&frame_count==2048&&frame_rate==240);
 etw_pid=42;frame_refresh();CHECK(frame_pid==42&&frame_count==2048&&frame_rate==240);
 etw_qpc+=4000000;frame_refresh();CHECK(frame_rate==-1&&!frame_plot_count&&!frame_sample_count_ui);
 etw_pid=55;frame_refresh();CHECK(frame_pid==55&&!frame_count);emit_frame(55,etw_qpc,234,0,32,8,42);emit_frame(55,etw_qpc+10000,234,0,32,8,42);CHECK(frame_count==1&&frame_samples[0]==10000);
 pause_generation=1;emit_frame(55,etw_qpc+20000,234,0,32,8,42);CHECK(frame_count==1);pause_generation=2;emit_frame(55,etw_qpc+30000,234,0,32,8,42);CHECK(frame_count==0);
 unsigned a[2048];for(int i=0;i<100;i++)a[i]=4000;a[99]=20000;frame_stats(100,a);CHECK(frame_rate==240&&frame_ms==4160&&frame_low==50);frame_stats(1,a);CHECK(frame_rate==-1&&frame_low==-1);for(int i=0;i<101;i++)a[i]=4000;a[99]=10000;a[100]=30000;frame_stats(101,a);CHECK(frame_low==50);for(int i=0;i<99;i++)a[i]=4000;frame_stats(99,a);CHECK(frame_rate==250&&frame_low==-1);a[0]=0;frame_stats(99,a);CHECK(frame_rate==-1&&frame_low==-1);
 /* Recent versus rolling rate, threshold and actual slowest 0.1% mean. */
 for(int i=0;i<999;i++)a[i]=4000;frame_stats(999,a);CHECK(frame_low01==-1&&frame_current==250);
 for(int i=0;i<1000;i++)a[i]=4000;a[0]=20000;frame_stats(1000,a);CHECK(frame_low01==50&&frame_current==250&&frame_rate==249);
 for(int i=0;i<1001;i++)a[i]=4000;a[0]=20000;a[1]=30000;frame_stats(1001,a);CHECK(frame_low01==40);
 for(int i=0;i<2048;i++)a[i]=i<1948?4000:10000;frame_stats(2048,a);CHECK(frame_current==100&&frame_rate==233&&frame_low01==100);
 frame_stats(2049,a);CHECK(frame_current==-1&&frame_low01==-1);
 frame_freq=10000000;frame_last=0;frame_count=0;frame_head=0;frame_accept(12,1000);frame_accept(12,1005);CHECK(frame_count==0&&frame_last==1000);frame_accept(12,1010);CHECK(frame_count==1&&frame_last==1010&&frame_samples[0]==1);frame_freq=1000000;
 puts("PASS: recent/average FPS estimate, 0.1% low threshold and tails");
 etw_loss=1;tick+=2;frame_buffer(NULL);frame_refresh();CHECK(frame_lost&&frame_rate==-1);etw_loss=0;frame_stop();CHECK(!frame_on&&frame_rate==-1&&etw_stop==3&&etw_close==2);pause_generation=0;
 /* One-provider failure is not fatal. Forced kernel mode has honest unavailable state. */
 etw_fail=5;frame_start();CHECK(frame_on&&frame_kernel_error==5&&!frame_dxgi_error);frame_cycle_mode();CHECK(strstr(frame_format(),"UNAVAILABLE"));frame_cycle_mode();frame_stop();
 etw_fail=4;frame_start();CHECK(frame_on&&frame_dxgi_error==5&&!frame_kernel_error);frame_refresh();CHECK(frame_pid==55);emit_kernel(55,1,etw_qpc,184,1,0x6b);CHECK(frame_source==2);frame_stop();
 etw_fail=0;frame_start();frame_refresh();CHECK(!frame_source&&frame_pid==55);
 uint64_t start=etw_qpc+100000;
 emit_kernel(99,7,start,184,1,0x6b);emit_kernel(55,7,start,184,2,0x6b);emit_kernel(55,7,start,183,1,0x6b);emit_kernel(55,7,start,184,1,0x6c);emit_kernel(55,0,start,184,1,0x6b);CHECK(!frame_source&&frame_k_raw==5&&frame_k_type==2&&frame_k_pid==1&&!frame_k_accept);
 emit_kernel(55,7,start,184,1,0x6b);emit_kernel(55,8,start+1000,184,1,0x6b);CHECK(frame_source==2&&frame_chain==7&&!frame_count&&frame_k_raw==7&&frame_k_type==4&&frame_k_pid==3&&!frame_k_accept);
 for(int i=1;i<=240;i++)emit_kernel(55,7,start+i*4167ULL,184,1,0x6b);
 etw_qpc=start+240*4167ULL;frame_refresh();CHECK(frame_k_accept==240&&frame_source_ui==2&&frame_rate==240&&frame_ms==4167&&frame_low==240&&strstr(frame_format(),"KERNEL"));
 /* Late DXGI event cannot replace newer kernel stream, then fresh DXGI wins. */
 emit_frame(55,etw_qpc-1,11,0,64,12,42);CHECK(frame_source==2&&frame_count==240);
 emit_frame(55,etw_qpc+1000,11,0,64,12,42);CHECK(frame_source==1&&!frame_count);
 emit_kernel(55,7,etw_qpc+2000,184,1,0x6b);CHECK(frame_source==1&&!frame_count);
 emit_frame(55,etw_qpc+11000,11,0,64,12,42);CHECK(frame_count==1&&frame_samples[0]==10000);
 /* In AUTO kernel takes over only after a gap, with a clean baseline. */
 emit_kernel(55,7,etw_qpc+2100000,184,1,0x6b);CHECK(frame_source==2&&!frame_count);
 emit_kernel(55,7,etw_qpc+2110000,184,1,0x6b);CHECK(frame_count==1&&frame_samples[0]==10000);
 frame_cycle_mode();CHECK(frame_mode==1&&!frame_source&&!frame_count&&frame_rate==-1);
 emit_frame(55,etw_qpc+2200000,11,0,64,12,42);CHECK(!frame_source);
 emit_kernel(55,9,etw_qpc+2200000,184,1,0x6b);emit_frame(55,etw_qpc+2201000,11,0,64,12,42);emit_kernel(55,9,etw_qpc+2210000,184,1,0x6b);CHECK(frame_source==2&&frame_count==1&&frame_samples[0]==10000);
 frame_cycle_mode();CHECK(!frame_mode&&!frame_count&&!frame_source);frame_stop();
 /* Reacquisition after Alt+Tab to another process, and HUD headline ordering. */
 frame_start();etw_pid=42;frame_refresh();uint64_t t=etw_qpc+100000;
 for(int i=0;i<=120;i++)emit_frame(42,t+i*16667ULL,234,0,64,12,42);
 etw_qpc=t+120*16667ULL;frame_refresh();CHECK(frame_rate==60&&frame_ms==16667&&frame_low==60);
 etw_pid=55;frame_refresh();CHECK(frame_pid==55&&frame_rate==-1&&!frame_count);
 etw_pid=42;frame_refresh();CHECK(frame_pid==42&&frame_rate==-1&&!frame_count);
 t=etw_qpc+100000;for(int i=0;i<=120;i++)emit_frame(42,t+i*16667ULL,234,0,64,12,42);
 etw_qpc=t+120*16667ULL;frame_refresh();CHECK(frame_rate==60&&frame_low==60);
 winw=1020;winh=750;hud_preset=3;hud_mask=7;capture_hud_text=1;render_studio();capture_hud_text=0;
 CHECK(headline_y==166&&interval_y==186&&cpu_label_y==252);
 profile_save();CHECK(studio_status==1);hud_preset=2;hud_mask=63;profile_load();CHECK(hud_preset==3&&hud_mask==7);has_profile=0;
 /* Geometry and text bounds for each active-capture preset, including transparent shadow. */
 unsigned masks[]={3,15,63,0x1eff},heights[]={24,90,212,332};int saved_alpha=hud_alpha;
 capture_hud_bounds=1;for(int i=0;i<4;i++){hud_preset=i;hud_mask=masks[i];hud_alpha=210;render_hud_card(0,0);CHECK(hud_logical_h==(int)heights[i]);hud_alpha=0;render_hud_card(0,0);}
 hud_preset=1;hud_mask=0x1eff;render_hud_card(0,0);CHECK(hud_logical_h==290);capture_hud_bounds=0;hud_alpha=saved_alpha;hud_preset=3;hud_mask=7;
 puts("PASS: all four active-capture HUD layouts, transparent shadow, full/custom mask geometry and text bounds");
 /* Product finish: preview, controls and map must fit with capture active. */
 release_text_check=1;
 int oldmode=frame_mode;
 const int sizes[][2]={{1020,750},{1180,940},{1279,750},{1280,750},{1800,1000},{2400,1400}};
 for(unsigned k=0;k<sizeof sizes/sizeof sizes[0];k++){
  winw=sizes[k][0];winh=sizes[k][1];
  for(int p=0;p<4;p++){
   hud_preset=p;hud_mask=masks[p];render_studio();
   CHECK(studio_map_w>=2&&studio_map_h>=2&&studio_map_x+studio_map_w<=(int)winw-20&&studio_map_y+studio_map_h<=(int)winh-48);
   CHECK(studio_gpu_y==176+hud_logical_h&&studio_pin_y==studio_gpu_y+32);
   if(winw<1280)CHECK(studio_map_x==610&&studio_map_w<=264&&studio_map_y>=studio_pin_y+48);
   else CHECK(studio_map_x==898&&studio_map_w<=360&&studio_map_y==164);
  }
 }
 release_text_check=0;winw=1020;winh=750;hud_preset=3;hud_mask=7;
 CHECK(studio_click(305,640)&&frame_mode!=(unsigned)oldmode);
 CHECK(!studio_click(305,654)&&!studio_click(305,680));
 CHECK(studio_click(305,640)&&frame_mode==(unsigned)oldmode);
 /* Restore accepted frame history after changing source policy. */
 t=etw_qpc+100000;for(int i=0;i<=120;i++)emit_frame(42,t+i*16667ULL,234,0,64,12,42);
 etw_qpc=t+120*16667ULL;frame_refresh();CHECK(frame_rate==60);
 puts("PASS: RC Studio four presets across six sizes, map bounds, clickable source and no FG placeholder");

 /* Pin while the target is producing events; focus switches do not reset it. */
 frame_pin_toggle();CHECK(frame_pinned&&frame_pid==42);pinned_mock_pid=42;mock_foreground=100;etw_pid=55;
 unsigned retained=frame_count;frame_refresh();CHECK(frame_pinned&&frame_pid==42&&frame_count==retained&&frame_rate==60);
 emit_frame(55,etw_qpc+16667,234,0,64,12,42);CHECK(frame_count==retained);
 etw_qpc+=16667;emit_frame(42,etw_qpc,234,0,64,12,42);frame_refresh();CHECK(frame_count==retained+1&&frame_rate==60);
 pinned_mock_invalid=1;frame_refresh();CHECK(!frame_pinned&&frame_pid==55&&!frame_count&&frame_rate==-1);
 frame_pin_toggle();CHECK(!frame_pinned);pinned_mock_invalid=0;pinned_mock_pid=0;mock_foreground=99;etw_pid=42;
 puts("PASS: explicit window-bound frame target lock, focus retention, unrelated PID rejection, invalid-window release and no-data refusal");
 /* Full custom mask still fits the compact preview; old presets remain valid. */
 hud_mask=16383;render_studio();hud_preset=3;render_studio();hud_preset=2;hud_mask=63;
 frame_stop();CHECK(!frame_pinned);
 int32_t oldpdh=render_values[7],oldnvml=render_sensors[6];render_values[7]=14;render_sensors[6]=33;
 hud_preset=0;hud_mask=3;capture_hud_text=1;render_hud_card(0,0);CHECK(hud_pdh_seen==1&&!hud_nvml_seen);
 studio_map_geometry();CHECK(studio_click(620,studio_gpu_y+4));CHECK(hud_mask==0x4003);render_hud_card(0,0);CHECK(hud_nvml_seen==1);
 render_sensors[6]=-1;render_hud_card(0,0);CHECK(hud_nvml_missing_seen==1&&hud_pdh_seen==1);capture_hud_text=0;
 profile_save();hud_mask=3;profile_load();CHECK(hud_mask==0x4003);hud_cycle_preset();CHECK(hud_mask==0x400f);has_profile=0;
 render_values[7]=oldpdh;render_sensors[6]=oldnvml;hud_preset=2;hud_mask=63;profile_mark_clean();
 puts("PASS: explicit PDH/NVML HUD source selection, no silent fallback, N/A without percent, persisted option and preset preservation");
 puts("PASS: foreground self-retention, Alt+Tab target reacquisition, 60/s HUD headline and compact strip geometry");
 puts("PASS: ETW stage-specific errors and cumulative raw/type/PID/interval diagnostics");
 puts("PASS: dual-provider failure isolation, modern DxgKrnl descriptor/PID/thread filtering, 240 events/s, source isolation, AUTO fallback and forced kernel (mocked)");
 puts("PASS: opt-in ETW session failure/cleanup, DXGI event filtering (32/64-bit), single-chain 2048-ring wrap, staleness, PID switch, pause, loss, mean and 1% low (mocked)");
}

/* On-demand elevation: mock only the OS boundary; exercise actual handoff code. */
extern unsigned frame_offer;
extern void MS frame_toggle(void),frame_try_start(void),restart_resume(void);
extern int MS token_elevated(void),restart_decode(const uint16_t*);
extern uint16_t* MS restart_encode(void);
static int token_admin,token_fail,launch_result=33,path_fail,cmd_argc=1;
static unsigned launch_calls,local_frees,token_queries;
static uint16_t cmd_payload[88],launch_payload[88];
static const uint16_t fake_path[]={ 'X',':','\\','P','r','o','c','S','c','o','p','e','.','e','x','e',0 };
static const uint16_t cmd_line[]={ 'p',0 };
static const uint16_t runas[]={ 'r','u','n','a','s',0 };
static const uint16_t *cmd_argv[]={fake_path,cmd_payload,NULL};
int MS OpenProcessToken(void *p,unsigned access,void **out){CHECK(p==(void*)-1&&access==8);if(token_fail==1)return 0;*out=(void*)17;return 1;}
int MS GetTokenInformation(void *t,unsigned cls,void *out,unsigned len,unsigned *ret){CHECK(t==(void*)17&&cls==20&&len==4);++token_queries;if(token_fail==2)return 0;*(unsigned*)out=token_admin;*ret=4;return 1;}
const uint16_t *MS GetCommandLineW(void){return cmd_line;}
const uint16_t **MS CommandLineToArgvW(const uint16_t *s,int *n){CHECK(s==cmd_line);*n=cmd_argc;return cmd_argv;}
void *MS LocalFree(void *p){CHECK(p==cmd_argv);++local_frees;return NULL;}
unsigned MS GetModuleFileNameW(void *m,uint16_t *out,unsigned cap){CHECK(!m&&cap==32768);if(path_fail)return 0;memcpy(out,fake_path,sizeof fake_path);return sizeof fake_path/2-1;}
uintptr_t MS ShellExecuteW(void *w,const uint16_t *verb,const uint16_t *path,const uint16_t *arg,void *dir,int show){CHECK(w==(void*)11&&!memcmp(verb,runas,sizeof runas)&&!memcmp(path,fake_path,sizeof fake_path)&&!dir&&show==1);CHECK(!hotkey_mask);++launch_calls;memcpy(launch_payload,arg,sizeof launch_payload);return launch_result;}
static void test_elevation(void){
 window=11;hud_visible=0;frame_mode=1;hud_preset=3;hud_mask=7;hud_scale=150;hud_offset_x=-48;hud_offset_y=72;close_to_tray=1;
 unsigned expected[10];memcpy(expected,profile,40);memcpy(cmd_payload,restart_encode(),sizeof cmd_payload);
 CHECK(cmd_payload[86]=='1'&&cmd_payload[87]==0);hud_scale=75;CHECK(restart_decode(cmd_payload)==2&&!memcmp(profile,expected,40));
 uint16_t invalid[88];memcpy(invalid,cmd_payload,sizeof invalid);invalid[8]='Z';CHECK(!restart_decode(invalid)&&!memcmp(profile,expected,40));
 memcpy(invalid,cmd_payload,sizeof invalid);invalid[20]=0;CHECK(!restart_decode(invalid));
 memcpy(invalid,cmd_payload,sizeof invalid);invalid[86]='4';CHECK(!restart_decode(invalid));
 memcpy(invalid,cmd_payload,sizeof invalid);invalid[87]='X';CHECK(!restart_decode(invalid));
 memcpy(invalid,cmd_payload,sizeof invalid);invalid[6]='0';CHECK(!restart_decode(invalid));
 CHECK(token_elevated()==0);token_fail=1;CHECK(token_elevated()==-1);token_fail=2;CHECK(token_elevated()==-1);token_fail=0;token_admin=1;CHECK(token_elevated()==1);
 etw_fail=1;frame_try_start();CHECK(!frame_on&&!frame_offer&&frame_error==5);token_admin=0;
 frame_try_start();CHECK(!frame_on&&frame_offer&&strstr(frame_format(),"RESTART AS ADMIN"));CHECK(!launch_calls);
 launch_result=5;unsigned reg=hotkeys,unreg=unregistered;frame_toggle();CHECK(launch_calls==1&&!main_destroyed&&frame_offer==2&&strstr(frame_format(),"RESTART FAILED")&&hotkey_mask==59&&hotkeys==reg+6&&unregistered==unreg+6);
 path_fail=1;frame_toggle();CHECK(launch_calls==1&&frame_offer==2&&hotkey_mask==59);path_fail=0;
 launch_result=33;frame_toggle();CHECK(launch_calls==2&&main_destroyed==1&&!hotkey_mask&&!memcmp(cmd_payload,launch_payload,sizeof cmd_payload));CHECK(!has_profile);
 /* A fresh child accepts the exact handoff and starts capture without another UAC. */
 etw_fail=0;token_admin=1;cmd_argc=2;hud_scale=75;frame_mode=0;restart_resume();CHECK(frame_on&&!frame_offer&&frame_mode==1&&hud_scale==150&&nav_selected==-6&&local_frees==1&&launch_calls==2);frame_stop();
 cmd_argc=1;restart_resume();CHECK(!frame_on&&local_frees==2);
 /* Visible HUD handoff: flag 3 restores HUD and forced kernel mode. */
 cmd_argc=2;cmd_payload[86]='3';restart_resume();CHECK(frame_on&&hud_visible&&frame_mode==1);frame_stop();toggle_hud();CHECK(!hud_visible);cmd_payload[86]='1';
 /* Elevated failure is not a recursive restart. Successful ordinary capture also does not elevate. */
 etw_fail=1;cmd_argc=2;restart_resume();CHECK(!frame_on&&!frame_offer&&launch_calls==2);etw_fail=0;token_admin=0;frame_try_start();CHECK(frame_on&&!frame_offer&&launch_calls==2);frame_stop();
 hud_visible=0;frame_mode=0;close_to_tray=0;hud_scale=100;hud_preset=2;hud_mask=63;window=0;puts("PASS: on-demand elevation, token failures, cancellation, hotkey recovery, validated profile handoff, auto capture, no recursive prompt");
}

extern int MS instance_acquire(void),local_keys_allowed(void);
extern void MS instance_release(void);
extern const char* MS format_footer(void);
extern unsigned paused;
static unsigned key_ctrl,key_alt;
int16_t MS GetKeyState(int k){CHECK(k==0x11||k==0x12);return (k==0x11?key_ctrl:key_alt)?(int16_t)0x8000:0;}
static void test_hardening(void){
 unsigned releases=mutex_releases;mutex_first=0;CHECK(instance_acquire());instance_release();CHECK(mutex_releases==releases+1);
 mutex_first=0x80;CHECK(instance_acquire());instance_release();CHECK(mutex_releases==releases+2);
 mutex_fail=1;CHECK(!instance_acquire());instance_release();mutex_fail=0;
 mutex_first=258;token_admin=0;cmd_argc=1;unsigned w=mutex_waits;CHECK(!instance_acquire()&&mutex_waits==w+1);instance_release();
 token_admin=1;w=mutex_waits;CHECK(!instance_acquire()&&mutex_waits==w+1);
 cmd_argc=2;mutex_second=0;w=mutex_waits;CHECK(instance_acquire()&&mutex_waits==w+2);instance_release();
 mutex_second=258;CHECK(!instance_acquire());instance_release();mutex_first=0;token_admin=0;cmd_argc=1;
 CHECK(local_keys_allowed());key_ctrl=1;CHECK(!local_keys_allowed());key_ctrl=0;key_alt=1;CHECK(!local_keys_allowed());key_alt=0;
 frame_error=0;frame_on=0;paused=0;disk_sensor_on=0;CHECK(!strcmp(format_footer(),"V1.0.0 / LIVE / ETW OFF"));paused=1;disk_sensor_on=1;frame_on=1;CHECK(!strcmp(format_footer(),"V1.0.0 / PAUSED / ETW ON / DISK TEMP ON"));frame_on=0;frame_error=5;CHECK(strstr(format_footer(),"ETW ERROR"));paused=0;disk_sensor_on=0;
 unsigned q=collision_queries,st=collision_stops;collision=1;frame_start();CHECK(frame_on&&collision_queries==q+1&&collision_stops==st+1&&!collision);frame_stop();
 collision=2;frame_start();CHECK(!frame_on&&frame_error==183&&collision_stops==st+1);collision=3;frame_start();CHECK(!frame_on&&frame_error==5&&collision_stops==st+1);
 collision=4;frame_start();CHECK(frame_on&&!collision&&collision_stops==st+1);frame_stop();
 collision=5;frame_start();CHECK(!frame_on&&frame_error==5&&collision_stops==st+2);
 unsigned n=collision_starts;collision=6;frame_start();CHECK(!frame_on&&frame_error==183&&collision_starts==n+2&&collision_stops==st+3);collision=0;
 session_fail=1;frame_start();CHECK(!frame_on&&frame_error==5);session_fail=0;frame_error=0;
 puts("PASS: instance ownership, bounded elevated handoff, timeout/abandonment, modifier guards, compact footer, ETW collision recovery and foreign GUID refusal (mocked)");
}

extern int MS wheel_nav_hit(void*,int),name_utf8(const uint16_t*,unsigned,char*,unsigned),ui_utf16(const char*),instance_restore(void);
extern void MS text_clipped(int,int,const char*,unsigned,unsigned),fit_start_window(void),fit_min_window(void*,void*);
extern uint64_t MS test_mouse_logical(uint32_t);
static void test_mouse_coordinates(void){
 const int points[]={-32768,-1300,-1,0,1,300,32767};
 int old=ui_dpi;
 for(int dpi=48;dpi<=192;dpi+=24){
  ui_dpi=dpi;
  for(unsigned x=0;x<sizeof(points)/sizeof(points[0]);x++)
   for(unsigned y=0;y<sizeof(points)/sizeof(points[0]);y++){
    uint32_t packed=(uint16_t)points[x]|((uint32_t)(uint16_t)points[y]<<16);
    uint64_t actual=test_mouse_logical(packed);
    CHECK((int32_t)actual==points[x]*96/dpi);
    CHECK((int32_t)(actual>>32)==points[y]*96/dpi);
   }
 }
 ui_dpi=old;
 puts("PASS: independent mouse leaf helper, signed coordinates and DPI conversion");
}
static void test_unicode_dpi(void){
 uint16_t w[]={0x411,0x435,0x441,0x7f51,0xd83d,0xde00,0};char b[96];
 CHECK(name_utf8(w,7,b,sizeof b)==13&&!strcmp(b,"Бес网😀"));
 for(unsigned cap=1;cap<=15;cap++){memset(b,0x55,sizeof b);int n=name_utf8(w,7,b,cap);CHECK(n>=0&&(unsigned)n<cap&&b[n]==0&&b[cap]==0x55);uint16_t verify[32];CHECK(convert("UTF-8","UTF-16LE",b,n+1,verify,sizeof verify)>0);}
 CHECK(name_utf8(w,4,b,sizeof b)==9&&!strcmp(b,"Бес网"));
 CHECK(ui_utf16("Бес网😀")==6);
 winw=1200;winh=900;text_clipped(10,10,"Бес网😀",0,5);CHECK(!strcmp(last_wide_text,"Бе..."));
 text_clipped(10,10,"😀Z",0,2);CHECK(!strcmp(last_wide_text,""));
 uintptr_t old=window;window=11;int m[10]={0};
 for(int dpi=96;dpi<=192;dpi+=24){mock_dpi=dpi;fit_min_window((void*)window,m);CHECK(m[6]==(900*dpi+48)/96&&m[7]==((700*dpi+48)/96>1040?1040:(700*dpi+48)/96));fit_start_window();}
 mock_dpi=96;window=old;screen_ok=1;ui_dpi=144;winh=800;
 CHECK(wheel_nav_hit((void*)11,(150<<16)|(uint16_t)-1770));
 CHECK(!wheel_nav_hit((void*)11,(150<<16)|(uint16_t)-1400));
 CHECK(!wheel_nav_hit((void*)11,(20<<16)|(uint16_t)-1770));
 screen_ok=0;CHECK(!wheel_nav_hit((void*)11,(150<<16)|(uint16_t)-1770));ui_dpi=96;
 find_mock=0;CHECK(!instance_restore());find_mock=1;CHECK(instance_restore());post_mock=0;CHECK(!instance_restore());post_mock=1;find_mock=0;
 puts("PASS: UTF-8 metadata bounds, Cyrillic/CJK/surrogates, wide GDI clipping, DPI sizing/work-area caps, sidebar wheel hit test, best-effort window restore (mocked)");
}

extern int MS app_state_validate(void*);
extern void MS app_state_load(void),app_state_restore(void),app_state_begin(void),app_state_save(void);
extern int app_state_ready,app_state_loaded;
static void test_app_state(void){
 uintptr_t prev=window; window=11;
 int32_t valid[8]={0x31534150,-6,1,1,-1800,30,-800,800};
 CHECK(app_state_validate(valid));int32_t tmp[8];
 for(int i=0;i<8;i++){memcpy(tmp,valid,32);tmp[i]=0x7fffffff;CHECK(!app_state_validate(tmp));}
 memcpy(tmp,valid,32);tmp[6]=tmp[4];CHECK(!app_state_validate(tmp));
 app_state_load();CHECK(!app_state_loaded);app_state_restore();CHECK(!wp_set_calls);app_state_begin();app_state_save();CHECK(!app_writes);
 nav_selected=-6;frame_mode=1;mock_wp[2]=3;app_state_save();CHECK(app_writes==1&&app_has&&!memcmp(app_stored,valid,32));
 app_state_save();CHECK(app_writes==1);
 mock_wp[2]=2;mock_wp[1]=2;app_state_save();CHECK(app_writes==1);
 nav_selected=-2;app_fail=1;app_state_save();CHECK(app_writes==2&&app_stored[1]==-6);app_fail=0;app_state_save();CHECK(app_writes==3&&app_stored[1]==-2);
 wp_get_fail=1;nav_selected=-3;app_state_save();CHECK(app_writes==3);wp_get_fail=0;
 nav_selected=9;app_state_save();CHECK(app_writes==4&&app_stored[1]==-1);
 memcpy(app_stored,valid,32);nav_selected=-1;frame_mode=0;app_state_load();CHECK(app_state_loaded&&nav_selected==-6&&frame_mode==1);
 app_state_restore();CHECK(wp_set_calls==1&&mock_wp[2]==3&&!memcmp(mock_wp+7,valid+4,16));
 wp_set_fail=1;app_state_restore();CHECK(wp_set_calls==2&&main_visible);wp_set_fail=0;
 app_short=1;app_state_load();CHECK(!app_state_loaded);app_short=0;app_stored[2]=9;app_state_load();CHECK(!app_state_loaded);
 CHECK(!frame_on&&!disk_sensor_on&&!hud_visible);
 app_state_ready=app_state_loaded=app_has=0;nav_selected=-1;frame_mode=0;window=prev;
 puts("PASS: separate app state, workspace rectangle/maximize restore, static page and ETW policy, invalid/short records, failed writes and retry, no automatic capture or HUD");
}
