# YJDragGrid

[![CI](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml/badge.svg)](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Release](https://img.shields.io/github/v/release/qiuyongjun/YJDragGrid)](https://github.com/qiuyongjun/YJDragGrid/releases)

A draggable card grid for Qt Widgets: reorder with the mouse or the keyboard, without dangling pointers or a stuck state machine when cards are deleted or cleared, columns change, or the container is destroyed mid-drag.

Mouse/keyboard reordering, edge auto-scroll and per-card drag handles; pure Qt Widgets with no third-party dependencies.

![Drag and drop reordering preview](docs/preview.gif)

> **中文文档**: [README.md](README.md)

> Just want to see it? Clone the repo, then run `cd YJDragGrid && cmake --preset debug && cmake --build --preset debug` and start `build/debug/examples/basic/YJDragGridDemo` (requires CMake 3.21+ and `QTDIR`).

See [`examples/quickstart/main.cpp`](examples/quickstart/main.cpp) for a complete runnable integration example. CI builds it on every example build.

## Quick Start

Requires Qt 5.15+ or Qt 6.x, CMake 3.16+ and a C++17 compiler. Five steps to add a grid to an existing project; this section targets the latest release, `v1.0.1`.

### 1. Add the dependency

```cmake
include(FetchContent)
FetchContent_Declare(YJDragGrid
    GIT_REPOSITORY https://github.com/qiuyongjun/YJDragGrid.git
    GIT_TAG v1.0.1)          # pin a tag, don't track master
FetchContent_MakeAvailable(YJDragGrid)

target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

If you use a prebuilt archive from GitHub Releases instead: the Windows `-Windows-msvc-x64-` zip is an MSVC x64 Release static library (not link-compatible with MinGW or an MSVC `Debug` target). For other toolchains, build configurations or Qt versions, prefer the source integration above.

### 2. Create the grid

```cpp
#include <QScrollArea>
#include <YJDragGrid/DragGridWidget.h>

// assumes an existing QScrollArea scrollArea
// parent is optional; the scroll area is resolved when a drag starts
auto *grid = new YJDragGrid::DragGridWidget;
grid->setColumnCount(4);                    // default: 4 columns
grid->setMinimumCellSize(QSize(220, 160));  // default 400x300; equal-width cells stretch to fit
grid->setDragEnabled(true);                 // dragging is off by default

scrollArea.setWidgetResizable(true);        // without this, the grid won't resize with the viewport
scrollArea.setWidget(grid);                 // inside a scroll area, dragging near the edge auto-scrolls
```

### 3. Add cards

```cpp
#include <QLabel>
#include <QVBoxLayout>

auto makeCard = [](const QString &title) {
    auto *card = new QWidget;
    card->setFocusPolicy(Qt::StrongFocus);  // keyboard reordering needs the card or a child to be focusable
    card->setMinimumSize(180, 120);         // a minimum larger than setMinimumCellSize grows the cells

    auto *layout = new QVBoxLayout(card);
    layout->addWidget(new QLabel(title, card));
    return card;
};

// titles is your list of card titles
for (const QString &title : titles)
    grid->addWidget(makeCard(title));       // any QWidget can be a card
```

### 4. Persist the order

```cpp
connect(grid, &YJDragGrid::DragGridWidget::orderUpdated, this,
        [](const QList<QWidget *> &order) {
            // fires after the order changes (user drag or a successful moveWidget); persist again after adding or removing cards
            // store a stable ID on each card: card->setProperty("cardId", id)
            for (QWidget *card : order) {
                // save by card->property("cardId")
            }
        });
```

### 5. Run

Build and run your app. If you can drag a card, press `Space` with a card focused, and `orderUpdated` fires after a reorder that changes the order, the integration is done.

## Next

- [Usage guide](docs/guide.en.md): drag handles, keyboard, appearance, full API, build and installation
- [API contract](docs/api.md) covers signal order, lifetime and edge cases. See the [Chinese version](docs/api.zh.md) too.
- [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)

MIT License · Author [@qiuyongjun](https://github.com/qiuyongjun)
