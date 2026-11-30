# YJDragGrid

[![CI](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml/badge.svg)](https://github.com/qiuyongjun/YJDragGrid/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Release](https://img.shields.io/github/v/release/qiuyongjun/YJDragGrid)](https://github.com/qiuyongjun/YJDragGrid/releases)

Qt Widgets 的拖拽卡片网格：鼠标和键盘都能重排，边界情况下状态机不塌。

多数拖拽网格示例只处理「拖动—放下」这一条顺利路径。YJDragGrid 把拖拽期间的对象生命周期、焦点与键鼠抓取、动画与布局 pass 的冲突当作契约写进测试：拖拽中被外部 `delete`、`clear()`、插入、改列数、容器析构，都不会留下悬垂指针或卡死的状态机。

> **English README**: [README.en.md](README.en.md)

## 功能特性

- 鼠标拖拽重排，拖到视口边缘自动滚动
- 完整键盘操作：`Space` 拾取、方向键移动、`Enter` 放下、`Escape` 取消
- 每张卡片可解析自己的拖拽手柄，不必整卡可拖
- 拖拽生命周期信号与 `isDragging()` 状态查询，业务层无需维护影子状态
- 16 个 `Q_PROPERTY` 全部带 `NOTIFY` 信号，可直接用于 Designer 与属性绑定
- 列数、单元格最小尺寸、等分单元格、不完整行填满均可配置
- 纯 Qt Widgets，无第三方依赖；Qt 5.15+ / Qt 6.x

## 效果预览

![拖拽重排效果预览](docs/preview.gif)

## 快速接入

给一个已存在的 Qt Widgets 工程加拖拽网格，三步。

**1. 引入依赖**

```cmake
include(FetchContent)
FetchContent_Declare(YJDragGrid
    GIT_REPOSITORY https://github.com/qiuyongjun/YJDragGrid.git
    GIT_TAG v0.5.0)          # 固定 tag，不要跟 master
FetchContent_MakeAvailable(YJDragGrid)

target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

> 本文按当前开发线描述构造函数（`DragGridWidget(QWidget *parent)`）。0.5.x 仍是 `DragGridWidget(QScrollArea *, QWidget *)`；钉住旧 tag 时以该 tag 内的文档为准。

**2. 在界面里放一个网格**

```cpp
#include <YJDragGrid/DragGridWidget.h>

auto *grid = new YJDragGrid::DragGridWidget(parent);  // Designer 提升控件也是这个签名
grid->setColumnCount(4);
grid->setMinimumCellSize(QSize(220, 160));            // 默认 400×300，窄窗口只会排出一列
grid->setDragEnabled(true);                           // 拖拽默认关闭
grid->addWidget(new MyCardWidget);
containerLayout->addWidget(grid);
```

**3. 保存顺序**

```cpp
connect(grid, &YJDragGrid::DragGridWidget::orderUpdated, this,
        [](const QList<QWidget *> &order) { /* 遍历 order 落库 */ });
```

### 三种引入方式

**FetchContent / add_subdirectory**（源码工程，推荐）

```cmake
add_subdirectory(path/to/YJDragGrid)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

作为子目录引入时，示例、测试与安装规则默认关闭（`YJDRAGGRID_INSTALL` 跟随是否为顶层工程），不会污染宿主的安装树。Qt 主版本跟随宿主：宿主已经 `find_package` 过 Qt5 或 Qt6 时本库沿用同一主版本，不会在同时装了两套 Qt 的机器上悄悄改链另一套。

**安装后 find_package**（多项目或 CI 缓存）

```bash
cmake -S . -B build -DYJDRAGGRID_BUILD_EXAMPLES=OFF -DYJDRAGGRID_BUILD_TESTS=OFF
cmake --build build --config Release
cmake --install build --prefix /path/to/install
```

```cmake
find_package(YJDragGrid 0.6 CONFIG REQUIRED)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

0.x 期间包版本按「同一次版本才兼容」校验：`find_package(YJDragGrid 0.4)` 不会接受 0.5，因为次版本可能改公共 API。1.0 之后恢复按主版本兼容。

**直接拷 `include/` 与 `src/`**（不推荐）：需要自己打开 `CMAKE_AUTOMOC`，并自行定义 `YJDRAGGRID_STATIC`，否则 Windows 上符号会按 dllimport 解析而链接失败。

### 接入注意

- **拖拽默认关闭**，必须显式 `setDragEnabled(true)`。
- **自动滚动不需要传滚动区域**：网格放进 `QScrollArea`（直接放或放在其中的布局里都行），拖拽开始时沿父级链解析最近的 `QScrollArea`。要指向别的滚动区用 `setScrollArea()`；`setScrollArea(nullptr)` 表示主动关闭，此后不再自动解析。
- **默认单元格是 400×300、默认 4 列**：窄窗口里会只排出一列或撑出横向滚动，先按卡片实际尺寸调 `setMinimumCellSize()`。
- **卡片总数用 `widgetCount()`**，不要用 `count()`：布局里存在 spacer 等非 widget 项时后者偏大。
- **`Space` 会被网格优先接管**：卡片内按钮获得焦点时按空格开始键盘拖拽而不是点击按钮；输入框、下拉框、滑块与滚动区域内的空格不受影响。

## 环境要求

- Qt 5.15+ 或 Qt 6.x
- CMake 3.16+
- C++17 编译器

## 构建

### 使用 CMakePresets（推荐）

仓库自带 `CMakePresets.json`（需要 CMake 3.21+），Qt 路径从 `QTDIR` 环境变量读取：

```bash
cmake --preset debug        # Ninja + Debug，构建库、示例与测试
cmake --build --preset debug
ctest --preset debug

cmake --preset release      # Ninja + Release，只构建库与测试
cmake --preset vs2022       # Visual Studio 2022 x64（Windows）
cmake --preset sanitizers   # ASan/UBSan，仅 GCC/Clang
```

未设置 `QTDIR` 时，用 `-DCMAKE_PREFIX_PATH=/path/to/qt` 显式指定。

### 手工构建

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

运行演示程序：

```bash
./build/YJDragGridDemo
```

> 使用 Visual Studio 等多配置生成器时，可执行文件位于 `build/Release/` 下。

运行测试：

```bash
ctest --test-dir build --output-on-failure
```

### 作为库使用

三种引入方式与最小接入代码见上文 [快速接入](#快速接入)；本节的命令只用于构建、测试本库自身。

为兼容旧项目，仍保留 `DragGrid` 目标别名和 `<DragGridWidget.h>` / `<DragGridLayout.h>` 旧 include 路径。后两者已标记弃用（包含时打印提示），将在 1.0 移除；新代码请使用 `YJDragGrid::YJDragGrid` 与 `<YJDragGrid/DragGridWidget.h>`。

## 主要 API

公共行为契约见 [docs/api.md](docs/api.md)。

- `DragGridWidget(QWidget *parent = nullptr)` — 创建网格容器。Designer 提升控件只能传 `parent`，因此边缘自动滚动的滚动区域在拖拽开始时沿父级链解析。
- `QScrollArea *scrollArea() const` / `void setScrollArea(QScrollArea *)` — 返回/指定生效的滚动区域；`setScrollArea(nullptr)` 主动关闭自动滚动并停止父级链解析。
- `void setDragEnabled(bool enable)` — 启用/禁用拖拽重排。
- `bool isDragging() const` — 当前是否处于拖拽中（鼠标或键盘）；`dragStarted` 槽内已返回 `true`，`dragFinished` / `dragCanceled` 槽内返回 `false`。
- `void setColumnCount(int count)` — 设置列数。
- `void setMinimumCellSize(const QSize &size)` — 设置单元格最小尺寸。
- `void setEqualCellSizeEnabled(bool enable)` — 是否让所有单元格等宽。
- `void setFillIncompleteRowEnabled(bool enable)` — 不完整行是否按剩余项目数填满整行。
- `void setCompactWhenSparseEnabled(bool enable)` — 兼容旧接口，等同于 `setFillIncompleteRowEnabled`。
- `void addWidget(QWidget *widget)` — 追加子控件；`void insertWidget(int index, QWidget *widget)` — 按 `widgets()` 顺序插入子控件，越界索引会收敛到有效范围。
- `void removeWidget(QWidget *widget)` / `void deleteWidget(QWidget *widget)` / `QWidget *takeWidget(int index)` — 移除子控件（`takeWidget` 的索引按 `widgets()` 顺序）。
- `void clear()` — 清空并销毁所有子控件。
- `int count() const` / `int widgetCount() const` — 布局项数量（含 spacer 等非 widget 项，它们同样占用网格槽位）/ 受管控件数量（只数控件）；`QList<QWidget *> widgets() const` — 当前控件顺序。
- `void orderChanged()` — 用户通过拖拽改变顺序时发出的信号。
- `void itemMoved(int from, int to)` — 用户拖拽改变顺序后发出移动前后的索引（按 `widgets()` 顺序）。
- `void orderUpdated(const QList<QWidget *> &widgets)` — 用户拖拽改变顺序后发出完整顺序。
- `void dragStarted(QWidget *)` / `void dragPlaceholderChanged(int)` / `void dragCanceled()` / `void dragFinished(QWidget *, int from, int to)` — 拖拽生命周期信号，顺序与语义见 [docs/api.md](docs/api.md)。
- `QWidget *widgetAt(int index)` / `int indexOf(const QWidget *)` — 按 `widgets()` 顺序查询控件与它的索引。
- `bool moveWidget(int from, int to)` — 程序化重排到最终位置；索引越界或位置未变返回 `false`，拖动中调用会先取消当前拖拽，成功后发出重排信号。
- `int dragThreshold() / void setDragThreshold(int)` — 触发拖拽的按压移动阈值（像素，默认 6）。
- `qreal ghostScale() / void setGhostScale(qreal)` — 拖拽镜像缩放比例（默认 1.05，取值 1.0–3.0）。
- `int animationDuration() / void setAnimationDuration(int)` — 布局过渡动画时长，单位毫秒（默认 200）。
- `int scrollTimerInterval() / void setScrollTimerInterval(int)` — 自动滚动定时器间隔，单位毫秒（默认 16）。
- `QWidget *dragHandle() / void setDragHandle(QWidget *)` — 可选拖拽手柄；仅在手柄区域内按下才启动拖拽。手柄内不要放置会接受鼠标事件的控件（如按钮），否则按在这些控件上时无法启动拖拽。
- `int autoScrollMargin() / void setAutoScrollMargin(int)` — 触发自动滚动的视口边缘距离（默认 40；超过视口较小边一半时按一半处理）。
- `int autoScrollMaxSpeed() / void setAutoScrollMaxSpeed(int)` — 自动滚动最大速度，单位像素（默认 16）。
- `qreal placeholderOpacity() / void setPlaceholderOpacity(qreal)` — 占位符透明度（默认 0.5，取值 0.0–1.0）。
- `int placeholderPulseDuration() / void setPlaceholderPulseDuration(int)` — 占位符脉冲动画时长，单位毫秒（默认 800；设为 0 关闭脉冲）。
- `QString emptyText() / void setEmptyText(const QString &)` — 设置空状态提示文本。
- `bool emptyStateVisible() / void setEmptyStateVisible(bool)` — 显示或隐藏空状态提示。

> 空网格会保留约 120 px 的建议高度（`minimumSize()` 仍只含边距），因此把网格放进普通布局也能看到空状态提示，不必专门套一层滚动区域。

### 键盘重排

当子控件获得焦点且已启用拖拽时：

- `Space` — 拾取当前卡片。
- `方向键` — 移动占位符位置；若占位符移出视口，视口会自动滚动。
- `Enter` — 将卡片放到占位符位置。
- `Escape` — 取消拖拽并保持当前顺序，焦点回到被拖拽卡片。

> **注意：** 启用拖拽后，`Space` 的优先级高于卡片内按钮的激活动作，否则焦点停在卡片内的按钮上时无法用键盘拾取卡片。卡片内的输入框、下拉框、滑块与滚动区域不受影响，空格照常输入。禁用拖拽（`dragEnabled = false`）后按键行为完全交还原控件。方向键、`Enter`、`Escape` 只在拖拽进行中才由网格接管。

> **注意：** 拖拽过程中调用 `setDragEnabled(false)` 会取消拖拽，不会落位到当前占位符，也不会改动当前顺序。

### 外观定制

占位符自带默认外观（浅色填充 + 面板边框），无需额外样式即可看见落点。如需自定义，按 object name 覆盖即可：

```css
#GridPlaceholder {
    background-color: rgba(74, 144, 226, 0.15);
    border: 2px dashed #4a90e2;
    border-radius: 12px;
}
```

空状态提示的 object name 为 `GridEmptyState`，拖拽镜像为 `GridDragGhost`。

### 拖拽手柄

默认情况下整张卡片都可拖拽。如需限制仅在某个子控件（如标题栏）上启动拖拽，请使用 `setDragHandle(widget)`。手柄控件必须是已添加到 `DragGridWidget` 的卡片的子控件，所有权仍归卡片所有。手柄子树内不要放置会接受鼠标事件的控件（如按钮），否则按下事件会被控件吞掉，拖拽无法启动；只读提示可使用 `QLabel` 等不处理鼠标的控件。

当每张卡片有各自的标题栏时，用 `setDragHandleProvider(...)` 按卡片解析手柄，而不是让所有卡片共用一个全局手柄：

```cpp
grid->setDragHandleProvider([](QWidget *card) -> QWidget * {
    return card->findChild<QWidget *>(QStringLiteral("cardHeader"));
});
```

解析器在每次按下时调用，返回 `nullptr` 表示该卡片整张可拖拽；设置解析器后 `setDragHandle()` 不再生效。

## 什么时候用它

YJDragGrid 不替代 `QGridLayout`，补的是 Qt Widgets 在动态卡片网格上的空缺。

| 场景 | 选择 |
|---|---|
| 仪表盘、插件面板、素材库：几十张卡片，需要增删与拖拽重排 | YJDragGrid |
| 固定表单、静态排版 | `QGridLayout` |
| 上万条数据、需要虚拟化 | `QListView` / `QTableView` + 自定义 delegate |
| 跨行跨列、瀑布流、QML 界面 | 不在当前范围 |

### v0.5.0（最新发布）

- 拖拽生命周期信号：`dragStarted`、`dragPlaceholderChanged`、`dragCanceled`、`dragFinished`，业务层据此同步保存状态、更新按钮和展示提示。
- 每卡片拖拽手柄：`setDragHandleProvider(...)` 按卡片解析自己的拖拽区域，不再受限于单一全局手柄。
- 查询与重排 API：`widgetAt(index)`、`indexOf(widget)`、`widgetCount()`、`moveWidget(from, to)`，业务代码不必直接操作 `widgets()` 返回值。
- 拖拽期间由网格持有键盘抓取：鼠标拖拽中按 `Escape` 可以正常取消，键盘拖拽的后续按键不会丢失。
- 边界测试与文档：覆盖拖拽中删除、禁用、清空、插入控件，外部直接销毁受管控件，以及程序化重排后的信号与生命周期规则。

### 暂不计划

- 响应式列数：当前业务重点是相同大小卡片的固定规则网格，暂不把自动列数作为近期目标。
- 瀑布流、跨行/跨列卡片、QML 支持：这些会显著扩大复杂度，暂不纳入 QWidget 版核心范围。
- 大量 item 虚拟化：当前 `DragGridWidget` 面向少量到中等数量 QWidget 卡片；大量数据场景未来可单独评估 `YJDragGridView`。

## 项目结构

```
.
├── include/YJDragGrid/     # 公共头文件
├── src/                    # 库实现
├── examples/basic/         # 演示程序
├── tests/                  # 单元测试（含安装产物 consumer）
├── docs/                   # API 契约、发布清单与预览图
├── cmake/                  # CMake package 配置模板
├── CMakeLists.txt          # 构建配置
└── .github/workflows/      # CI 配置
```

## 参与贡献

欢迎提交 Issue 和 Pull Request。请先阅读 [CONTRIBUTING.md](CONTRIBUTING.md) 了解贡献规范。

## 行为准则

本项目遵循 [Contributor Covenant 行为准则](CODE_OF_CONDUCT.md)。

## 许可证

本项目采用 [MIT 许可证](LICENSE)。

## 作者

- GitHub: [@qiuyongjun](https://github.com/qiuyongjun)
