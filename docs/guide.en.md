# YJDragGrid Usage Guide

Advanced usage, the full API list, build and installation options that no longer live in the README. For drag behavior details (signal order, lifetime, edge cases), see the [API contract](api.md) or the [Chinese version](api.zh.md).

For a complete runnable integration example, see [`examples/quickstart/main.cpp`](../examples/quickstart/main.cpp). It is built with the examples and compiled by CI.

## Drag handles

The whole card is draggable by default. To start drags only from a title bar or similar area, use `setDragHandle()`:

```cpp
grid->setDragHandle(titleBar);
```

When every card has its own header, resolve the handle per card instead:

```cpp
grid->setDragHandleProvider([](QWidget *card) -> QWidget * {
    return card->findChild<QWidget *>(QStringLiteral("cardHeader"));
});
```

The provider runs on every press; returning `nullptr` makes that whole card draggable. Setting a provider disables `setDragHandle()`. The handle must be a descendant of a card already added to the grid; ownership remains with the card.

Do not put mouse-accepting controls such as buttons inside the handle subtree: they consume the press before the grid sees it, so dragging never starts. Use a passive widget such as `QLabel` for a read-only handle.

## Keyboard reordering

When a child widget has focus and dragging is enabled:

| Key | Action |
|---|---|
| `Space` | Pick up the focused card |
| Arrow keys | Move the placeholder; scrolls when it leaves the viewport |
| `Enter` | Drop the card at the placeholder |
| `Escape` | Cancel, keep the current order, return focus to the card |

With dragging enabled, `Space` takes priority over activating focusable controls inside a card. Text inputs, combo boxes, sliders and scroll areas keep their normal space handling. Arrow keys, `Enter` and `Escape` are only intercepted while a drag is active. Calling `setDragEnabled(false)` mid-drag cancels it without changing the order.

## Appearance

The placeholder ships with a default look (translucent highlight fill plus a panel frame), so drag feedback is visible without a stylesheet. Any `#GridPlaceholder` rule overrides the default background and frame; a semi-transparent `background-color` is painted over the built-in fill, so use an opaque color when the exact tone matters:

```css
#GridPlaceholder {
    background-color: rgba(74, 144, 226, 0.15);
    border: 2px dashed #4a90e2;
    border-radius: 12px;
}
```

The empty-state label uses object name `GridEmptyState`; the drag ghost uses `GridDragGhost`.

## Full API

See the [API contract](api.md) for the public behavior.

- `DragGridWidget(QWidget *parent = nullptr)` — Create the grid container; the scroll area is resolved along the parent chain when a drag starts.
- `QScrollArea *scrollArea() const` / `void setScrollArea(QScrollArea *)` — Get or set the effective scroll area; `setScrollArea(nullptr)` disables auto-scroll and stops ancestor resolution.
- `bool dragEnabled() const` / `void setDragEnabled(bool enable)` — Query or enable/disable drag-and-drop reordering.
- `bool isDragging() const` — Whether a drag is in progress (mouse or keyboard); already `true` inside a `dragStarted` slot and `false` on entry to `dragFinished` / `dragCanceled`.
- `int columnCount() const` / `void setColumnCount(int count)` — Query or set the number of columns.
- `QSize minimumCellSize() const` / `void setMinimumCellSize(const QSize &size)` — Query or set the minimum cell size.
- `bool equalCellSizeEnabled() const` / `void setEqualCellSizeEnabled(bool enable)` — Query or make all cells the same width.
- `bool fillIncompleteRowEnabled() const` / `void setFillIncompleteRowEnabled(bool enable)` — Query or fill incomplete rows by spreading their remaining items across the row.
- `void addWidget(QWidget *widget)` — Append an item; `void insertWidget(int index, QWidget *widget)` — Insert an item by `widgets()` order, clamping out-of-range indices. Added widgets are shown (hide a card after adding it if it must start hidden).
- `void removeWidget(QWidget *widget)` / `QWidget *takeWidget(int index)` — Remove items (`takeWidget` indexes by `widgets()` order). Removed widgets are hidden and unparented and are owned by the caller afterwards; call `show()` before displaying them outside the grid — re-adding to a grid shows them automatically.
- `void deleteWidget(QWidget *widget)` — Remove an item and schedule it for destruction with `deleteLater()`; do not access, show or re-add the object afterwards.
- `void clear()` — Remove all items and schedule them for destruction with `deleteLater()`.
- `int count() const` / `int widgetCount() const` / `QList<QWidget *> widgets() const` — Query current items; `count()` includes non-widget layout items, which occupy a grid slot as well, while `widgetCount()` counts managed widgets only.
- `void orderChanged()` — Signal emitted after a reorder that changes the order (user drag or a successful `moveWidget`).
- `void itemMoved(int from, int to)` — Signal emitted with the moved item's original and final index after a reorder that changes the order.
- `void orderUpdated(const QList<QWidget *> &widgets)` — Signal emitted with the complete order after a reorder that changes the order.
- `void dragStarted(QWidget *)` / `void dragPlaceholderChanged(int)` / `void dragCanceled()` / `void dragFinished(QWidget *, int from, int to)` — Drag lifecycle signals; see [api.md](api.md) for ordering and semantics.
- `QWidget *widgetAt(int index)` / `int indexOf(const QWidget *)` — Look up a widget and its index in `widgets()` order.
- `bool moveWidget(int from, int to)` — Reorder a widget to its final position; out-of-range indices or a no-op move return `false`. An active drag is canceled first and the move is then re-resolved by card identity (`false` if either card is gone); reorder signals are emitted on success. If a `dragCanceled()` slot starts a new drag, the call also returns `false`, leaving the new drag untouched.
- `int dragThreshold() / void setDragThreshold(int)` — Pixel distance before a press becomes a drag (default 6).
- `qreal ghostScale() / void setGhostScale(qreal)` — Scale factor of the drag ghost (default 1.05, clamped to 1.0–3.0).
- `int animationDuration() / void setAnimationDuration(int)` — Layout transition duration in milliseconds (default 200).
- `int scrollTimerInterval() / void setScrollTimerInterval(int)` — Auto-scroll timer interval in milliseconds (default 16).
- `QWidget *dragHandle() / void setDragHandle(QWidget *)` — Optional handle widget; only presses inside the handle start a drag.
- `DragHandleProvider dragHandleProvider() const / void setDragHandleProvider(DragHandleProvider provider)` — Per-card handle resolver; returning `nullptr` makes that card fully draggable, and setting a provider disables `setDragHandle()`.
- `int autoScrollMargin() / void setAutoScrollMargin(int)` — Distance from viewport edge that triggers auto-scroll (default 40; capped at half the smaller viewport dimension).
- `int autoScrollMaxSpeed() / void setAutoScrollMaxSpeed(int)` — Maximum auto-scroll speed in pixels (default 16).
- `qreal placeholderOpacity() / void setPlaceholderOpacity(qreal)` — Opacity of the drop placeholder (default 0.5, clamped to 0.0–1.0).
- `int placeholderPulseDuration() / void setPlaceholderPulseDuration(int)` — Placeholder pulse duration in milliseconds (default 800; `0` disables the pulse).
- `QString emptyText() / void setEmptyText(const QString &)` — Text shown when the grid has no items.
- `bool emptyStateVisible() / void setEmptyStateVisible(bool)` — Show or hide the empty-state text.

