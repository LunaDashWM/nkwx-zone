#include "nkwx/zone.h"

#include <stdlib.h>
#include <string.h>

struct window {
  uint64_t id;
  uint64_t parent;
  enum nkwx_role role;
  bool placed;
  nkwx_rect rect;
  /* From its parent's position, while both are placed. */
  bool offset;
  int32_t dx, dy;
};

struct nkwx_zone {
  struct window *windows;
  size_t count, capacity;
  nkwx_screen *screens;
  size_t screen_count, screen_capacity;
};

static struct window *find(const nkwx_zone *zone, uint64_t id) {
  if (id == 0)
    return NULL;
  for (size_t i = 0; i < zone->count; ++i)
    if (zone->windows[i].id == id)
      return &zone->windows[i];
  return NULL;
}

static bool valid(nkwx_rect r) { return r.width > 0 && r.height > 0; }

static int64_t overlap(nkwx_rect a, nkwx_rect b) {
  const int64_t left = a.x > b.x ? a.x : b.x;
  const int64_t top = a.y > b.y ? a.y : b.y;
  const int64_t right = (int64_t)a.x + a.width < (int64_t)b.x + b.width
                            ? (int64_t)a.x + a.width
                            : (int64_t)b.x + b.width;
  const int64_t bottom = (int64_t)a.y + a.height < (int64_t)b.y + b.height
                             ? (int64_t)a.y + a.height
                             : (int64_t)b.y + b.height;
  return right > left && bottom > top ? (right - left) * (bottom - top) : 0;
}

/* The screen showing most of `r`; NULL when none shows any of it. */
static const nkwx_screen *showing(const nkwx_zone *zone, nkwx_rect r) {
  const nkwx_screen *best = NULL;
  int64_t most = 0;
  for (size_t i = 0; i < zone->screen_count; ++i) {
    const int64_t shown = overlap(r, zone->screens[i].area);
    if (shown > most) {
      most = shown;
      best = &zone->screens[i];
    }
  }
  return best;
}

/* The screen showing most of `r`, else the first. */
static const nkwx_screen *nearest(const nkwx_zone *zone, nkwx_rect r) {
  const nkwx_screen *screen = showing(zone, r);
  return screen || zone->screen_count == 0 ? screen : &zone->screens[0];
}

static int32_t clamp(int32_t value, int32_t low, int32_t high) {
  return value < low ? low : value > high ? high : value;
}

/* As much of `r` inside `bounds` as fits, its size bounded by theirs. */
static nkwx_rect keep_inside(nkwx_rect r, nkwx_rect bounds) {
  if (!valid(bounds))
    return r;
  if (r.width > bounds.width)
    r.width = bounds.width;
  if (r.height > bounds.height)
    r.height = bounds.height;
  r.x = clamp(r.x, bounds.x, bounds.x + bounds.width - r.width);
  r.y = clamp(r.y, bounds.y, bounds.y + bounds.height - r.height);
  return r;
}

static const struct window *placed_parent(const nkwx_zone *zone,
                                          const struct window *w) {
  const struct window *parent = find(zone, w->parent);
  return parent && parent->placed ? parent : NULL;
}

static void record(nkwx_zone *zone, struct window *w, nkwx_rect rect) {
  w->placed = true;
  w->rect = rect;
  const struct window *parent = placed_parent(zone, w);
  w->offset = parent != NULL;
  if (parent) {
    w->dx = rect.x - parent->rect.x;
    w->dy = rect.y - parent->rect.y;
  }
  /* Children placed before it now have an offset from it. */
  for (size_t i = 0; i < zone->count; ++i) {
    struct window *child = &zone->windows[i];
    if (child->parent == w->id && child->placed && !child->offset) {
      child->offset = true;
      child->dx = child->rect.x - rect.x;
      child->dy = child->rect.y - rect.y;
    }
  }
}

nkwx_zone *nkwx_zone_create(void) { return calloc(1, sizeof(nkwx_zone)); }

void nkwx_zone_destroy(nkwx_zone *zone) {
  if (!zone)
    return;
  free(zone->windows);
  free(zone->screens);
  free(zone);
}

bool nkwx_zone_set_screens(nkwx_zone *zone, const nkwx_screen *screens,
                           size_t count) {
  if (count > zone->screen_capacity) {
    nkwx_screen *grown = realloc(zone->screens, count * sizeof(*grown));
    if (!grown)
      return false;
    zone->screens = grown;
    zone->screen_capacity = count;
  }
  if (count)
    memcpy(zone->screens, screens, count * sizeof(*screens));
  zone->screen_count = count;
  return true;
}

bool nkwx_zone_add(nkwx_zone *zone, uint64_t id, enum nkwx_role role) {
  if (id == 0)
    return false;
  struct window *w = find(zone, id);
  if (w) {
    w->role = role;
    return true;
  }
  if (zone->count == zone->capacity) {
    const size_t capacity = zone->capacity ? zone->capacity * 2 : 16;
    struct window *grown = realloc(zone->windows, capacity * sizeof(*grown));
    if (!grown)
      return false;
    zone->windows = grown;
    zone->capacity = capacity;
  }
  zone->windows[zone->count++] = (struct window){.id = id, .role = role};
  return true;
}

