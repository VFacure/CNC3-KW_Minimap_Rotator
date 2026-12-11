#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "kw_engine.h"

/* used: runtime.c's naked parser thunk reads it from assembly, which link-time optimisation cannot see. */
__attribute__((used)) MRKwSites mr_kw;

/* Patterns taken from Kane's Wrath 1.2. ANY marks the bytes of operands that hold an absolute
   address, a call target or a jump distance, which move between builds. Each was checked against
   the 1.2 and the 1.3 code: the same functions, apart from those operands. */
#define ANY 0x100
/* corners: 1.2 VA 0x4a6137, 1.3 VA 0x81fb9e; display global operand at +0x2f */
static const unsigned short sig_corners[] = {0x55,0x8b,0xec,0x83,0xec,0x20,0x57,0x33,0xff,0x39,0x7d,0x08,ANY,ANY,ANY,ANY,0x00,0x00,0x39,0x7d,0x0c,ANY,ANY,ANY,ANY,0x00,0x00,0x39,0x7d,0x14,ANY,ANY,ANY,ANY,0x00,0x00,0x39,0x7d,0x10,ANY,ANY,ANY,ANY,0x00,0x00,0x8b,0x0d,ANY};
/* The camera-manager loader that follows the helper: its first byte sits 0x229 bytes after the helper in
   TW 1.9/1.10 and KW 1.2/1.3, 0x246 in TW 1.7/1.8 and 0x24f in TW 1.3 to 1.6 and KW 1.1 (the helper's length
   differs). The camera-manager operand is at +0x15. */
static const unsigned short sig_corners_tail[] = {0x6a,0x32,0xb9,ANY,ANY,ANY,ANY,0xc6,0x05,ANY,ANY,ANY,ANY,0x01,0xe8,ANY,ANY,ANY,ANY,0x8b,0x0d,ANY,ANY,ANY,ANY,0x68,ANY,ANY,ANY,ANY,0xe8,ANY,ANY,ANY,ANY,0xc3};
/* radar updates, tactical and meta: 1.2 VA 0x976b74 and 0x98360b, 1.3 VA 0x92be10 and 0x938b5e */
static const unsigned short sig_radar_update[] = {0x55,0x8b,0xec,0x83,0xec,0x0c,0x56,0x8b,0xf1,0x57,0x8d,0x4e,0x48,0xe8,ANY,ANY,ANY,ANY,0x8b,0x0d,ANY,ANY,ANY,ANY,0xe8,ANY,ANY,ANY,ANY,0x8b,0xf8,0x85,0xff,0x0f,0x84,ANY,0x01,0x00,0x00,0x53,0x8d,0x45,0xff,0x50,0x8b,0xcf,0xe8,ANY};
/* viewbox: 1.2 VA 0x9a01f6, 1.3 VA 0x948318 */
static const unsigned short sig_viewbox[] = {0x55,0x8b,0xec,ANY,ANY,ANY,ANY,0x00,0x00,0x56,0x8b,0xf1,0x83,0x7e,0x0c,0x00,0x89,0x75,0xf8,0x75,0x35,0x6a,0x00,0x8d,0x45,0xcc,0x68,ANY,ANY,ANY,ANY,0x50,0xe8,ANY,ANY,ANY,ANY,0x8b,0x0d,ANY,ANY,ANY,ANY,0x83,0xc4,0x0c,0x50,0xe8};
/* parse: 1.2 VA 0x99e819, 1.3 VA 0x953fa5 */
static const unsigned short sig_parse[] = {0x55,0x8b,0xec,0x51,0x0f,0x57,0xc0,0x83,0x65,0xfc,0x00,0x57,0x8d,0x45,0xfc,0x50,0x68,ANY,ANY,ANY,ANY,0xff,0x75,0x08,0xf3,0x0f,0x11,0x06,0xf3,0x0f,0x11,0x46,0x04,0xe8,ANY,ANY,ANY,ANY,0x83,0xc4,0x0c,0x84,0xc0,0xbf,ANY,ANY,ANY,ANY};
/* get_number: 1.2 VA 0x96b2f3, 1.3 VA 0x92093b */
static const unsigned short sig_get_number[] = {0x8b,0x0d,ANY,ANY,ANY,ANY,0x85,0xc9,0x74,0x26,0x8b,0x44,0x24,0x04,0x8b,0x50,0x04,0x85,0xd2,0x75,0x05,0xba,ANY,ANY,ANY,ANY,0xff,0x74,0x24,0x08,0x8b,0x00};
/* set_variable: 1.2 VA 0x874128, 1.3 VA 0x87405f */
static const unsigned short sig_set_variable[] = {0x55,0x8b,0xec,0x83,0xec,0x0c,0x33,0xc0,0x40,0x74,0x02,0xeb,0x05,0xe8,ANY,ANY,ANY,ANY,0x68,ANY,ANY,ANY,ANY,0xe8,ANY,ANY,ANY,ANY,0x59,0x89,0x45,0xfc};
/* gadget constructors store the vtable (imm32 at +13): tactical 1.2 VA 0x98d36c, meta 0x99e416 */
static const unsigned short sig_tactical_ctor[] = {0x53,0x56,0x8b,0xf1,0x57,0x8d,0x8e,0x14,0x01,0x00,0x00,0xc7,0x06,ANY,ANY,ANY,ANY};
static const unsigned short sig_meta_ctor[] = {0x53,0x56,0x8b,0xf1,0x57,0x8d,0x8e,0xec,0x00,0x00,0x00,0xc7,0x06,ANY,ANY,ANY,ANY};
#define N(a) (sizeof(a) / sizeof(*(a)))

