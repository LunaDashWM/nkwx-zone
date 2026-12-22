/* nkwx-zone: where a compositor puts the windows that belong to another
 * window (dialogs, tool palettes, menus), for programs written for systems
 * where they place those windows themselves: Wine and Proton, CAD and other
 * multi-window programs under XWayland.
 *
 * A zone tracks windows by id, the parent each belongs to and the screens
 * they can be on. It honours positions the program chose, centres the rest
 * over their parent, keeps them on screen, moves them with their parent and
 * gives their stacking order. Not thread-safe. */
#ifndef NKWX_ZONE_H
#define NKWX_ZONE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nkwx_rect {
  int32_t x, y, width, height;
} nkwx_rect;

/* A screen: all of it, and the part windows may cover (without panels). */
typedef struct nkwx_screen {
  nkwx_rect area;
  nkwx_rect usable;
} nkwx_screen;

enum nkwx_role {
  NKWX_ROLE_WINDOW, /* belongs to no other window */
  NKWX_ROLE_DIALOG, /* transient or owned window */
  NKWX_ROLE_MODAL,  /* dialog that blocks its parent */
  NKWX_ROLE_TOOL,   /* tool palette, toolbar */
  NKWX_ROLE_POPUP,  /* menu, tooltip, drop-down: placed by the program */
};

typedef struct nkwx_zone nkwx_zone;

/* NULL when out of memory. */
nkwx_zone *nkwx_zone_create(void);
void nkwx_zone_destroy(nkwx_zone *zone);

/* False when out of memory; the previous screens stay. */
bool nkwx_zone_set_screens(nkwx_zone *zone, const nkwx_screen *screens,
                           size_t count);

/* Adds a window, or changes the role of one already there. Id 0 means no
 * window. False for id 0 or when out of memory. */
bool nkwx_zone_add(nkwx_zone *zone, uint64_t id, enum nkwx_role role);
/* Its children then belong to its parent. */
void nkwx_zone_remove(nkwx_zone *zone, uint64_t id);
/* Parent 0 detaches it. False for an unknown window or parent, or a parent
 * that belongs to the window itself. */
bool nkwx_zone_set_parent(nkwx_zone *zone, uint64_t id, uint64_t parent);
/* 0 when it has none. */
uint64_t nkwx_zone_parent(const nkwx_zone *zone, uint64_t id);

/* Where a window goes when it opens or its program asks to move it.
 * `positioned`: the program chose the position of `requested` (X11 PPosition
 * or USPosition, a configure request). Popups stay where the program put
 * them while any screen shows them. The other windows keep a chosen
 * position, or open centred over their parent, then are kept on the usable
 * part of their screen. */
nkwx_rect nkwx_zone_place(nkwx_zone *zone, uint64_t id, nkwx_rect requested,
                          bool positioned);

typedef void (*nkwx_follow_fn)(void *data, uint64_t id, nkwx_rect rect);
/* The compositor moved or resized a window (layout, the user). Its children,
 * popups aside, keep their offset from it and stay on screen; `follow` is
 * called for each that moved. `follow` may report moves back with
 * nkwx_zone_moved but must not add or remove windows. */
void nkwx_zone_moved(nkwx_zone *zone, uint64_t id, nkwx_rect rect,
                     nkwx_follow_fn follow, void *data);

/* The window and everything belonging to it, bottom to top: each window
 * under its children, dialogs and tools under modal dialogs, popups on top.
 * Writes at most `capacity` ids and returns how many there are. */
size_t nkwx_zone_stack(const nkwx_zone *zone, uint64_t id, uint64_t *ids,
                       size_t capacity);

#ifdef __cplusplus
}
#endif

#endif
