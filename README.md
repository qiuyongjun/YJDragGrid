# YJDragGrid

[![CI](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml/badge.svg)](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Release](https://img.shields.io/github/v/release/qiuyongjun/YJDragGrid)](https://github.com/qiuyongjun/YJDragGrid/releases)

Qt Widgets 的拖拽卡片网格：鼠标和键盘都能重排，拖拽中被删除、清空、改列数或容器析构也不会留下悬垂指针和卡死的状态机。

支持鼠标/键盘重排、边缘自动滚动、每卡片拖拽手柄；纯 Qt Widgets，无第三方依赖。

![拖拽重排效果预览](docs/preview.gif)

> **English README**: [README.en.md](README.en.md)

> 只想先看效果？克隆后执行 `cd YJDragGrid && cmake --preset debug && cmake --build --preset debug`，运行 `build/debug/examples/basic/YJDragGridDemo`（需要 CMake 3.21+ 并设置 `QTDIR`）。

完整可运行的最小接入示例见 [`examples/quickstart/main.cpp`](examples/quickstart/main.cpp)，CI 会持续编译它。

## 快速开始

需要 Qt 5.15+ / Qt 6.x、CMake 3.16+、C++17。按下面五步接进现有工程；示例基于最新发布 `v1.0.1`。

### 1. 引入依赖

```cmake
include(FetchContent)
FetchContent_Declare(YJDragGrid
    GIT_REPOSITORY https://github.com/qiuyongjun/YJDragGrid.git
    GIT_TAG v1.0.1)          # 固定 tag，不要跟 master
FetchContent_MakeAvailable(YJDragGrid)

target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

若改用 GitHub Releases 的预编译包：Windows 的 `-Windows-msvc-x64-` zip 是 MSVC x64 Release 静态库（MinGW 或 MSVC `Debug` 工程不能直接用）；其他工具链、构建配置或 Qt 版本建议用上面的源码引入。

### 2. 创建网格

```cpp
#include <QScrollArea>
#include <YJDragGrid/DragGridWidget.h>

// 假设已有 QScrollArea scrollArea
// parent 可省略，滚动区在拖拽开始时自动解析
auto *grid = new YJDragGrid::DragGridWidget;
grid->setColumnCount(4);                    // 默认 4 列
grid->setMinimumCellSize(QSize(220, 160));  // 默认 400×300；等宽单元格会按可用宽度拉伸
grid->setDragEnabled(true);                 // 拖拽默认关闭

scrollArea.setWidgetResizable(true);        // 不加这行，网格不会随视口拉伸
scrollArea.setWidget(grid);                 // 放进滚动区，拖到边缘会自动滚动
```

### 3. 添加卡片

```cpp
#include <QLabel>
#include <QVBoxLayout>

auto makeCard = [](const QString &title) {
    auto *card = new QWidget;
    card->setFocusPolicy(Qt::StrongFocus);  // 键盘重排要求卡片或子控件能获得焦点
    card->setMinimumSize(180, 120);         // 超过 setMinimumCellSize 会把单元格撑大

    auto *layout = new QVBoxLayout(card);
    layout->addWidget(new QLabel(title, card));
    return card;
};

// titles 是卡片标题列表
for (const QString &title : titles)
    grid->addWidget(makeCard(title));       // 卡片可以是任意 QWidget
```

### 4. 保存顺序

```cpp
connect(grid, &YJDragGrid::DragGridWidget::orderUpdated, this,
        [](const QList<QWidget *> &order) {
            // 顺序变化后触发（用户拖拽或成功的 moveWidget）；增删卡片后需自己再保存一次
            // 建议给卡片设置稳定 ID：card->setProperty("cardId", id)
            for (QWidget *card : order) {
                // 按 card->property("cardId") 落库
            }
        });
```

### 5. 运行

构建并运行你的工程。能拖动卡片、焦点在卡片上按 `Space` 能拾取、改变顺序后 `orderUpdated` 触发，就接好了。

## 下一步

- [使用指南](docs/guide.md)：拖拽手柄、键盘操作、外观定制、完整 API、构建与安装
- [中文 API 行为契约](docs/api.zh.md) 与 [英文版](docs/api.md)，说明信号顺序、生命周期和边界条件。
- [更新日志](CHANGELOG.md) · [贡献指南](CONTRIBUTING.md)

MIT 许可证 · 作者 [@qiuyongjun](https://github.com/qiuyongjun)
