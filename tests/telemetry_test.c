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
static int gpu_ok=1, array_overflow=0, net_two=0, reverse_order=0;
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
int MS PdhAddEnglishCounterA(void *q,const char *p,uint64_t u,void **h){*h=(void*)(uintptr_t)(strstr(p,"Disk Transfers/sec")?9:strstr(p,"Avg. Disk sec/Transfer")?10:strstr(p,"% Idle Time")?11:strstr(p,"Read")?(strstr(p,"(*)")?7:2):strstr(p,"Write")?(strstr(p,"(*)")?8:3):strstr(p,"GPU Engine")?4:strstr(p,"GPU Adapter")?5:6);return 0;}
int MS PdhCloseQuery(void *q){return 0;}
int MS PdhCollectQueryData(void *q){return pdh_ok?0:1;}
int MS PdhGetFormattedCounterValue(void *h,uint32_t fmt,void *unused,void *out){*(uint32_t*)out=0;*(uint64_t*)((char*)out+8)=h==(void*)2?2048*1024:512*1024;return 0;}
typedef struct { const char *name; uint32_t status; uint32_t pad; union { int64_t large; double dbl; } v; } Item;
_Static_assert(sizeof(Item)==24,"PDH item size");
_Static_assert(offsetof(Item,v)==16,"PDH item value offset");
int MS PdhGetFormattedCounterArrayA(void *h,uint32_t fmt,uint32_t *size,uint32_t *count,Item *out){
 CHECK(*size==1048576); if(array_overflow){*size=2097152;return 1;}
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
 if(h==(void*)5){CHECK(fmt==0x1400);Item a[]={ {"luid_0x0_0x1_phys_0",0,0,{.large=2LL<<30}}, {"luid_0x0_0x2_phys_0",1,0,{.large=512LL<<20}}, {"invalid",2,0,{.large=9LL<<30}} };*count=3;memcpy(out,a,sizeof(a));return 0;}
 CHECK(h==(void*)6&&fmt==0x1400);Item a[]={ {"0,_Total",0,0,{.large=99}}, {"0,0",0,0,{.large=37}}, {"0,1",1,0,{.large=72}}, {"0,2",2,0,{.large=33}}, {"_Total",0,0,{.large=99}} };*count=5;memcpy(out,a,sizeof(a));return 0;
}
int MS GetSystemTimes(uint64_t *idle,uint64_t *kernel,uint64_t *user){*idle=400ULL*tick;*kernel=600ULL*tick;*user=400ULL*tick;return cpu_ok;}
int MS GlobalMemoryStatusEx(void *p){CHECK(*(uint32_t*)p==64);((uint32_t*)p)[1]=42;((uint64_t*)p)[1]=32ULL<<30;((uint64_t*)p)[2]=18ULL<<30;return ram_ok;}
int MS GetIfTable2(Table **p){*p=calloc(1,sizeof(Table)+(net_two?sizeof(Row):0));(*p)->n=net_two?2:1;Row *r=&(*p)->row;r->luid=123;r->alias[0]='E';r->alias[1]='T';r->alias[2]='H';r->description[0]='N';r->description[1]='I';r->description[2]='C';r->flags=1;r->oper=net_up?1:2;r->type=6;r->in_octets=rx;r->out_octets=tx;r->speed_rx=1000000000ULL;r->speed_tx=100000000ULL;r->in[3]=7;r->out[3]=8;r->in[2]=9;r->out[2]=10;if(net_two){Row *s=r+1;*s=*r;s->luid=456;s->alias[0]='W';s->type=71;s->in_octets=rx*2;s->out_octets=tx*3;if(reverse_order){Row tmp=*r;*r=*s;*s=tmp;}}return 0;}
void MS FreeMibTable(void *p){free(p);}
uint64_t MS GetTickCount64(void){return tick*1000ULL;}
static int self_fail_mock;
int MS GetProcessTimes(void*p,uint64_t*c,uint64_t*e,uint64_t*k,uint64_t*u){CHECK(p==(void*)-1);*c=*e=0;*k=60000ULL*tick;*u=30000ULL*tick;return !self_fail_mock;}
int MS K32GetProcessMemoryInfo(void*p,void*buf,unsigned n){CHECK(p==(void*)-1&&n==80&&*(uint32_t*)buf==80);if(self_fail_mock)return 0;uint64_t*q=buf;q[2]=7ULL<<20;q[9]=3ULL<<20;return 1;}
int MS GetCursorPos(void*p){return 0;}
int MS ScreenToClient(void*w,void*p){return 0;}
extern int32_t self_cpu_bp,self_ws_mib,self_private_mib,instrument_records[128][8],inspect_x,inspect_y,disk_sensor_on;
extern void MS graph_stats(const int32_t*,int32_t*);
extern int32_t MS graph_pick(const int32_t*,unsigned,unsigned);
static void test_stats(void){int32_t a[120],v[4];for(int i=0;i<120;i++)a[i]=-1;graph_stats(a,v);CHECK(v[0]==-1&&v[1]==-1&&v[2]==-1&&v[3]==0);a[119]=2147483647;a[0]=0;a[1]=2147483647;graph_stats(a,v);CHECK(v[0]==0&&v[1]==1431655764&&v[2]==2147483647&&v[3]==3);CHECK(graph_pick(a,0,119)==2147483647&&graph_pick(a,1,119)==0&&graph_pick(a,2,119)==2147483647&&graph_pick(a,3,119)==-1&&graph_pick(a,120,0)==-1);puts("PASS: graph statistics, missing values, wide sum, ring inspector wrap");}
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
 if(ms==0xffffffffU)return 0;
 CHECK(!lock_held&&ms==1000);
 ++waits;
 if(waits==1){CHECK(snapshot_ready&&published_generation==0);CHECK(refresh_snapshot()==1);CHECK(refresh_snapshot()==0);pause_generation=1;}
 if(waits==2){CHECK(published_generation==0);CHECK(refresh_snapshot()==0);pause_generation=2;}
 if(waits==3){CHECK(published_generation==2);lock_busy=1;CHECK(refresh_snapshot()==0);lock_busy=0;CHECK(refresh_snapshot()==1);CHECK(render_snapshot[1]==sample_count);return 0;}
 ++tick;rx+=1024*1024;tx+=256*1024;return 258;
}
typedef struct {int32_t kind,a,b,seen;char key[96];int32_t hist[2][120];uint64_t rx,tx,ms;uint32_t seq,pad;char name[96];int32_t capacity,attempted;char reserved[8];} Device;
_Static_assert(sizeof(Device)==1216,"registry ABI");
extern Device registry_records[128];extern uint32_t registry_count,registry_overflow;
extern Device *MS registry_get(int,const char*);
static Device *find_dev(int kind,const char* key){for(unsigned i=0;i<registry_count;i++)if(registry_records[i].kind==kind&&!strcmp(registry_records[i].key,key))return &registry_records[i];CHECK(0);return NULL;}
/* DXGI vtable mocks; deliberately reversed enumeration vs PDH. */
typedef struct { void **vt; unsigned index; } Com;
static int dxgi_fail, dxgi_releases, storage_fail, disk_handles, mock_software;
static uint32_t MS mock_release(Com *p){++dxgi_releases;return 0;}
static void *adapter_vt[11];static Com adapters[2]={{adapter_vt,0},{adapter_vt,1}};
static int MS mock_enum(Com *p,uint32_t index,Com **out){if(index>=2)return (int)0x887A0002;*out=&adapters[index];return 0;}
static int MS mock_desc(Com *p,void *out){memset(out,0,312);const char *name=p->index?"Mock GPU A":"Mock GPU B";for(unsigned i=0;name[i];i++)((uint16_t*)out)[i]=name[i];*(uint64_t*)((char*)out+272)=(p->index?8ULL:4ULL)<<30;*(uint64_t*)((char*)out+296)=p->index?1:2;*(uint32_t*)((char*)out+304)=(p->index&&mock_software)?2:0;return 0;}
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
static int fail_bitmap;
void *MS CreateFontA(int a,int b,int c,int d,int e,int f,int g,int h,int i,int j,int k,int l,int m,const char*n){return (void*)1;}
int MS DeleteObject(void *p){return 1;}
void *MS SelectObject(void *d,void *o){return (void*)1;}
uint32_t MS SetDCBrushColor(void *d,uint32_t c){return c;}
int MS PatBlt(void *d,int x,int y,int w,int h,uint32_t op){CHECK(x>=0&&y>=0&&w>=0&&h>=0&&x+w<=(int)winw&&y+h<=(int)winh);++paint_rects;return 1;}
uint32_t MS SetTextColor(void *d,uint32_t c){return c;}
int MS lstrlenA(const char *s){return strlen(s);}
int MS TextOutA(void *d,int x,int y,const char*s,int n){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh&&n>=0&&n<128);CHECK((int)strlen(s)==n);++paint_texts;return 1;}
void *MS CreateCompatibleDC(void *d){++dc_allocs;return (void*)1;}
void *MS CreateCompatibleBitmap(void *d,int w,int h){CHECK(w>0&&h>0);++bitmap_allocs;return fail_bitmap?NULL:(void*)1;}
int MS SaveDC(void *d){return 1;}
void *MS GetStockObject(int n){return (void*)1;}
int MS SetBkMode(void *d,int m){return 1;}
int MS RestoreDC(void *d,int n){return 1;}
int MS BitBlt(void *d,int x,int y,int w,int h,void*s,int sx,int sy,uint32_t op){++paint_blits;return 1;}
int MS DeleteDC(void *d){++dc_frees;return 1;}
uint32_t MS SetDCPenColor(void *d,uint32_t c){return c;}
int MS MoveToEx(void *d,int x,int y,void *p){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh);return 1;}
int MS SetPixelV(void *d,int x,int y,uint32_t c){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh);return 1;}
int MS LineTo(void *d,int x,int y){CHECK(x>=0&&y>=0&&x<(int)winw&&y<(int)winh);++paint_lines;return 1;}
void *MS CreatePen(int style,int w,uint32_t c){return (void*)1;}
extern int32_t nav_selected,nav_thread_id,nav_matrix_ids[64],nav_matrix_count,nav_matrix_top,nav_cellw,nav_cellh,nav_count,nav_pos;
extern int32_t nav_core_total,ui_dpi;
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
static void step(void){++tick;rx+=1024*1024;tx+=256*1024;sample_all();}
/* Variable-length records, duplicate NUMA IDs, split L1 and multiple caches. */
extern void MS init_topology(void), sample_cpu_extra(void), sample_memory_extra(void);
extern int MS parse_topology(void*,uint32_t);
extern uint32_t topo_valid,topo_counts[9];
extern int32_t cpu_mhz,cpu_max_mhz,uptime_min,mem_extra[8];
static unsigned char topo_fixture[1024];
static unsigned topo_n;
static int topology_fail,frequency_fail,performance_fail;
static void record(unsigned kind,unsigned size,unsigned flags,unsigned cache_kib){
 CHECK(topo_n+size<=sizeof topo_fixture);unsigned char *p=topo_fixture+topo_n;memset(p,0,size);memcpy(p,&kind,4);memcpy(p+4,&size,4);memcpy(p+8,&flags,4);unsigned bytes=cache_kib*1024;memcpy(p+12,&bytes,4);topo_n+=size;
}
int MS GetLogicalProcessorInformationEx(unsigned kind,void*buf,unsigned*size){CHECK(kind==65535);if(!buf){*size=topo_n;return 0;}CHECK(*size>=topo_n);if(topology_fail)return 0;memcpy(buf,topo_fixture,topo_n);*size=topo_n;return 1;}
int MS CallNtPowerInformation(unsigned kind,void*input,unsigned inlen,void*output,unsigned len){CHECK(kind==11&&!input&&!inlen&&len==nav_core_total*24);if(frequency_fail)return -1;uint32_t*p=output;for(unsigned i=0;i<len/24;i++){p[6*i]=i;p[6*i+1]=4000;p[6*i+2]=2000+i*100;}return 0;}
int MS K32GetPerformanceInfo(void*output,unsigned len){CHECK(len==104&&*(uint32_t*)output==104);if(performance_fail)return 0;uint64_t*p=output;memset(p,0,len);p[1]=4096;p[2]=8192;p[6]=1024;p[8]=512;p[9]=256;p[10]=4096;uint32_t*q=output;q[22]=777;q[23]=88;q[24]=999;return 1;}
static void test_topology(void){
 topo_n=0;record(0,48,0,0);record(0,48,1,0);record(1,48,7,0);record(6,48,7,0);record(1,48,12,0);record(2,56,1,32);record(2,56,1,32);record(2,56,2,512);record(2,56,3,32768);record(3,48,0,0);record(4,80,65536,0);record(5,48,0,0);
 nav_core_total=3;init_topology();CHECK(topo_valid==1);CHECK(topo_counts[0]==2&&topo_counts[1]==1&&topo_counts[2]==1&&topo_counts[3]==2&&topo_counts[4]==1&&topo_counts[5]==1&&topo_counts[6]==64&&topo_counts[7]==512&&topo_counts[8]==32768);
 topo_fixture[48+8]=0;init_topology();CHECK(topo_valid&&topo_counts[1]==0);topo_fixture[48+8]=1;init_topology();CHECK(topo_counts[1]==1);
 sample_cpu_extra();CHECK(cpu_mhz==2100&&cpu_max_mhz==4000);frequency_fail=1;sample_cpu_extra();CHECK(cpu_mhz==-1&&cpu_max_mhz==-1);frequency_fail=0;
 topo_counts[4]=2;sample_cpu_extra();CHECK(cpu_mhz==-1);topo_counts[4]=1;
 CHECK(!parse_topology(topo_fixture,topo_n-1)&&!topo_valid);CHECK(!parse_topology(topo_fixture,7));topology_fail=1;init_topology();CHECK(!topo_valid);topology_fail=0;init_topology();CHECK(topo_valid);
 sample_memory_extra();CHECK(mem_extra[0]==16&&mem_extra[1]==32&&mem_extra[2]==4&&mem_extra[3]==2&&mem_extra[4]==1&&mem_extra[5]==88&&mem_extra[6]==999&&mem_extra[7]==777);performance_fail=1;sample_memory_extra();for(int i=0;i<8;i++)CHECK(mem_extra[i]==-1);performance_fail=0;
 puts("PASS: topology record bounds, SMT, unique NUMA, aggregate caches, group guard, reported clock and performance information");
}
static void test_new_sensors(void);
static void test_background(void);
static void test_frames(void);
int main(void){
 test_topology();test_stats();test_new_sensors();test_background();test_frames();
 init_telemetry(); CHECK(history[0][119]==-1); step();
 CHECK(values[0]==-1&&values[1]==42&&values[2]==-1&&values[4]==-1&&values[6]==80&&values[7]==-1);
 step(); CHECK(values[0]==60&&values[1]==42&&values[2]==2048&&values[3]==512&&values[4]==1024&&values[5]==256&&values[6]==80);
 CHECK(values[7]==61&&values[8]==2560&&core_count==3&&core_values[0]==37&&core_values[1]==72&&core_values[2]==-1);
 CHECK(registry_count==8);Device *gpu=find_dev(4,"luid_0x0_0x1_phys_0"),*gpu2=find_dev(4,"luid_0x0_0x2_phys_0"),*disk=find_dev(2,"0 C:"),*net=find_dev(3,"000000000000007B"),*core=find_dev(1,"0,0");
 CHECK(self_cpu_bp==30&&self_ws_mib==7&&self_private_mib==3);
 CHECK(instrument_records[disk-registry_records][0]==123&&instrument_records[disk-registry_records][1]==2500&&instrument_records[disk-registry_records][2]==25);
 CHECK(instrument_records[net-registry_records][0]==1000&&instrument_records[net-registry_records][1]==100&&instrument_records[net-registry_records][4]==7&&instrument_records[net-registry_records][5]==8&&instrument_records[net-registry_records][6]==9&&instrument_records[net-registry_records][7]==10);
 self_fail_mock=1;
 CHECK(instrument_records[gpu-registry_records][0]==61&&instrument_records[gpu-registry_records][2]==18&&instrument_records[gpu-registry_records][1]==33&&instrument_records[gpu-registry_records][3]==2&&instrument_records[gpu-registry_records][4]==3&&instrument_records[gpu-registry_records][5]==4&&instrument_records[gpu2-registry_records][1]==-1);
 CHECK(gpu->a==61&&gpu->b==2048&&gpu2->a==52&&gpu2->b==512);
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
 shutdown_telemetry();puts("PASS: ABI offsets, CPU deltas, RAM, PDH rates, network rates/reset, battery, GPU grouping and status, VRAM, core filtering, memory amounts, overflow, failure/recovery, ring wrap");
 next_slot=0;sample_count=0;pause_generation=0;worker_generation=0;CHECK(worker_main(NULL)==0);CHECK(waits==3&&sample_count==3&&next_slot==3);CHECK(history[0][1]==-1&&history[0][2]==-1);CHECK(!lock_held);test_explorer();test_dense();test_hover_cache();CHECK(find_dev(4,"luid_0x0_0x1_phys_0")==gpu);CHECK(registry_get(4,"luid_0x0_0x1_phys_0")==gpu);
 init_telemetry();net_two=1;step();Device *wifi=find_dev(3,"00000000000001C8");CHECK(wifi->a==-1);reverse_order=1;step();CHECK(wifi->a==2048&&wifi->b==768&&net->a==1024&&net->b==256);net_two=0;step();CHECK(wifi->seen==0&&wifi->a==-1&&net->a==1024);shutdown_telemetry();
 puts("PASS: self overhead, disk IOPS/latency/active time, network link/totals/errors and missing data");
 puts("PASS: multiple network devices, reorder, removal and independent baselines; DXGI reversed enumeration, numeric LUID join, disk metadata");
 mock_software=1;init_telemetry();sample_count=0;step();step();CHECK((*(uint32_t*)gpu->reserved&2)&&values[8]==512&&values[7]==52);
 disk_sensor_on=1;step();CHECK(instrument_records[disk-registry_records][3]==44);int temp_handles=disk_handles;step();CHECK(disk_handles==temp_handles&&instrument_records[disk-registry_records][3]==44);disk_sensor_on=0;step();CHECK(instrument_records[disk-registry_records][3]==-1);puts("PASS: opt-in disk sensor sampling, cached sample and disable");shutdown_telemetry();puts("PASS: DXGI software flag propagated and excluded from aggregates");
 for(unsigned i=registry_count;i<128;i++){char k[32];snprintf(k,sizeof k,"test-%u",i);CHECK(registry_get(2,k)!=NULL);}CHECK(registry_count==128);CHECK(!registry_get(2,"overflow")&&registry_overflow==1);CHECK(registry_get(2,"0 C:")==disk);puts("PASS: stable device registry, per-device rates, adapter grouping, independent histories, missing gaps, capacity bounds");puts("PASS: worker control flow, publication, pause/resume gap, snapshot generation, non-blocking UI refresh (mocked wait/lock)");return 0;
}
/* Optional vendor DLL: deterministic MS ABI callbacks. */
extern void MS init_sensors(void),shutdown_sensors(void),sample_sensors(void);
extern int32_t sensor_values[6],sensor_history[2][120];
extern void MS publish_sample(void);
extern int MS parse_disk_temperature(void*,unsigned),query_disk_temperature(const char*);
static int nvml_present,nvml_init_fail,nvml_temp_fail,nvml_missing_fan,nvml_shutdowns,nvml_frees;
static int MS nv_init(void){return nvml_init_fail;}
static int MS nv_shutdown(void){++nvml_shutdowns;return 0;}
static int MS nv_count(unsigned *n){*n=1;return 0;}
static int MS nv_handle(unsigned i,void **h){CHECK(!i);*h=(void*)123;return 0;}
static int MS nv_temp(void*h,unsigned sensor,unsigned*v){CHECK(h==(void*)123&&!sensor);*v=69;return nvml_temp_fail;}
static int MS nv_power(void*h,unsigned*v){CHECK(h==(void*)123);*v=315000;return 0;}
static int MS nv_clock(void*h,unsigned type,unsigned*v){CHECK(h==(void*)123&&(type==0||type==2));*v=type?9751:1815;return 0;}
static int MS nv_fan(void*h,unsigned*v){CHECK(h==(void*)123);*v=52;return 0;}
void *MS LoadLibraryExA(const char*n,void*h,unsigned flags){CHECK(!strcmp(n,"nvml.dll")&&!h&&flags==0x800);return nvml_present?(void*)1234:0;}
void *MS GetProcAddress(void*h,const char*n){CHECK(h==(void*)1234);if(!strcmp(n,"nvmlInit_v2"))return nv_init;if(!strcmp(n,"nvmlShutdown"))return nv_shutdown;if(!strcmp(n,"nvmlDeviceGetCount_v2"))return nv_count;if(!strcmp(n,"nvmlDeviceGetHandleByIndex_v2"))return nv_handle;if(!strcmp(n,"nvmlDeviceGetTemperature"))return nv_temp;if(!strcmp(n,"nvmlDeviceGetPowerUsage"))return nv_power;if(!strcmp(n,"nvmlDeviceGetClockInfo"))return nv_clock;if(!strcmp(n,"nvmlDeviceGetFanSpeed"))return nvml_missing_fan?0:nv_fan;return 0;}
int MS FreeLibrary(void*h){CHECK(h==(void*)1234);++nvml_frees;return 1;}
static void test_new_sensors(void){
 init_sensors();sample_sensors();for(int i=0;i<6;i++)CHECK(sensor_values[i]==-1);shutdown_sensors();
 nvml_present=1;nvml_init_fail=1;init_sensors();sample_sensors();CHECK(sensor_values[0]==-1&&nvml_frees==1);nvml_init_fail=0;
 nvml_missing_fan=1;init_sensors();sample_sensors();CHECK(sensor_values[0]==1&&sensor_values[1]==69&&sensor_values[2]==315000&&sensor_values[3]==1815&&sensor_values[4]==9751&&sensor_values[5]==-1);
 nvml_temp_fail=1;sample_sensors();CHECK(sensor_values[1]==-1&&sensor_values[2]==315000);unsigned saved_slot=next_slot,saved_count=sample_count;publish_sample();CHECK(sensor_history[0][saved_slot]==-1&&sensor_history[1][saved_slot]==315);next_slot=saved_slot;sample_count=saved_count;shutdown_sensors();CHECK(nvml_shutdowns==1&&nvml_frees==2);nvml_present=0;
 unsigned char b[64]={0};*(uint32_t*)(b+4)=56;*(uint16_t*)(b+12)=2;*(uint16_t*)(b+24)=1;*(int16_t*)(b+26)=70;*(uint16_t*)(b+40)=0;*(int16_t*)(b+42)=42;
 CHECK(parse_disk_temperature(b,56)==42);CHECK(parse_disk_temperature(b,39)==-1);CHECK(parse_disk_temperature(b,55)==-1);*(int16_t*)(b+42)=-32768;CHECK(parse_disk_temperature(b,56)==-1);*(int16_t*)(b+42)=151;CHECK(parse_disk_temperature(b,56)==-1);*(uint16_t*)(b+12)=99;CHECK(parse_disk_temperature(b,56)==-1);CHECK(query_disk_temperature("_Total")==-1);CHECK(query_disk_temperature("0oops")==-1);CHECK(query_disk_temperature("0 C:")==44);disk_handles=0;
 puts("PASS: optional NVML load/init/partial failure/shutdown; bounded disk temperature descriptor parser");
}
/* Window lifecycle and HUD layout with mock Win32. No claims about compositor behavior. */
extern void MS init_background(void),cleanup_background(void),toggle_background(void),toggle_hud(void),hud_cycle_preset(void),hud_cycle_alpha(void),hud_cycle_corner(void),hud_draw(void);
extern int32_t hud_visible,hud_preset,hud_alpha,hud_corner,hotkey_mask,tray_ready;
extern uintptr_t hud_window,window;
static int tray_fail,main_visible=1,hud_mock_visible,hotkeys,unregistered,tray_adds,tray_deletes,overlay_destroyed,overlay_h,overlay_x,overlay_y,alpha_flags,alpha_value;
uint32_t MS RegisterWindowMessageA(const char*n){CHECK(!strcmp(n,"TaskbarCreated"));return 0xc101;}
void* MS LoadIconA(void*h,uintptr_t i){CHECK(i==101||(!h&&i==32512));return (void*)2;}
int MS Shell_NotifyIconA(unsigned msg,void*data){unsigned char*p=data;CHECK(*(uint32_t*)p==528);if(!msg){++tray_adds;CHECK(*(uint32_t*)(p+16)==1&&*(uint32_t*)(p+24)==0x8001);CHECK(!strcmp((char*)p+40,"ProcScope"));return !tray_fail;}CHECK(msg==2);++tray_deletes;return 1;}
int MS RegisterHotKey(void*w,int id,unsigned mod,unsigned key){CHECK(w==(void*)11&&id>=1&&id<=5&&mod==0x4006);++hotkeys;return id!=3;}
int MS UnregisterHotKey(void*w,int id){CHECK(w==(void*)11&&id>=1&&id<=5);++unregistered;return 1;}
int MS IsWindowVisible(void*w){return w==(void*)11?main_visible:hud_mock_visible;}
int MS ShowWindow(void*w,int cmd){if(w==(void*)11){main_visible=!!cmd;}else{CHECK(w==(void*)22&&(cmd==0||cmd==4));hud_mock_visible=!!cmd;}return 1;}
int MS SetForegroundWindow(void*w){CHECK(w==(void*)11);return 1;}
void* MS GetForegroundWindow(void){return (void*)99;}
void* MS MonitorFromWindow(void*w,unsigned flags){CHECK(w==(void*)99&&flags==1);return (void*)3;}
int MS GetMonitorInfoA(void*m,int*p){CHECK(m==(void*)3&&p[0]==40);p[1]=p[5]=-1920;p[2]=p[6]=0;p[3]=p[7]=0;p[4]=1080;p[8]=1040;return 1;}
unsigned short MS RegisterClassExA(void*p){CHECK(*(unsigned*)p==80);return 1;}
void* MS CreateWindowExA(unsigned ex,const char*c,const char*t,unsigned style,int x,int y,int w,int h,void*parent,void*menu,void*instance,void*param){CHECK(ex==0x080800a8&&style==0x80000000&&!parent&&!menu&&!param);return (void*)22;}
int MS SetWindowPos(void*w,void*after,int x,int y,int width,int height,unsigned flags){CHECK(w==(void*)22&&after==(void*)-1&&width>=270&&width<=720&&flags==16);overlay_x=x;overlay_y=y;overlay_h=height;return 1;}
int MS SetLayeredWindowAttributes(void*w,unsigned c,unsigned a,unsigned flags){CHECK(w==(void*)22);alpha_flags=flags;alpha_value=a;return 1;}
int MS InvalidateRect(void*w,void*r,int erase){CHECK((w==(void*)11||w==(void*)22)&&!r&&!erase);return 1;}
int MS DestroyWindow(void*w){if(w==(void*)22)++overlay_destroyed;return 1;}
void* MS CreatePopupMenu(void){return (void*)4;}
int MS AppendMenuA(void*m,unsigned f,uintptr_t i,const char*n){return 1;}
unsigned MS TrackPopupMenu(void*m,unsigned f,int x,int y,int r,void*w,void*p){return 0;}
int MS DestroyMenu(void*m){return 1;}
int MS PostMessageA(void*w,unsigned m,uintptr_t wp,uintptr_t lp){return 1;}
void* MS BeginPaint(void*w,void*p){return (void*)1;}
int MS EndPaint(void*w,void*p){return 1;}
intptr_t MS DefWindowProcA(void*w,unsigned m,uintptr_t wp,uintptr_t lp){return 0;}
extern int32_t hud_mask,hud_scale,hud_monitor_index,hud_offset_x,hud_offset_y,close_to_tray,studio_status;
extern uint32_t profile[10];
extern int MS profile_validate(void*),studio_click(int,int);
extern void MS profile_load(void),profile_save(void),render_studio(void);
static unsigned stored[10]; static int has_profile, save_fail;
int MS RegGetValueA(uintptr_t key,const char *sub,const char *name,unsigned flags,void *type,void *data,unsigned *size){CHECK(key==0xffffffff80000001ULL&&!strcmp(sub,"Software\\ProcScope")&&!strcmp(name,"OverlayProfileV1")&&flags==8&&*size==40);if(!has_profile)return 2;memcpy(data,stored,40);return 0;}
int MS RegSetKeyValueA(uintptr_t key,const char *sub,const char *name,unsigned type,void *data,unsigned size){CHECK(key==0xffffffff80000001ULL&&type==3&&size==40);if(save_fail)return 5;memcpy(stored,data,40);has_profile=1;return 0;}
typedef int (MS *monitor_cb)(void*,void*,void*,void*);
int MS EnumDisplayMonitors(void*d,void*r,monitor_cb cb,void*p){CHECK(!d&&!r&&!p);CHECK(cb((void*)3,NULL,NULL,NULL));return 1;}
extern int32_t studio_map_x,studio_map_y,studio_map_w,studio_map_h,studio_dragging;
extern void MS studio_drag(int,int);
static void test_background(void){
 window=11;winw=1020;winh=750;tray_fail=1;init_background();CHECK(!tray_ready&&hotkeys==5&&hotkey_mask==27);toggle_background();CHECK(main_visible);cleanup_background();
 tray_fail=0;init_background();CHECK(tray_ready);toggle_background();CHECK(!main_visible);toggle_background();CHECK(main_visible);toggle_hud();CHECK(hud_visible&&hud_mock_visible&&overlay_h==278&&overlay_x==-1908&&overlay_y==12&&alpha_flags==2&&alpha_value==210);hud_draw();
 hud_cycle_preset();CHECK(hud_preset==3&&overlay_h==374);hud_draw();hud_cycle_preset();CHECK(hud_preset==0&&overlay_h==86);hud_draw();hud_cycle_preset();CHECK(hud_preset==1&&overlay_h==134);hud_draw();
 hud_cycle_corner();CHECK(hud_corner==1&&overlay_x==-372);hud_cycle_corner();CHECK(hud_corner==2&&overlay_y==934);hud_cycle_alpha();CHECK(hud_alpha==0&&alpha_flags==1);hud_cycle_alpha();CHECK(hud_alpha==255&&alpha_flags==2);toggle_hud();CHECK(!hud_visible&&!hud_mock_visible);cleanup_background();CHECK(!hud_window&&overlay_destroyed==1&&tray_deletes==2&&unregistered==10);window=0;
 CHECK(profile_validate(profile));unsigned tmp[10];memcpy(tmp,profile,40);tmp[2]=0;CHECK(!profile_validate(tmp));tmp[2]=3;tmp[5]=201;CHECK(!profile_validate(tmp));
 window=11;CHECK(studio_click(455,374));CHECK(hud_preset==2&&hud_mask==511&&hud_scale==100);CHECK(studio_click(455,164));CHECK(hud_scale==125);CHECK(studio_click(305,442));CHECK(hud_mask==510);CHECK(studio_click(305,374));CHECK(studio_status==1&&has_profile);hud_scale=75;profile_load();CHECK(hud_scale==125&&hud_mask==510);save_fail=1;profile_save();CHECK(studio_status==2);save_fail=0;stored[5]=999;profile_load();CHECK(hud_scale==125);has_profile=0;
 CHECK(studio_click(455,374));CHECK(studio_click(305,164));CHECK(hud_mask==16383);render_studio();CHECK(studio_click(305,248));CHECK(hud_monitor_index==1);CHECK(studio_click(305,290));CHECK(hud_offset_x==24);CHECK(studio_click(455,248));CHECK(close_to_tray==1);render_studio();CHECK(studio_click(studio_map_x+studio_map_w-1,studio_map_y+studio_map_h-1));CHECK(hud_corner==0&&hud_offset_x>1000&&hud_offset_y>500);render_studio();CHECK(studio_click(455,374)); CHECK(studio_click(586,198));CHECK(hud_scale==200);studio_drag(458,198);CHECK(hud_scale==75);studio_dragging=0;winw=1800;winh=1000;render_studio();CHECK(studio_map_x==990&&studio_map_w>400&&studio_map_h>200);CHECK(studio_click(studio_map_x,studio_map_y));studio_drag(studio_map_x+studio_map_w-1,studio_map_y+studio_map_h-1);CHECK(hud_offset_x>1000&&hud_offset_y>500);studio_dragging=0;CHECK(studio_click(455,374));window=0;
 puts("PASS: tray fallback, hotkey registration, HUD lifecycle, four presets, negative monitor coordinates and alpha modes (mocked Win32)");
 puts("PASS: studio controls, custom metrics, profile validation, load/save failure, monitor index and offset, full preview geometry");
}

