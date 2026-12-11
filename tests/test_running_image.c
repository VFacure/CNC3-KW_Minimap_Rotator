/* The engine-code search against engine files mapped the way Windows maps a running game, then put in
   the state a running game is in: written .data pages (copy-on-write pages that turned into private
   pages) and a code page whose protection another hook DLL flipped and restored. Each section is then
   many memory regions. A search that binds a freshly mapped file must bind it in this state too.
   Nothing is executed: the file is mapped without running its code or loading its imports.
   usage: test_running_image.exe <engine file> [more engine files...]  (link at a base other than 0x400000) */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../source/kw_engine.h"
static int BIND(BYTE *base) { const char *why; return mr_kw_bind_image(base, &why); }
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

static void dirty(BYTE *base) {
 IMAGE_NT_HEADERS32 *nt = (void *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
 IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
 for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
  BYTE *p = base + s[i].VirtualAddress; SIZE_T n = s[i].Misc.VirtualSize;
  if (!strncmp((const char *)s[i].Name, ".data", IMAGE_SIZEOF_SHORT_NAME))
   for (SIZE_T o = 0x3000; o < n; o += 0x5000) { volatile BYTE *q = p + o; *q = *q; }
  if (!strncmp((const char *)s[i].Name, ".text", IMAGE_SIZEOF_SHORT_NAME)) {
   DWORD old, unused; BYTE *q = p + ((n / 2) & ~(SIZE_T)0xfff);
   if (VirtualProtect(q, 1, PAGE_EXECUTE_READWRITE, &old)) { *q = *q; VirtualProtect(q, 1, old, &unused); }
  }
 }
}
static unsigned regions(BYTE *base, const char *name) {
 IMAGE_NT_HEADERS32 *nt = (void *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
 IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt); unsigned k = 0;
 for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
  if (strncmp((const char *)s[i].Name, name, IMAGE_SIZEOF_SHORT_NAME)) continue;
  for (BYTE *p = base + s[i].VirtualAddress, *e = p + s[i].Misc.VirtualSize; p < e; k++) {
   MEMORY_BASIC_INFORMATION m; if (VirtualQuery(p, &m, sizeof(m)) != sizeof(m)) break;
   p = (BYTE *)m.BaseAddress + m.RegionSize;
  }
 }
 return k;
}

int main(int argc, char **argv) {
 setvbuf(stdout, NULL, _IONBF, 0);
 CHECK(argc >= 2);
 int running_binds = 0;
 for (int i = 1; i < argc; i++) {
  WCHAR path[MAX_PATH]; CHECK(MultiByteToWideChar(CP_UTF8, 0, argv[i], -1, path, MAX_PATH) > 0);
  BYTE *base = (BYTE *)LoadLibraryExW(path, NULL, DONT_RESOLVE_DLL_REFERENCES);
  if (!base) { printf("%s: could not be mapped (%lu), skipped\n", argv[i], GetLastError()); continue; }
  int fresh = BIND(base);
  dirty(base);
  unsigned data_regions = regions(base, ".data");
  int running = BIND(base);
  printf("%s: fresh %s, running %s (.data in %u regions)\n", argv[i], fresh ? "bound" : "not found",
         running ? "bound" : "not found", data_regions);
  CHECK(data_regions > 1);       /* the state really is split */
  CHECK(!fresh || running);      /* a running game never loses a bind */
  running_binds += running;
  FreeLibrary((HMODULE)base);
 }
 CHECK(running_binds > 0);
 printf("PASS: %d of %d engine files bound in the running-game state.\n", running_binds, argc - 1);
 return 0;
}
