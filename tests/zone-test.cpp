#include <nkwx/zone.hpp>

#include <cstdio>
#include <cstdlib>
#include <utility>

namespace {

int failures = 0;

void check(bool condition, int line) {
  if (!condition) {
    std::fprintf(stderr, "zone-test.cpp:%d\n", line);
    ++failures;
  }
}

} // namespace

int main() {
  nkwx::Zone zone;
  const nkwx::Screen screen{{0, 0, 1920, 1080}, {0, 0, 1920, 1080}};
  zone.setScreens({&screen, 1});
  zone.add(1, nkwx::Role::Window);
  zone.add(2, nkwx::Role::Dialog);
  zone.add(3, nkwx::Role::Modal);
  check(zone.setParent(2, 1), __LINE__);
  check(zone.setParent(3, 2), __LINE__);
  check(zone.parent(3) == 2, __LINE__);

  zone.moved(1, {0, 0, 1000, 800}, [](std::uint64_t, nkwx::Rect) {});
  const auto placed = zone.place(2, {0, 0, 200, 100}, false);
  check(placed.x == 400 && placed.y == 350, __LINE__);
  zone.place(3, {450, 400, 50, 50}, true);

  int moved = 0;
  nkwx::Rect last{};
  zone.moved(1, {100, 0, 1000, 800}, [&](std::uint64_t id, nkwx::Rect rect) {
    ++moved;
    if (id == 3)
      last = rect;
  });
  check(moved == 2 && last.x == 550 && last.y == 400, __LINE__);

  nkwx::Zone other = std::move(zone);
  const auto order = other.stack(1);
  check(order.size() == 3 && order[0] == 1 && order[1] == 2 && order[2] == 3,
        __LINE__);
  other.remove(2);
  check(other.parent(3) == 1, __LINE__);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
