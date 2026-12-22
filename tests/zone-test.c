#include "nkwx/zone.h"

#include <stdio.h>
#include <stdlib.h>

static int failures;

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #cond);               \
      ++failures;                                                              \
    }                                                                          \
  } while (0)

static bool same(nkwx_rect a, int x, int y, int w, int h) {
  return a.x == x && a.y == y && a.width == w && a.height == h;
}

static nkwx_rect rect(int x, int y, int w, int h) {
  return (nkwx_rect){x, y, w, h};
}

struct moves {
  int count;
  uint64_t id[8];
  nkwx_rect rect[8];
};

static void record_move(void *data, uint64_t id, nkwx_rect r) {
  struct moves *m = data;
  m->id[m->count] = id;
  m->rect[m->count] = r;
  ++m->count;
}

static nkwx_zone *zone_with_screen(void) {
  nkwx_zone *zone = nkwx_zone_create();
  const nkwx_screen screen = {rect(0, 0, 1920, 1080), rect(0, 40, 1920, 1040)};
  CHECK(nkwx_zone_set_screens(zone, &screen, 1));
  return zone;
}

static void placement(void) {
  nkwx_zone *zone = zone_with_screen();
  CHECK(nkwx_zone_add(zone, 1, NKWX_ROLE_WINDOW));
  CHECK(nkwx_zone_add(zone, 2, NKWX_ROLE_DIALOG));
  CHECK(!nkwx_zone_add(zone, 0, NKWX_ROLE_WINDOW));
  CHECK(nkwx_zone_set_parent(zone, 2, 1));
  nkwx_zone_moved(zone, 1, rect(100, 100, 800, 600), NULL, NULL);

  /* No chosen position: centred over the parent. */
  CHECK(same(nkwx_zone_place(zone, 2, rect(0, 0, 400, 200), false), 300, 300,
             400, 200));
  /* A chosen position is kept. */
  CHECK(same(nkwx_zone_place(zone, 2, rect(1200, 500, 400, 200), true), 1200,
             500, 400, 200));
  /* ... but kept on the usable part of the screen. */
  CHECK(same(nkwx_zone_place(zone, 2, rect(1700, 10, 400, 200), true), 1520, 40,
             400, 200));
  /* Off every screen: as if it had not chosen. */
  CHECK(same(nkwx_zone_place(zone, 2, rect(5000, 5000, 400, 200), true), 300,
             300, 400, 200));
  /* Too large for the screen: bounded. */
  CHECK(same(nkwx_zone_place(zone, 2, rect(0, 0, 3000, 2000), false), 0, 40,
             1920, 1040));

  /* Popups stay where the program put them, over panels too. */
  CHECK(nkwx_zone_add(zone, 3, NKWX_ROLE_POPUP));
  CHECK(same(nkwx_zone_place(zone, 3, rect(1850, 5, 200, 300), true), 1850, 5,
             200, 300));
  /* Unless no screen shows them. */
  CHECK(same(nkwx_zone_place(zone, 3, rect(-900, 50, 200, 300), true), 0, 50,
             200, 300));

  /* A window with no parent opens centred on the usable area. */
  CHECK(same(nkwx_zone_place(zone, 1, rect(0, 0, 800, 600), false), 560, 260,
             800, 600));
  nkwx_zone_destroy(zone);
}

static void following(void) {
  nkwx_zone *zone = zone_with_screen();
  nkwx_zone_add(zone, 1, NKWX_ROLE_WINDOW);
  nkwx_zone_add(zone, 2, NKWX_ROLE_TOOL);
  nkwx_zone_add(zone, 3, NKWX_ROLE_DIALOG);
  nkwx_zone_add(zone, 4, NKWX_ROLE_POPUP);
  nkwx_zone_set_parent(zone, 2, 1);
  nkwx_zone_set_parent(zone, 3, 2);
  nkwx_zone_set_parent(zone, 4, 1);
  nkwx_zone_moved(zone, 1, rect(100, 100, 800, 600), NULL, NULL);
  nkwx_zone_place(zone, 2, rect(120, 150, 100, 400), true);
  nkwx_zone_place(zone, 3, rect(130, 160, 50, 50), true);
  nkwx_zone_place(zone, 4, rect(200, 200, 100, 100), true);

  struct moves m = {0};
  nkwx_zone_moved(zone, 1, rect(600, 300, 800, 600), record_move, &m);
  /* The tool and its dialog follow; the popup does not. */
  CHECK(m.count == 2);
  CHECK(m.id[0] == 2 && same(m.rect[0], 620, 350, 100, 400));
  CHECK(m.id[1] == 3 && same(m.rect[1], 630, 360, 50, 50));

  /* Pushed against the screen edge, then back where it was. */
  m.count = 0;
  nkwx_zone_moved(zone, 1, rect(100, 800, 800, 600), record_move, &m);
  CHECK(m.count == 2 && same(m.rect[0], 120, 680, 100, 400));
  m.count = 0;
  nkwx_zone_moved(zone, 1, rect(100, 100, 800, 600), record_move, &m);
  CHECK(m.count == 2 && same(m.rect[0], 120, 150, 100, 400));

  /* Moving a child by hand changes its offset. */
  nkwx_zone_moved(zone, 2, rect(500, 150, 100, 400), NULL, NULL);
  m.count = 0;
  nkwx_zone_moved(zone, 1, rect(110, 100, 800, 600), record_move, &m);
  CHECK(m.count == 2 && same(m.rect[0], 510, 150, 100, 400));
  nkwx_zone_destroy(zone);
}

