#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "kw_engine.h"
static int readable(const void *p,SIZE_T bytes){
 MEMORY_BASIC_INFORMATION m;if(!p||VirtualQuery(p,&m,sizeof(m))!=sizeof(m)||m.State!=MEM_COMMIT||(m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return 0;
 SIZE_T offset=(uintptr_t)p-(uintptr_t)m.BaseAddress;return offset<=m.RegionSize&&bytes<=m.RegionSize-offset;
}
static const BYTE *at(const BYTE *base,uintptr_t va){return base+(va-0x400000u);}
int mr_kw_bind_image(const BYTE *base){
 if(!readable(base,4096))return 0;
 const IMAGE_DOS_HEADER *dos=(const void*)base;
 if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<64||dos->e_lfanew>2048)return 0;
 const IMAGE_NT_HEADERS32 *nt=(const void*)(base+dos->e_lfanew);
 if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386||nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR32_MAGIC||nt->OptionalHeader.SizeOfImage<0x812168)return 0;
 const BYTE update[]={0x55,0x8b,0xec,0x83,0xec,0x0c};
 const BYTE corners[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x57,0x33,0xff,0x39,0x7d,0x08,0x0f,0x84,0x9f,0x00};
 const BYTE parser[]={0x55,0x8b,0xec,0x51,0x0f,0x57,0xc0};
 const BYTE number[]={0x8b,0x0d,0x64,0x21,0xc0,0x00,0x85,0xc9};
 const BYTE setter[]={0x55,0x8b,0xec,0x83,0xec,0x0c,0x33,0xc0,0x40};
 struct {uintptr_t address;const BYTE *prefix;SIZE_T size;} checks[]={{MR_KW_CAMERA_CORNERS,corners,sizeof(corners)},{MR_KW_INPUT_PARSER,parser,sizeof(parser)},{MR_KW_GET_NUMBER,number,sizeof(number)},{MR_KW_SET_VARIABLE,setter,sizeof(setter)}};
 for(unsigned i=0;i<sizeof(checks)/sizeof(checks[0]);i++)if(!readable(at(base,checks[i].address),checks[i].size)||memcmp(at(base,checks[i].address),checks[i].prefix,checks[i].size))return 0;
 for(unsigned i=0;i<2;i++){
  if(!readable(at(base,mr_kw_radar_updates[i]),sizeof(update))||memcmp(at(base,mr_kw_radar_updates[i]),update,sizeof(update)))return 0;
  const BYTE *slot=at(base,mr_kw_viewbox_slots[i]);uintptr_t target;
  if(!readable(slot,4))return 0;memcpy(&target,slot,4);
  if(target!=(uintptr_t)at(base,MR_KW_VIEWBOX_RENDERER))return 0;
 }
 for(unsigned i=0;i<12;i++){
  const BYTE *call=at(base,mr_kw_input_calls[i]);int32_t rel;
  if(!readable(call,5)||call[0]!=0xe8)return 0;memcpy(&rel,call+1,4);
  if(call+5+rel!=at(base,MR_KW_INPUT_PARSER))return 0;
 }
 return 1;
}