typedef struct { BYTE *start; SIZE_T size; } Range;

/* A range counts as readable when every memory region it spans is committed and readable. A running
   game's sections are not one region each: written .data pages turn from copy-on-write into private
   pages, and other hook DLLs re-protect code pages, so a section is many regions with mixed protections. */
static int readable(const void *p, SIZE_T n) {
 if (!p) return 0;
 uintptr_t a = (uintptr_t)p, end = a + n;
 if (end < a) return 0;
 do {
  MEMORY_BASIC_INFORMATION m;
  if (VirtualQuery((const void *)a, &m, sizeof(m)) != sizeof(m) || m.State != MEM_COMMIT) return 0;
  if ((m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(m.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) return 0;
  uintptr_t e = (uintptr_t)m.BaseAddress + m.RegionSize;
  if (e <= a) return 0;
  a = e;
 } while (a < end);
 return 1;
}
static int section(BYTE *base, IMAGE_NT_HEADERS32 *nt, const char *name, Range *out) {
 IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
 for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++) {
  if (strncmp((const char *)s[i].Name, name, IMAGE_SIZEOF_SHORT_NAME)) continue;
  SIZE_T size = s[i].Misc.VirtualSize ? s[i].Misc.VirtualSize : s[i].SizeOfRawData;
  if (s[i].VirtualAddress + size > nt->OptionalHeader.SizeOfImage) return 0;
  out->start = base + s[i].VirtualAddress; out->size = size;
  return readable(out->start, size);
 }
 return 0;
}
static int inside(const Range *r, const void *p, SIZE_T n) {
 return (const BYTE *)p >= r->start && n <= r->size && (SIZE_T)((const BYTE *)p - r->start) <= r->size - n;
}
static int match(const BYTE *at, const unsigned short *pattern, SIZE_T n) {
 for (SIZE_T i = 0; i < n; i++) if (pattern[i] < 0x100 && at[i] != pattern[i]) return 0;
 return 1;
}
/* Every place in .text where the pattern matches, up to max; returns the count found, or
   max + 1 when there are more. */
static unsigned all(const Range *text, const unsigned short *pattern, SIZE_T n, BYTE **found, unsigned max) {
 unsigned count = 0;
 for (BYTE *p = text->start; p + n <= text->start + text->size; p++) {
  if (*p != pattern[0] || !match(p, pattern, n)) continue;
  if (count == max) return max + 1;
  found[count++] = p;
 }
 return count;
}
static BYTE *unique(const Range *text, const unsigned short *pattern, SIZE_T n) {
 BYTE *found;
 return all(text, pattern, n, &found, 1) == 1 ? found : NULL;
}
static uintptr_t u32(const BYTE *p) { uintptr_t v; memcpy(&v, p, 4); return v; }

int mr_kw_bind_image(BYTE *base, const char **why) {
 static const char *unused; if (!why) why = &unused;
 MRKwSites s; memset(&s, 0, sizeof(s)); memset(&mr_kw, 0, sizeof(mr_kw));
 *why = "unrecognised executable header";
 /* The NT headers may sit anywhere in the first 64 KiB: the SecuROM-wrapped retail builds put them
    past 0xd00, the unwrapped ones at 0x120. */
 if (!readable(base, sizeof(IMAGE_DOS_HEADER))) return 0;
 IMAGE_DOS_HEADER *dos = (void *)base;
 if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 64 || dos->e_lfanew > 0x10000) return 0;
 IMAGE_NT_HEADERS32 *nt = (void *)(base + dos->e_lfanew);
 if (!readable(nt, sizeof(*nt)) ||
     !readable(IMAGE_FIRST_SECTION(nt), nt->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER))) return 0;
 if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
     nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return 0;
 uintptr_t delta = (uintptr_t)base - nt->OptionalHeader.ImageBase;
 Range text, rdata, data;
 *why = "missing .text, .rdata or .data";
 if (!section(base, nt, ".text", &text) || !section(base, nt, ".rdata", &rdata) || !section(base, nt, ".data", &data)) return 0;

 *why = "camera projection helper not found";
 if (!(s.corners = unique(&text, sig_corners, N(sig_corners))) || !inside(&text, s.corners, 0x33)) return 0;
 BYTE *loader = NULL;
 for (SIZE_T o = 0x100; o <= 0x400; o++) {
  BYTE *at = s.corners + o;
  if (!inside(&text, at, N(sig_corners_tail)) || !match(at, sig_corners_tail, N(sig_corners_tail))) continue;
  if (loader) return 0; /* ambiguous */
  loader = at;
 }
 if (!loader) return 0;
 s.display = (void **)(u32(s.corners + 0x2f) + delta);
 s.manager = (BYTE **)(u32(loader + 0x15) + delta);
 *why = "camera globals outside .data";
 if (!inside(&data, s.display, 4) || !inside(&data, s.manager, 4)) return 0;

 *why = "the two radar updates (tactical and meta) not found";
 if (all(&text, sig_radar_update, N(sig_radar_update), s.radar_updates, 2) != 2) return 0;

 *why = "radar view-box renderer not found";
 if (!(s.viewbox = unique(&text, sig_viewbox, N(sig_viewbox)))) return 0;
 uintptr_t want = (uintptr_t)s.viewbox - delta;
 unsigned slots = 0;
 for (uintptr_t *p = (uintptr_t *)rdata.start; (BYTE *)(p + 1) <= rdata.start + rdata.size; p++) {
  if (*p != want) continue;
  *why = "radar view-box renderer has more than two vtable slots";
  if (slots == 2) return 0;
  s.viewbox_slots[slots++] = p;
 }
 *why = "radar view-box renderer does not have two vtable slots";
 if (slots != 2) return 0;

 *why = "radar coordinate parser not found";
 if (!(s.parse = unique(&text, sig_parse, N(sig_parse)))) return 0;
 unsigned calls = 0;
 for (BYTE *p = text.start; p + 5 <= text.start + text.size; p++) {
  if (*p != 0xe8) continue;
  int32_t rel; memcpy(&rel, p + 1, 4);
  if (p + 5 + rel != s.parse) continue;
  *why = "radar coordinate parser has more than twelve callers";
  if (calls == 12) return 0;
  s.input_calls[calls++] = p;
 }
 *why = "radar coordinate parser does not have six callers in each of two functions";
 if (calls != 12 || s.input_calls[5] - s.input_calls[0] > 0x400 || s.input_calls[11] - s.input_calls[6] > 0x400) return 0;

 *why = "radar gadget vtables not found";
 BYTE *tactical = unique(&text, sig_tactical_ctor, N(sig_tactical_ctor));
 BYTE *meta = unique(&text, sig_meta_ctor, N(sig_meta_ctor));
 if (!tactical || !meta) return 0;
 s.tactical_vtable = u32(tactical + 13); s.meta_vtable = u32(meta + 13);
 if (s.tactical_vtable == s.meta_vtable || !inside(&rdata, (BYTE *)(s.tactical_vtable + delta), 4) ||
     !inside(&rdata, (BYTE *)(s.meta_vtable + delta), 4)) return 0;

 *why = "APT number getter not found";
 if (!(s.get_number = unique(&text, sig_get_number, N(sig_get_number)))) return 0;
 *why = "APT variable setter not found";
 if (!(s.set_variable = unique(&text, sig_set_variable, N(sig_set_variable)))) return 0;
 mr_kw = s; *why = "ok";
 return 1;
}