/* ETW layout mocks; no actual OS event delivery tested. */
extern int MS frame_buffer(void*);
extern void MS frame_start(void),frame_stop(void),frame_event(void*),frame_stats(unsigned,unsigned*),frame_accept(uint64_t,uint64_t);
extern int MS frame_refresh(void);
extern uint64_t frame_freq,frame_chain,frame_last;
extern uint32_t frame_pid,frame_on,frame_count,frame_head,frame_samples[512],frame_error,frame_lost,frame_plot_count;
extern int32_t frame_rate,frame_ms,frame_low;
extern unsigned frame_source,frame_source_ui,frame_mode,frame_kernel_seen,frame_dxgi_seen,frame_kernel_error,frame_dxgi_error;
extern void MS frame_cycle_mode(void);
extern const char* MS frame_format(void);
static unsigned etw_fail,etw_close,etw_stop,etw_pid=42,etw_loss;
static uint64_t etw_qpc=1000000;
uint32_t MS GetCurrentProcessId(void){return 123;}
uint32_t MS GetLastError(void){return 5;}
int MS QueryPerformanceFrequency(uint64_t*p){*p=1000000;return 1;}
int MS QueryPerformanceCounter(uint64_t*p){*p=etw_qpc;return 1;}
uint32_t MS GetWindowThreadProcessId(void*w,uint32_t*p){*p=etw_pid;return 1;}
uint32_t MS StartTraceA(uint64_t*h,const char*n,unsigned*p){CHECK(!strcmp(n,"ProcScope-Frames-123")&&p[0]==256&&p[10]==1&&p[11]==0x20000&&p[16]==0x100&&p[29]==120);if(etw_fail==1)return 5;*h=77;return 0;}
uint64_t MS OpenTraceA(unsigned char*p){CHECK(!strcmp(*(char**)(p+8),"ProcScope-Frames-123")&&*(unsigned*)(p+28)==0x10001100&&*(void**)(p+432)&&*(void**)(p+408));return etw_fail==2?UINT64_MAX:88;}
uint32_t MS EnableTraceEx2(uint64_t h,unsigned*g,unsigned code,unsigned level,uint64_t any,uint64_t all,unsigned timeout,void*p){CHECK(h==77&&code==1&&level==5&&!all&&!timeout&&!p);if(g[0]==0xca11c036){CHECK(any==2);return (etw_fail==3||etw_fail==4)?5:0;}CHECK(g[0]==0x802ec45a&&g[1]==0x4b831e99&&g[2]==0xc9872099&&g[3]==0x9dba7782&&any==0x08000000);return (etw_fail==3||etw_fail==5)?5:0;}
uint32_t MS ProcessTrace(uint64_t*h,unsigned n,void*s,void*e){CHECK(*h==88&&n==1&&!s&&!e);return 0;}
uint32_t MS CloseTrace(uint64_t h){CHECK(h==88);etw_close++;return 0;}
uint32_t MS ControlTraceA(uint64_t h,const char*n,unsigned*p,unsigned code){CHECK(h==77&&!n&&(code==0||code==1));if(code)etw_stop++;else p[22]=etw_loss;return 0;}
static void emit_frame(unsigned pid,uint64_t ts,uint64_t chain,int flags,int bits,int len,int id){unsigned char rec[112]={0},payload[24]={0};*(uint16_t*)(rec+4)=bits==32?0x20:0x40;*(unsigned*)(rec+12)=pid;*(uint64_t*)(rec+16)=ts;unsigned g[]={0xca11c036,0x4a2d0102,0x3cf0ada6,0xc9d3d5fe};memcpy(rec+24,g,16);*(uint16_t*)(rec+40)=id;*(uint16_t*)(rec+86)=len;*(void**)(rec+96)=payload;*(uint64_t*)payload=chain;*(unsigned*)(payload+bits/8)=flags;frame_event(rec);}
static void emit_kernel(unsigned pid,unsigned tid,uint64_t ts,int id,int version,int task){unsigned char rec[112]={0};unsigned g[]={0x802ec45a,0x4b831e99,0xc9872099,0x9dba7782};*(unsigned*)(rec+8)=tid;*(unsigned*)(rec+12)=pid;*(uint64_t*)(rec+16)=ts;memcpy(rec+24,g,16);*(uint16_t*)(rec+40)=id;rec[42]=version;*(uint16_t*)(rec+46)=task;frame_event(rec);}
static void test_frames(void){
 pause_generation=0; for(int i=1;i<=3;i++){etw_fail=i;frame_start();CHECK(!frame_on&&frame_error==5);}CHECK(etw_stop==2&&etw_close==1);etw_fail=0;frame_start();CHECK(frame_on&&!frame_error);frame_refresh();CHECK(frame_pid==42&&frame_rate==-1);
 emit_frame(42,1000000,1234,0,64,12,42);CHECK(frame_chain==1234&&frame_count==0);
 emit_frame(99,1001000,1234,0,64,12,42);emit_frame(42,1002000,999,0,64,12,42);emit_frame(42,1003000,1234,1,64,12,42);emit_frame(42,1003000,1234,0,64,4,42);emit_frame(42,1003000,1234,0,64,12,43);CHECK(frame_count==0);
 for(int i=1;i<=600;i++)emit_frame(42,1000000+i*4167ULL,1234,0,64,12,42);
 CHECK(frame_count==512&&frame_head==88&&frame_samples[0]==4167);etw_qpc=1000000+600*4167ULL;frame_refresh();CHECK(frame_rate==240&&frame_ms==4167&&frame_low==240&&frame_plot_count==120);
 etw_qpc+=4000000;frame_refresh();CHECK(frame_rate==-1&&!frame_plot_count);
 etw_pid=55;frame_refresh();CHECK(frame_pid==55&&!frame_count);emit_frame(55,etw_qpc,234,0,32,8,42);emit_frame(55,etw_qpc+10000,234,0,32,8,42);CHECK(frame_count==1&&frame_samples[0]==10000);
 pause_generation=1;emit_frame(55,etw_qpc+20000,234,0,32,8,42);CHECK(frame_count==1);pause_generation=2;emit_frame(55,etw_qpc+30000,234,0,32,8,42);CHECK(frame_count==0);
 unsigned a[100];for(int i=0;i<100;i++)a[i]=4000;a[99]=20000;frame_stats(100,a);CHECK(frame_rate==240&&frame_ms==4160&&frame_low==50);frame_stats(1,a);CHECK(frame_rate==-1&&frame_low==-1);
 etw_loss=1;tick+=2;frame_buffer(NULL);frame_refresh();CHECK(frame_lost&&frame_rate==-1);etw_loss=0;frame_stop();CHECK(!frame_on&&frame_rate==-1&&etw_stop==3&&etw_close==2);pause_generation=0;
 /* One-provider failure is not fatal. Forced kernel mode has honest unavailable state. */
 etw_fail=5;frame_start();CHECK(frame_on&&frame_kernel_error==5&&!frame_dxgi_error);frame_cycle_mode();CHECK(strstr(frame_format(),"UNAVAILABLE"));frame_cycle_mode();frame_stop();
 etw_fail=4;frame_start();CHECK(frame_on&&frame_dxgi_error==5&&!frame_kernel_error);frame_refresh();CHECK(frame_pid==55);emit_kernel(55,1,etw_qpc,184,1,0x6b);CHECK(frame_source==2);frame_stop();
 etw_fail=0;frame_start();frame_refresh();CHECK(!frame_source&&frame_pid==55);
 uint64_t start=etw_qpc+100000;
 emit_kernel(99,7,start,184,1,0x6b);emit_kernel(55,7,start,184,2,0x6b);emit_kernel(55,7,start,183,1,0x6b);emit_kernel(55,7,start,184,1,0x6c);emit_kernel(55,0,start,184,1,0x6b);CHECK(!frame_source&&!frame_kernel_seen);
 emit_kernel(55,7,start,184,1,0x6b);emit_kernel(55,8,start+1000,184,1,0x6b);CHECK(frame_source==2&&frame_chain==7&&!frame_count&&frame_kernel_seen==2);
 for(int i=1;i<=240;i++)emit_kernel(55,7,start+i*4167ULL,184,1,0x6b);
 etw_qpc=start+240*4167ULL;frame_refresh();CHECK(frame_source_ui==2&&frame_rate==240&&frame_ms==4167&&frame_low==240&&strstr(frame_format(),"KERNEL"));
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
 puts("PASS: dual-provider failure isolation, modern DxgKrnl descriptor/PID/thread filtering, 240 events/s, source isolation, AUTO fallback and forced kernel (mocked)");
 puts("PASS: opt-in ETW session failure/cleanup, DXGI event filtering (32/64-bit), single-chain 512-ring wrap, staleness, PID switch, pause, loss, mean and 1% low (mocked)");
}
