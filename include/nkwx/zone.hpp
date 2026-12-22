// C++20 interface to nkwx/zone.h.
#pragma once

#include <nkwx/zone.h>

#include <cstdint>
#include <new>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace nkwx {

using Rect = nkwx_rect;
using Screen = nkwx_screen;

enum class Role {
  Window = NKWX_ROLE_WINDOW,
  Dialog = NKWX_ROLE_DIALOG,
  Modal = NKWX_ROLE_MODAL,
  Tool = NKWX_ROLE_TOOL,
  Popup = NKWX_ROLE_POPUP,
};

class Zone {
public:
  Zone() : zone_(nkwx_zone_create()) {
    if (!zone_)
      throw std::bad_alloc();
  }
  ~Zone() { nkwx_zone_destroy(zone_); }
  Zone(Zone &&other) noexcept : zone_(std::exchange(other.zone_, nullptr)) {}
  Zone &operator=(Zone &&other) noexcept {
    std::swap(zone_, other.zone_);
    return *this;
  }
  Zone(const Zone &) = delete;
  Zone &operator=(const Zone &) = delete;

  void setScreens(std::span<const Screen> screens) {
    if (!nkwx_zone_set_screens(zone_, screens.data(), screens.size()))
      throw std::bad_alloc();
  }
  // Id 0 means no window.
  void add(std::uint64_t id, Role role) {
    if (id && !nkwx_zone_add(zone_, id, static_cast<nkwx_role>(role)))
      throw std::bad_alloc();
  }
  void remove(std::uint64_t id) { nkwx_zone_remove(zone_, id); }
  bool setParent(std::uint64_t id, std::uint64_t parent) {
    return nkwx_zone_set_parent(zone_, id, parent);
  }
  std::uint64_t parent(std::uint64_t id) const {
    return nkwx_zone_parent(zone_, id);
  }
  Rect place(std::uint64_t id, Rect requested, bool positioned) {
    return nkwx_zone_place(zone_, id, requested, positioned);
  }
  // `follow(id, rect)` for each child that moved with it.
  template <typename Follow>
  void moved(std::uint64_t id, Rect rect, Follow &&follow) {
    using F = std::remove_reference_t<Follow>;
    nkwx_zone_moved(
        zone_, id, rect,
        [](void *data, std::uint64_t child, nkwx_rect to) {
          (*static_cast<F *>(data))(child, to);
        },
        const_cast<void *>(static_cast<const void *>(&follow)));
  }
  std::vector<std::uint64_t> stack(std::uint64_t id) const {
    std::vector<std::uint64_t> ids(nkwx_zone_stack(zone_, id, nullptr, 0));
    nkwx_zone_stack(zone_, id, ids.data(), ids.size());
    return ids;
  }

private:
  nkwx_zone *zone_;
};

} // namespace nkwx
