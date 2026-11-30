#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../source/kw_engine.h"
#define CHECK(c) do{if(!(c)){printf("FAIL %d: %s\n",__LINE__,#c);return 1;}}while(0)
/* Maps a real Kane's Wrath engine file the way the loader would (never runs it) and resolves
   every site the mod uses. The image is not relocated: the resolver follows stored addresses
   relative to the preferred base, as the game sees them. */
static uintptr_t rva(BYTE *image,const void *p){return (uintptr_t)((const BYTE*)p-image);}
int main(int argc,char **argv){
 setvbuf(stdout,NULL,_IONBF,0);
 CHECK(argc==2);FILE *f=fopen(argv[1],"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long size=ftell(f);CHECK(size>4096);rewind(f);
 BYTE *raw=malloc((size_t)size);CHECK(raw);CHECK(fread(raw,1,(size_t)size,f)==(size_t)size);fclose(f);
 IMAGE_DOS_HEADER *dos=(void*)raw;CHECK(dos->e_magic==IMAGE_DOS_SIGNATURE);IMAGE_NT_HEADERS32 *nt=(void*)(raw+dos->e_lfanew);CHECK(nt->Signature==IMAGE_NT_SIGNATURE);
 BYTE *image=VirtualAlloc(NULL,nt->OptionalHeader.SizeOfImage,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);CHECK(image);memcpy(image,raw,nt->OptionalHeader.SizeOfHeaders);
 IMAGE_SECTION_HEADER *sections=IMAGE_FIRST_SECTION(nt);
 for(unsigned i=0;i<nt->FileHeader.NumberOfSections;i++){
  SIZE_T n=sections[i].SizeOfRawData;if(sections[i].Misc.VirtualSize&&sections[i].Misc.VirtualSize<n)n=sections[i].Misc.VirtualSize;
  CHECK(sections[i].PointerToRawData+n<=(SIZE_T)size);CHECK(sections[i].VirtualAddress+n<=nt->OptionalHeader.SizeOfImage);
  memcpy(image+sections[i].VirtualAddress,raw+sections[i].PointerToRawData,n);
 }
 free(raw);
 const char *why;
 if(!mr_kw_bind_image(image,&why)){printf("%s: %s\n",argv[1],why);CHECK(!"sites resolved");}
 IMAGE_NT_HEADERS32 *mapped=(void*)(image+((IMAGE_DOS_HEADER*)image)->e_lfanew);
 uintptr_t ib=mapped->OptionalHeader.ImageBase;DWORD stamp=mapped->FileHeader.TimeDateStamp;MRKwSites s=mr_kw;
 printf("%s: build stamp %08lx; corners %#lx, radar updates %#lx %#lx, view box %#lx (slots %#lx %#lx), parser %#lx (calls %#lx..%#lx), vtables %#lx %#lx, APT %#lx %#lx\n",
  argv[1],(unsigned long)stamp,(unsigned long)rva(image,s.corners),(unsigned long)rva(image,s.radar_updates[0]),(unsigned long)rva(image,s.radar_updates[1]),
  (unsigned long)rva(image,s.viewbox),(unsigned long)rva(image,s.viewbox_slots[0]),(unsigned long)rva(image,s.viewbox_slots[1]),(unsigned long)rva(image,s.parse),
  (unsigned long)rva(image,s.input_calls[0]),(unsigned long)rva(image,s.input_calls[11]),(unsigned long)(s.tactical_vtable-ib),(unsigned long)(s.meta_vtable-ib),
  (unsigned long)rva(image,s.get_number),(unsigned long)rva(image,s.set_variable));
 /* Known builds: Kane's Wrath 1.2 (2012) and the 2025 update (1.3). */
 if(stamp==0x501830d8){
  CHECK(rva(image,s.corners)==0xa6137&&rva(image,s.display)==0x8060e8&&rva(image,s.manager)==0x80ea7c);
  CHECK(rva(image,s.radar_updates[0])==0x576b74&&rva(image,s.radar_updates[1])==0x58360b&&rva(image,s.viewbox)==0x5a01f6);
  CHECK(rva(image,s.viewbox_slots[0])==0x6df6a8&&rva(image,s.viewbox_slots[1])==0x6e148c&&rva(image,s.parse)==0x59e819);
  static const uintptr_t calls[12]={0x58d903,0x58d97d,0x58da07,0x58da2d,0x58dab7,0x58dadd,0x59e946,0x59e9c0,0x59ea4a,0x59ea70,0x59eafa,0x59eb20};
  for(unsigned i=0;i<12;i++)CHECK(rva(image,s.input_calls[i])==calls[i]);
  CHECK(s.tactical_vtable==0xadea04&&s.meta_vtable==0xae11ac&&rva(image,s.get_number)==0x56b2f3&&rva(image,s.set_variable)==0x474128);
 }
 if(stamp==0x67b64c7c){
  CHECK(rva(image,s.corners)==0x41fb9e&&rva(image,s.display)==0x7f4590&&rva(image,s.manager)==0x8023dc);
  CHECK(rva(image,s.radar_updates[0])==0x52be10&&rva(image,s.radar_updates[1])==0x538b5e&&rva(image,s.viewbox)==0x548318);
  CHECK(rva(image,s.viewbox_slots[0])==0x6dcac8&&rva(image,s.viewbox_slots[1])==0x6de8ac&&rva(image,s.parse)==0x553fa5);
  CHECK(rva(image,s.input_calls[0])==0x542d36&&rva(image,s.input_calls[11])==0x5542ac);
  CHECK(s.tactical_vtable==0xadbe24&&s.meta_vtable==0xade5cc&&rva(image,s.get_number)==0x52093b&&rva(image,s.set_variable)==0x47405f);
 }
 /* Header and LAA changes are accepted: no hash, timestamp or checksum is checked. */
 mapped->FileHeader.Characteristics|=IMAGE_FILE_LARGE_ADDRESS_AWARE;mapped->FileHeader.TimeDateStamp^=0x12345678;mapped->OptionalHeader.CheckSum^=0xabcdef;
 CHECK(mr_kw_bind_image(image,NULL));
 /* A changed instruction in the parser: refused, and nothing is left resolved. */
 s.parse[0]^=1;CHECK(!mr_kw_bind_image(image,&why)&&!mr_kw.corners);s.parse[0]^=1;
 /* One of the twelve calls pointing elsewhere: refused. */
 s.input_calls[11][1]^=1;CHECK(!mr_kw_bind_image(image,NULL));s.input_calls[11][1]^=1;
 /* A third vtable slot holding the view-box renderer: refused. */
 uintptr_t *slot=s.viewbox_slots[1],saved=slot[1];slot[1]=*slot;CHECK(!mr_kw_bind_image(image,NULL));slot[1]=saved;
 /* A third copy of the radar update in the code section: refused. */
 BYTE *spare=s.corners+0x1000,keep[48];memcpy(keep,spare,48);memcpy(spare,s.radar_updates[0],48);
 CHECK(!mr_kw_bind_image(image,NULL));memcpy(spare,keep,48);
 CHECK(mr_kw_bind_image(image,NULL)&&mr_kw.parse==s.parse);
 VirtualFree(image,0,MEM_RELEASE);
 puts("PASS: every KW site found by its instructions (camera helper and globals, both radar updates and view-box slots, the parser and its twelve calls, both gadget vtables, the APT accessors); header/LAA changes accepted; a changed instruction, a moved call, an extra slot and an ambiguous match refused. No game launched.");
 return 0;
}