static void echo(void *data, uint64_t id, nkwx_rect r) {
  nkwx_zone_moved(data, id, r, NULL, NULL);
}

static void echoed_moves(void) {
  nkwx_zone *zone = zone_with_screen();
  nkwx_zone_add(zone, 1, NKWX_ROLE_WINDOW);
  nkwx_zone_add(zone, 2, NKWX_ROLE_DIALOG);
  nkwx_zone_set_parent(zone, 2, 1);
  nkwx_zone_moved(zone, 1, rect(100, 100, 800, 600), NULL, NULL);
  nkwx_zone_place(zone, 2, rect(150, 150, 100, 100), true);
  /* Clamped, reported back: the offset survives. */
  nkwx_zone_moved(zone, 1, rect(100, 2000, 800, 600), echo, zone);
  struct moves m = {0};
  nkwx_zone_moved(zone, 1, rect(100, 100, 800, 600), record_move, &m);
  CHECK(m.count == 1 && same(m.rect[0], 150, 150, 100, 100));
  nkwx_zone_destroy(zone);
}

static void parents_and_stacking(void) {
  nkwx_zone *zone = nkwx_zone_create();
  for (uint64_t id = 1; id <= 6; ++id)
    nkwx_zone_add(zone, id, NKWX_ROLE_DIALOG);
  nkwx_zone_add(zone, 1, NKWX_ROLE_WINDOW);
  nkwx_zone_add(zone, 3, NKWX_ROLE_MODAL);
  nkwx_zone_add(zone, 4, NKWX_ROLE_POPUP);
  CHECK(nkwx_zone_set_parent(zone, 4, 1));
  CHECK(nkwx_zone_set_parent(zone, 3, 1));
  CHECK(nkwx_zone_set_parent(zone, 2, 1));
  CHECK(nkwx_zone_set_parent(zone, 5, 2));
  CHECK(!nkwx_zone_set_parent(zone, 1, 5)); /* a loop */
  CHECK(!nkwx_zone_set_parent(zone, 1, 1));
  CHECK(!nkwx_zone_set_parent(zone, 1, 99));
  CHECK(!nkwx_zone_set_parent(zone, 99, 1));

  uint64_t ids[8];
  CHECK(nkwx_zone_stack(zone, 1, ids, 8) == 5);
  CHECK(ids[0] == 1 && ids[1] == 2 && ids[2] == 5 && ids[3] == 3 &&
        ids[4] == 4);
  CHECK(nkwx_zone_stack(zone, 1, ids, 2) == 5);
  CHECK(nkwx_zone_stack(zone, 99, ids, 8) == 0);

  /* Removing a window hands its children to its parent. */
  nkwx_zone_remove(zone, 2);
  CHECK(nkwx_zone_parent(zone, 5) == 1);
  CHECK(nkwx_zone_parent(zone, 2) == 0);
  CHECK(nkwx_zone_set_parent(zone, 5, 0));
  CHECK(nkwx_zone_parent(zone, 5) == 0);
  nkwx_zone_destroy(zone);
}

static void without_screens(void) {
  nkwx_zone *zone = nkwx_zone_create();
  nkwx_zone_add(zone, 1, NKWX_ROLE_DIALOG);
  CHECK(same(nkwx_zone_place(zone, 1, rect(-50, 7000, 10, 10), true), -50, 7000,
             10, 10));
  CHECK(same(nkwx_zone_place(zone, 2, rect(1, 2, 3, 4), false), 1, 2, 3, 4));
  nkwx_zone_destroy(zone);
}

int main(void) {
  placement();
  following();
  echoed_moves();
  parents_and_stacking();
  without_screens();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
