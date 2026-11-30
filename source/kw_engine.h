#ifndef MR_KW_ENGINE_H
#define MR_KW_ENGINE_H
#include <windows.h>
#include <stdint.h>
/* The Kane's Wrath engine code and data the mod uses, found by instructions rather than fixed
   addresses. Kane's Wrath 1.2 and its 2025 update (1.3) hold the same code at different
   addresses. Every field is a pointer valid in the process that resolved it. */
typedef struct {
 BYTE *corners;            /* camera view-corner projection helper */
 void **display;           /* display global read by the helper */
 BYTE **manager;           /* camera-manager global */
 BYTE *radar_updates[2];   /* tactical and meta radar gadgets' per-frame updates */
 BYTE *viewbox;            /* radar view-box renderer */
 uintptr_t *viewbox_slots[2]; /* the two vtable slots that hold it */
 BYTE *parse;              /* radar click-coordinate parser */
 BYTE *input_calls[12];    /* its twelve call sites, six per gadget */
 uintptr_t tactical_vtable;/* tactical radar gadget vtable, as stored in objects */
 uintptr_t meta_vtable;    /* meta radar gadget vtable, as stored in objects */
 BYTE *get_number;         /* APT number getter */
 BYTE *set_variable;       /* APT variable setter */
} MRKwSites;
extern MRKwSites mr_kw;
/* Resolves every site in the image mapped at base. A stored absolute address is followed as
   (value - ImageBase + base), so a test can map the engine file anywhere. Returns 1 only when
   every site is found with the expected count; on 0 the reason is in *why and mr_kw is zeroed. */
int mr_kw_bind_image(BYTE *base, const char **why);
#endif
