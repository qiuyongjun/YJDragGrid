# YJDragGrid

[![CI](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml/badge.svg)](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Release](https://img.shields.io/github/v/release/qiuyongjun/YJDragGrid)](https://github.com/qiuyongjun/YJDragGrid/releases)

A draggable card grid for Qt Widgets: reorder with the mouse or the keyboard, without the state machine collapsing at the edges.

Most drag-grid examples only cover the happy path from press to drop. YJDragGrid treats lifetime, focus and grab ownership, and animation-versus-layout conflicts as contract: a card destroyed externally mid-drag, a `clear()`, an insert, a column change or the container's own destruction all leave no dangling pointers and no stuck state machine.

> **中文文档**: [README.md](README.md)

## Features

- Mouse reordering with edge auto-scroll
- Full keyboard path: `Space` to pick up, arrows to move, `Enter` to drop, `Escape` to cancel
- Per-card drag handles resolved by a provider, so the whole card does not have to be draggable
- Drag lifecycle signals plus `isDragging()`, so callers keep no shadow state
- All 16 `Q_PROPERTY` entries carry `NOTIFY` signals, usable from Designer and property bindings
- Configurable column count, minimum cell size, equal cell sizing and incomplete-row filling
- Pure Qt Widgets, no third-party dependencies; Qt 5.15+ / Qt 6.x

## Preview

![Drag and drop reordering preview](docs/preview.gif)

## Quick Start

Adding a drag grid to an existing Qt Widgets project takes three steps.

**1. Add the dependency**

```cmake
include(FetchContent)
FetchContent_Declare(YJDragGrid
    GIT_REPOSITORY https://github.com/qiuyongjun/YJDragGrid.git
    GIT_TAG v0.5.0)          # pin a tag, don't track master
FetchContent_MakeAvailable(YJDragGrid)

target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

> This README documents the constructor on the current development line, `DragGridWidget(QWidget *parent)`. In 0.5.x it is still `DragGridWidget(QScrollArea *, QWidget *)`; when pinning an older tag, follow the docs inside that tag.

**2. Put a grid on screen**

```cpp
#include <YJDragGrid/DragGridWidget.h>

auto *grid = new YJDragGrid::DragGridWidget(parent);  // Designer promotion uses the same signature
grid->setColumnCount(4);
grid->setMinimumCellSize(QSize(220, 160));            // default is 400x300: a narrow window fits one column
grid->setDragEnabled(true);                           // dragging is off by default
grid->addWidget(new MyCardWidget);
containerLayout->addWidget(grid);
```

**3. Persist the order**

```cpp
connect(grid, &YJDragGrid::DragGridWidget::orderUpdated, this,
        [](const QList<QWidget *> &order) { /* store `order` */ });
```

### Three ways to add it

**FetchContent / add_subdirectory** (source builds, recommended)

```cmake
add_subdirectory(path/to/YJDragGrid)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

When used as a subdirectory, examples, tests and the install rules stay off by default (`YJDRAGGRID_INSTALL` follows whether this is the top-level project), so the host's install tree is not polluted. The Qt major version follows the host: if it has already run `find_package` for Qt5 or Qt6, the library links that same major version instead of silently picking the other one on a machine that has both.

**install + find_package** (multi-project or cached CI)

```bash
cmake -S . -B build -DYJDRAGGRID_BUILD_EXAMPLES=OFF -DYJDRAGGRID_BUILD_TESTS=OFF
cmake --build build --config Release
cmake --install build --prefix /path/to/install
```

```cmake
find_package(YJDragGrid 0.6 CONFIG REQUIRED)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

During 0.x the package version file only accepts the same minor version: `find_package(YJDragGrid 0.4)` will not resolve to 0.5, because minor releases may change the public API. From 1.0 on, compatibility follows the major version.

**Copy `include/` and `src/`** (not recommended): enable `CMAKE_AUTOMOC` yourself and define `YJDRAGGRID_STATIC`, otherwise symbols resolve as dllimport on Windows and linking fails.

### Integration notes

- **Dragging is off by default**; call `setDragEnabled(true)`.
- **Auto-scroll needs no scroll-area argument**: put the grid inside a `QScrollArea` (directly or in a layout within it) and the nearest `QScrollArea` ancestor is resolved when a drag starts. Use `setScrollArea()` to point at a different one; `setScrollArea(nullptr)` disables auto-scroll and stops ancestor resolution.
- **Default cell size is 400x300 with 4 columns**: a narrow window fits one column or shows a horizontal scrollbar, so call `setMinimumCellSize()` with your real card size first.
- **Use `widgetCount()` for the card total**, not `count()`: the latter includes non-widget layout items such as spacers.
- **`Space` is taken over by the grid while dragging is enabled**: with focus on a button inside a card, `Space` starts a keyboard drag instead of clicking it. Text inputs, combo boxes, sliders and scroll areas inside a card keep their normal space handling.

## Requirements

- Qt 5.15+ or Qt 6.x
- CMake 3.16+
- C++17 compiler

## Build

### With CMakePresets (recommended)

The repository ships `CMakePresets.json` (requires CMake 3.21+) and reads the Qt location from the `QTDIR` environment variable:

```bash
cmake --preset debug        # Ninja + Debug: library, demo and tests
cmake --build --preset debug
ctest --preset debug

cmake --preset release      # Ninja + Release: library and tests only
cmake --preset vs2022       # Visual Studio 2022 x64 (Windows)
cmake --preset sanitizers   # ASan/UBSan, GCC/Clang only
```

Without `QTDIR`, pass `-DCMAKE_PREFIX_PATH=/path/to/qt` explicitly.

### Manual build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Run the demo:

```bash
./build/YJDragGridDemo
```

Run the tests:

```bash
ctest --test-dir build --output-on-failure
```

### Use as a library

The three ways to add it and a minimal integration example are in [Quick Start](#quick-start) above; the commands in this section only build and test the library itself.

The legacy `DragGrid` target and the `<DragGridWidget.h>` / `<DragGridLayout.h>` include paths are kept as compatibility aliases. The two headers are deprecated (compiling a file that includes one prints a notice) and will be removed in 1.0; new code should use `YJDragGrid::YJDragGrid` and `<YJDragGrid/DragGridWidget.h>`.

## API Overview

See [docs/api.md](docs/api.md) for the public behavior contract.

- `DragGridWidget(QWidget *parent = nullptr)` — Create the grid container. Designer promotion can only pass `parent`, so the scroll area for edge auto-scroll is resolved along the parent chain when a drag starts.
- `QScrollArea *scrollArea() const` / `void setScrollArea(QScrollArea *)` — Get or set the effective scroll area; `setScrollArea(nullptr)` disables auto-scroll and stops ancestor resolution.
- `void setDragEnabled(bool enable)` — Enable or disable drag-and-drop reordering.
- `bool isDragging() const` — Whether a drag is in progress (mouse or keyboard); already `true` inside a `dragStarted` slot and `false` inside `dragFinished` / `dragCanceled`.
- `void setColumnCount(int count)` — Set the number of columns.
- `void setMinimumCellSize(const QSize &size)` — Set the minimum cell size.
- `void setEqualCellSizeEnabled(bool enable)` — Make all cells the same width.
- `void setFillIncompleteRowEnabled(bool enable)` — Fill incomplete rows by spreading their remaining items across the row.
- `void setCompactWhenSparseEnabled(bool enable)` — Compatibility alias for `setFillIncompleteRowEnabled`.
- `void addWidget(QWidget *widget)` — Append an item; `void insertWidget(int index, QWidget *widget)` — Insert an item by `widgets()` order, clamping out-of-range indices.
- `void removeWidget(QWidget *widget)` / `void deleteWidget(QWidget *widget)` / `QWidget *takeWidget(int index)` — Remove items (`takeWidget` indexes by `widgets()` order).
- `void clear()` — Remove and destroy all items.
- `int count() const` / `int widgetCount() const` / `QList<QWidget *> widgets() const` — Query current items; `count()` includes non-widget layout items, which occupy a grid slot as well, while `widgetCount()` counts managed widgets only.
- `void orderChanged()` — Signal emitted when the user reorders items by dragging.
- `void itemMoved(int from, int to)` — Signal emitted with the moved item's original and final index.
- `void orderUpdated(const QList<QWidget *> &widgets)` — Signal emitted with the complete order after a user reorder.
- `void dragStarted(QWidget *)` / `void dragPlaceholderChanged(int)` / `void dragCanceled()` / `void dragFinished(QWidget *, int from, int to)` — Drag lifecycle signals; see [docs/api.md](docs/api.md) for ordering and semantics.
- `QWidget *widgetAt(int index)` / `int indexOf(const QWidget *)` — Look up a widget and its index in `widgets()` order.
- `bool moveWidget(int from, int to)` — Reorder a widget to its final position; out-of-range indices or a no-op move return `false`. An active drag is canceled first, and reorder signals are emitted on success.
- `int dragThreshold() / void setDragThreshold(int)` — Pixel distance before a press becomes a drag.
- `qreal ghostScale() / void setGhostScale(qreal)` — Scale factor of the drag ghost (default 1.05, clamped to 1.0–3.0).
- `int animationDuration() / void setAnimationDuration(int)` — Layout transition duration in milliseconds (default 200).
- `int scrollTimerInterval() / void setScrollTimerInterval(int)` — Auto-scroll timer interval in milliseconds (default 16).
- `QWidget *dragHandle() / void setDragHandle(QWidget *)` — Optional handle widget; only presses inside the handle start a drag. Do not put mouse-accepting controls (such as buttons) inside the handle; presses on them never reach the grid and cannot start a drag.
- `int autoScrollMargin() / void setAutoScrollMargin(int)` — Distance from viewport edge that triggers auto-scroll (default 40; capped at half the smaller viewport dimension).
- `int autoScrollMaxSpeed() / void setAutoScrollMaxSpeed(int)` — Maximum auto-scroll speed in pixels (default 16).
- `qreal placeholderOpacity() / void setPlaceholderOpacity(qreal)` — Opacity of the drop placeholder (default 0.5, clamped to 0.0–1.0).
- `int placeholderPulseDuration() / void setPlaceholderPulseDuration(int)` — Placeholder pulse duration in milliseconds (default 800; `0` disables the pulse).
- `QString emptyText() / void setEmptyText(const QString &)` — Text shown when the grid has no items.
- `bool emptyStateVisible() / void setEmptyStateVisible(bool)` — Show or hide the empty-state text.

> An empty grid reserves a preferred height of roughly 120 px (`minimumSize()` still reports the margins only), so the empty-state text stays visible inside a plain layout without wrapping the grid in a scroll area.

### Keyboard Reordering

When a child widget has focus and `setDragEnabled(true)` is active:

- `Space` — Pick up the focused card.
- `Arrow keys` — Move the drop placeholder; the viewport scrolls automatically if the placeholder moves out of view.
- `Enter` — Drop the card at the placeholder position.
- `Escape` — Cancel the drag and keep the current order, returning focus to the dragged card.

> **Note:** With dragging enabled, `Space` takes priority over activation of focusable controls inside a card; otherwise a focused button would consume `Space` and keyboard pickup would never work. Text inputs, combo boxes, sliders and scroll areas inside a card keep their normal `Space` behavior, so typing spaces still works. Arrow keys, `Enter` and `Escape` are only intercepted while a drag is active. With `dragEnabled = false` the grid intercepts nothing.

> **Note:** Calling `setDragEnabled(false)` while a drag is in progress cancels the drag without changing the current order; it does not drop the card at the current placeholder.

### Appearance

The placeholder ships with a default look (translucent highlight fill plus a panel frame), so drag feedback is visible without a stylesheet. Any `#GridPlaceholder` rule overrides it completely:

```css
#GridPlaceholder {
    background-color: rgba(74, 144, 226, 0.15);
    border: 2px dashed #4a90e2;
    border-radius: 12px;
}
```

The empty-state label uses object name `GridEmptyState`; the drag ghost uses `GridDragGhost`.

### Drag Handle

By default the whole card is draggable. To restrict dragging to a specific sub-widget (e.g. a title bar), use `setDragHandle(widget)`. The handle widget must be a descendant of the cards added to `DragGridWidget`; ownership remains with the card. Do not put mouse-accepting controls (such as buttons) inside the handle subtree: they consume the press before the grid sees it, so dragging never starts. Use a passive widget such as `QLabel` for a read-only handle.

When each card has its own title bar, resolve the handle per card with `setDragHandleProvider(...)` instead of sharing one global handle:

```cpp
grid->setDragHandleProvider([](QWidget *card) -> QWidget * {
    return card->findChild<QWidget *>(QStringLiteral("cardHeader"));
});
```

The provider runs on every press; returning `nullptr` makes that whole card draggable. Setting a provider disables `setDragHandle()`.

## When to Use It

YJDragGrid is not a `QGridLayout` replacement. It fills the gap Qt Widgets leaves for dynamic card grids.

| Situation | Choice |
|---|---|
| Dashboards, plugin panels, asset managers: dozens of cards, added, removed and reordered | YJDragGrid |
| Fixed forms and static layouts | `QGridLayout` |
| Tens of thousands of rows needing virtualization | `QListView` / `QTableView` with a custom delegate |
| Row/column spanning, masonry, QML | Out of scope |

### Shipped in v0.5.0

- Drag lifecycle signals: `dragStarted`, `dragPlaceholderChanged`, `dragCanceled` and `dragFinished`, so business code can persist state, update buttons and show hints.
- Per-card drag handles: `setDragHandleProvider(...)` resolves a handle per card instead of one global widget.
- Query and reorder API: `widgetAt(index)`, `indexOf(widget)`, `widgetCount()` and `moveWidget(from, to)`, so callers no longer have to work with the `widgets()` result directly.
- The grid holds the keyboard grab during a drag, so `Escape` cancels a mouse drag and keyboard-drag keystrokes are not lost.
- Boundary tests and documentation: dragging while deleting, disabling, clearing or inserting widgets, destroying a managed widget externally, plus the signals and lifetime rules of programmatic reordering.

### Explicitly out of scope

- Responsive column counts: the current use cases are fixed-rule grids of equally sized cards.
- Masonry layouts, row/column spanning cards and QML support: these significantly widen the scope of the QWidget version.
- Virtualization for large item counts: `DragGridWidget` targets a small to medium number of QWidget cards; large data sets are a separate `YJDragGridView` question.

## Project Layout

```
.
├── include/YJDragGrid/     # Public headers
├── src/                    # Library implementation
├── examples/basic/         # Demo application
├── tests/                  # Unit tests (including the installed-package consumer)
├── docs/                   # API contract, release checklist and preview image
├── cmake/                  # CMake package config template
├── CMakeLists.txt          # Build configuration
└── .github/workflows/      # CI configuration
```

## Contributing

Contributions are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines on how to submit issues and pull requests.

## Code of Conduct

This project follows the [Contributor Covenant Code of Conduct](CODE_OF_CONDUCT.md).

## License

This project is licensed under the [MIT License](LICENSE).

## Author

- GitHub: [@qiuyongjun](https://github.com/qiuyongjun)
