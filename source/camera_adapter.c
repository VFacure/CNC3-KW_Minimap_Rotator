#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "camera_adapter.h"
#include "vcache.h"
#include "kw_engine.h"
void mr_log(const char *format,...);
_Static_assert(sizeof(void*)==4,"Kanes Wrath adapter requires x86");
typedef struct {float x,y,z;} Point3;
typedef void (__cdecl *Corners)(Point3*,Point3*,Point3*,Point3*,float);
static int bound;
static int readable(const void *p,SIZE_T bytes);
static MRVCache vc={.validate=readable};
#ifdef MR_TESTING
MRVCache *mr_camera_test_cache(void){return &vc;}
#endif
/* Readable when every region the range spans is committed and readable (an object can straddle a
   page whose protection differs from the next one). */
static int readable(const void *p,SIZE_T bytes){
 if(!p)return 0;
 uintptr_t a=(uintptr_t)p,end=a+bytes;
 if(end<a)return 0;
 do{
  MEMORY_BASIC_INFORMATION m;
  if(VirtualQuery((const void*)a,&m,sizeof(m))!=sizeof(m)||m.State!=MEM_COMMIT)return 0;
  if((m.Protect&(PAGE_GUARD|PAGE_NOACCESS))||!(m.Protect&(PAGE_READONLY|PAGE_READWRITE|PAGE_WRITECOPY|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return 0;
  uintptr_t e=(uintptr_t)m.BaseAddress+m.RegionSize;
  if(e<=a)return 0;
  a=e;
 }while(a<end);
 return 1;
}
int mr_camera_bind(void){
 const BYTE *b=(const BYTE*)GetModuleHandleW(NULL);bound=0;mr_vc_reset(&vc);
 /* Sites are found by their instructions (kw_engine.c): no file hash and no fixed address. */
 const char *why;
 if(!mr_kw_bind_image((BYTE*)b,&why)){mr_log("Engine code not found in this build (%s); Kane's Wrath 1.0 to 1.3 are supported. The minimap stays as it is",why);return 0;}
 bound=1;return 1;
}
static int camera_angle(double *angle){
 if(!bound||!angle)return 0;
 /* The projection helper dereferences the display and camera-manager globals. */
 void *display=*mr_kw.display;BYTE *manager=*mr_kw.manager;
 if(!mr_vc_readable(&vc,0,display,4)||!mr_vc_readable(&vc,1,manager,0x28))return 0;
 BYTE **start=*(BYTE***)(manager+0x18),**end=*(BYTE***)(manager+0x1c);
 unsigned index=*(unsigned*)(manager+0x24);
 uintptr_t lo=(uintptr_t)start,hi=(uintptr_t)end;
 if(hi<lo||hi-lo>4096||index>=(hi-lo)/4||!mr_vc_readable(&vc,2,start,(index+1)*4)||!mr_vc_readable(&vc,3,start[index],4))return 0;
 Point3 tl,tr,br,bl;
 ((Corners)(void*)mr_kw.corners)(&tl,&tr,&br,&bl,0.0f);
 double dx=(double)tr.x-tl.x,dy=(double)tr.y-tl.y;
 if(!isfinite(dx)||!isfinite(dy)||hypot(dx,dy)<1e-6)return 0;
 /* Map pixels invert world Y. Rotate the projected camera-right vector to +X. */
 *angle=atan2(dy,dx);return 1;
}
/* Validate every MR_VCACHE_INTERVAL calls; any rejection or odd result drops the whole cache. */
int mr_camera_angle(double *angle){
 if(!bound||!angle)return 0;
 mr_vc_begin_frame(&vc);
 if(camera_angle(angle))return 1;
 mr_vc_reset(&vc);return 0;
}
