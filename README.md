# nkwx-zone

Where a compositor puts the windows that belong to another window: dialogs, tool
palettes, menus and tooltips. Programs written for systems where they place those
windows themselves — Wine and Proton, CAD and other multi-window programs under
XWayland — expect their positions to be kept; a tiling compositor otherwise centres
or tiles them, or pushes menus off the panels they open over.

A zone tracks windows by id, the window each belongs to and the screens. It:

- keeps a position the program chose (X11 `PPosition`/`USPosition`, configure
  requests), on the usable part of its screen;
- opens the rest centred over the window they belong to;
- leaves menus and tooltips (override-redirect) exactly where the program put them,
  unless no screen shows them;
- moves children with their parent when the compositor moves it, and back to where
  they were after being pushed against a screen edge;
- gives the stacking order: each window under its children, modal dialogs and then
  popups on top.

The core is C11 with no dependencies (`nkwx/zone.h`); `nkwx/zone.hpp` is its C++20
interface. LunaDash uses it for XWayland and xdg child windows.

```sh
meson setup build
meson test -C build
```

As a Meson subproject it provides the `nkwx-zone` dependency; installed, a
`nkwx-zone` pkg-config file.