> An empty grid reserves a preferred height of roughly 120 px (`minimumSize()` still reports the margins only), so the empty-state text stays visible inside a plain layout.

## Build and test

Requires Qt 5.15+ or Qt 6.x, CMake 3.16+ (3.21+ for presets) and a C++17 compiler.

```bash
cmake --preset debug        # Ninja + Debug: library, demo and tests
cmake --build --preset debug
ctest --preset debug

# Build the complete integration example by itself
cmake --build --preset debug --target YJDragGridQuickStart

cmake --preset release      # Ninja + Release: library and tests only
cmake --preset vs2022       # Visual Studio 2022 x64 (Windows)
cmake --preset sanitizers   # ASan/UBSan, GCC/Clang only
```

The Qt location is read from the `QTDIR` environment variable; otherwise pass `-DCMAKE_PREFIX_PATH=/path/to/qt`. Without presets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
```

The complete integration example target is `YJDragGridQuickStart`; with Ninja Debug its executable is in `build/debug/examples/quickstart/`. The basic demo is in `build/debug/examples/basic/`. Multi-config generators add a configuration directory to these paths. On Windows, if the Qt DLLs are not found, add `%QTDIR%\bin` to `PATH` before running.

## Installation and integration

You can also use the prebuilt archives from GitHub Releases (extract them and point `CMAKE_PREFIX_PATH` at the extracted folder). The Windows prebuilt zip, named `YJDragGrid-<tag>-Windows-msvc-x64-qt<5|6>.zip`, is an **MSVC x64 Release static library**: MinGW cannot link it, and an MSVC `Debug` target linking it directly hits CRT / `_ITERATOR_DEBUG_LEVEL` mismatches. For MinGW, `Debug` builds or other Qt versions, prefer FetchContent / `add_subdirectory` source integration below.

### install + find_package

```bash
cmake -S . -B build -DYJDRAGGRID_BUILD_EXAMPLES=OFF -DYJDRAGGRID_BUILD_TESTS=OFF
cmake --build build --config Release
cmake --install build --prefix /path/to/install
```

```cmake
find_package(YJDragGrid 1.0 CONFIG REQUIRED)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

From 1.0 on, compatibility follows the major version: `find_package(YJDragGrid 1.0)` accepts later 1.x releases.

### add_subdirectory

```cmake
add_subdirectory(path/to/YJDragGrid)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

When added as a subdirectory, examples, tests and install rules stay off by default (`YJDRAGGRID_INSTALL` follows whether this is the top-level project), and the Qt major version follows the host's existing Qt target.

### Copying the sources

Not recommended: you must enable `CMAKE_AUTOMOC` yourself and define `YJDRAGGRID_STATIC`, otherwise symbols resolve as dllimport on Windows and linking fails.

## When to use it

| Situation | Choice |
|---|---|
| Dashboards, plugin panels, asset managers: dozens of cards, added, removed and reordered | YJDragGrid |
| Fixed forms and static layouts | `QGridLayout` |
| Tens of thousands of rows needing virtualization | `QListView` / `QTableView` with a custom delegate |
| Row/column spanning, masonry, QML | Out of scope |

Not included: reordering across grids or applications, content-adaptive card heights, responsive column counts, spanning cards, QML and large-item virtualization. See [CHANGELOG.md](../CHANGELOG.md) for version history.