void nkwx_zone_remove(nkwx_zone *zone, uint64_t id) {
  struct window *w = find(zone, id);
  if (!w)
    return;
  const uint64_t parent = w->parent;
  const size_t index = (size_t)(w - zone->windows);
  /* Order is kept: it is the stacking order among siblings. */
  memmove(w, w + 1, (zone->count - index - 1) * sizeof(*w));
  --zone->count;
  for (size_t i = 0; i < zone->count; ++i) {
    struct window *child = &zone->windows[i];
    if (child->parent == id) {
      child->parent = parent;
      if (child->placed)
        record(zone, child, child->rect);
    }
  }
}

bool nkwx_zone_set_parent(nkwx_zone *zone, uint64_t id, uint64_t parent) {
  struct window *w = find(zone, id);
  if (!w || id == parent)
    return false;
  if (parent) {
    const struct window *ancestor = find(zone, parent);
    if (!ancestor)
      return false;
    for (; ancestor; ancestor = find(zone, ancestor->parent))
      if (ancestor->id == id)
        return false;
  }
  w->parent = parent;
  if (w->placed)
    record(zone, w, w->rect);
  else
    w->offset = false;
  return true;
}

uint64_t nkwx_zone_parent(const nkwx_zone *zone, uint64_t id) {
  const struct window *w = find(zone, id);
  return w ? w->parent : 0;
}

nkwx_rect nkwx_zone_place(nkwx_zone *zone, uint64_t id, nkwx_rect requested,
                          bool positioned) {
  struct window *w = find(zone, id);
  if (!w)
    return requested;
  const struct window *parent = placed_parent(zone, w);
  nkwx_rect r = requested;
  if (w->role == NKWX_ROLE_POPUP) {
    if (zone->screen_count && !showing(zone, r))
      r = keep_inside(r, nearest(zone, parent ? parent->rect : r)->area);
    record(zone, w, r);
    return r;
  }
  const nkwx_screen *screen = NULL;
  if (!positioned || (zone->screen_count && !(screen = showing(zone, r)))) {
    const nkwx_screen *home = nearest(zone, parent ? parent->rect : r);
    const nkwx_rect over = parent ? parent->rect
                           : home ? home->usable
                                  : requested;
    if (home && valid(home->usable)) {
      if (r.width > home->usable.width)
        r.width = home->usable.width;
      if (r.height > home->usable.height)
        r.height = home->usable.height;
    }
    r.x = over.x + (over.width - r.width) / 2;
    r.y = over.y + (over.height - r.height) / 2;
    screen = home;
  }
  if (screen)
    r = keep_inside(r, screen->usable);
  record(zone, w, r);
  return r;
}

static void follow(nkwx_zone *zone, uint64_t id, nkwx_follow_fn moved,
                   void *data) {
  for (size_t i = 0; i < zone->count; ++i) {
    struct window *child = &zone->windows[i];
    if (child->parent != id || !child->offset || child->role == NKWX_ROLE_POPUP)
      continue;
    const struct window *parent = find(zone, id);
    nkwx_rect r = {parent->rect.x + child->dx, parent->rect.y + child->dy,
                   child->rect.width, child->rect.height};
    const nkwx_screen *screen = nearest(zone, r);
    if (screen)
      r = keep_inside(r, screen->usable);
    const uint64_t child_id = child->id;
    if (memcmp(&r, &child->rect, sizeof(r)) != 0) {
      /* The offset stays, so the child comes back where it was when its
       * parent does. */
      child->rect = r;
      if (moved)
        moved(data, child_id, r);
    }
    follow(zone, child_id, moved, data);
  }
}

void nkwx_zone_moved(nkwx_zone *zone, uint64_t id, nkwx_rect rect,
                     nkwx_follow_fn moved, void *data) {
  struct window *w = find(zone, id);
  if (!w)
    return;
  /* A move reported back from `follow` keeps the offset it moved by. */
  if (!w->placed || !w->offset || memcmp(&rect, &w->rect, sizeof(rect)) != 0)
    record(zone, w, rect);
  follow(zone, id, moved, data);
}

static int layer(enum nkwx_role role) {
  switch (role) {
  case NKWX_ROLE_MODAL:
    return 1;
  case NKWX_ROLE_POPUP:
    return 2;
  default:
    return 0;
  }
}

static size_t stack(const nkwx_zone *zone, uint64_t id, uint64_t *ids,
                    size_t capacity, size_t at) {
  if (at < capacity)
    ids[at] = id;
  ++at;
  for (int pass = 0; pass < 3; ++pass)
    for (size_t i = 0; i < zone->count; ++i) {
      const struct window *child = &zone->windows[i];
      if (child->parent == id && layer(child->role) == pass)
        at = stack(zone, child->id, ids, capacity, at);
    }
  return at;
}

size_t nkwx_zone_stack(const nkwx_zone *zone, uint64_t id, uint64_t *ids,
                       size_t capacity) {
  return find(zone, id) ? stack(zone, id, ids, capacity, 0) : 0;
}
