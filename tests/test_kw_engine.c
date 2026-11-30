#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/kw_engine.h"
#define CHECK(c) do{if(!(c)){printf("FAIL %d: %s\n",__LINE__,#c);return 1;}}while(0)
int main(int argc,char **argv){
 CHECK(argc==2);FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long size=ftell(f);CHECK(size>4096);rewind(f);
 BYTE *raw=malloc((size_t)size);CHECK(raw);CHECK(fread(raw,1,(size_t)size,f)==(size_t)size);fclose(f);
 IMAGE_DOS_HEADER *dos=(void*)raw;CHECK(dos->e_magic==IMAGE_DOS_SIGNATURE);IMAGE_NT_HEADERS32 *nt=(void*)(raw+dos->e_lfanew);CHECK(nt->Signature==IMAGE_NT_SIGNATURE);
 BYTE *image=VirtualAlloc(NULL,nt->OptionalHeader.SizeOfImage,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);CHECK(image);memcpy(image,raw,nt->OptionalHeader.SizeOfHeaders);
 IMAGE_SECTION_HEADER *sections=IMAGE_FIRST_SECTION(nt);
 for(unsigned i=0;i<nt->FileHeader.NumberOfSections;i++){CHECK(sections[i].PointerToRawData+sections[i].SizeOfRawData<=(SIZE_T)size);CHECK(sections[i].VirtualAddress+sections[i].SizeOfRawData<=nt->OptionalHeader.SizeOfImage);memcpy(image+sections[i].VirtualAddress,raw+sections[i].PointerToRawData,sections[i].SizeOfRawData);}
 free(raw);
 for(unsigned i=0;i<2;i++)*(uintptr_t*)(image+mr_kw_viewbox_slots[i]-0x400000u)=(uintptr_t)(image+MR_KW_VIEWBOX_RENDERER-0x400000u);
 CHECK(mr_kw_bind_image(image));
 IMAGE_NT_HEADERS32 *mapped=(void*)(image+((IMAGE_DOS_HEADER*)image)->e_lfanew);mapped->FileHeader.Characteristics|=IMAGE_FILE_LARGE_ADDRESS_AWARE;mapped->FileHeader.TimeDateStamp^=0x12345678;mapped->OptionalHeader.CheckSum^=0xabcdef;CHECK(mr_kw_bind_image(image));
 BYTE *parser=image+MR_KW_INPUT_PARSER-0x400000u;parser[0]^=1;CHECK(!mr_kw_bind_image(image));parser[0]^=1;
 BYTE *call=image+mr_kw_input_calls[11]-0x400000u;call[1]^=1;CHECK(!mr_kw_bind_image(image));call[1]^=1;
 uintptr_t *slot=(void*)(image+mr_kw_viewbox_slots[1]-0x400000u);(*slot)++;CHECK(!mr_kw_bind_image(image));(*slot)--;CHECK(mr_kw_bind_image(image));
 VirtualFree(image,0,MEM_RELEASE);puts("PASS: actual KW tactical/meta camera, radar, APT APIs, both view-box slots and all twelve input call sites; header/LAA changes accepted, corrupted code/references refused. No game launched.");return 0;
}
