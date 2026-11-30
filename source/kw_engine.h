#ifndef MR_KW_ENGINE_H
#define MR_KW_ENGINE_H
#include <windows.h>
#include <stdint.h>
#define MR_KW_CAMERA_CORNERS 0x4a6137u
#define MR_KW_DISPLAY 0xc060e8u
#define MR_KW_CAMERA_MANAGER 0xc0ea7cu
#define MR_KW_GET_NUMBER 0x96b2f3u
#define MR_KW_SET_VARIABLE 0x874128u
#define MR_KW_INPUT_PARSER 0x99e819u
#define MR_KW_TACTICAL_GADGET 0xadea04u
#define MR_KW_META_GADGET 0xae11acu
#define MR_KW_VIEWBOX_RENDERER 0x9a01f6u
static const uintptr_t mr_kw_radar_updates[]={0x976b74u,0x98360bu};
static const uintptr_t mr_kw_viewbox_slots[]={0xadf6a8u,0xae148cu};
static const uintptr_t mr_kw_input_calls[]={0x98d903u,0x98d97du,0x98da07u,0x98da2du,0x98dab7u,0x98daddu,0x99e946u,0x99e9c0u,0x99ea4au,0x99ea70u,0x99eafau,0x99eb20u};
int mr_kw_bind_image(const BYTE *base);
#endif
