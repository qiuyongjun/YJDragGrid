# YJDragGrid 使用指南

README 之外的进阶用法、完整 API、构建与安装方式。拖拽行为细节（信号顺序、生命周期、边界条件）见 [API 行为契约](api.md)。

## 拖拽手柄

默认整张卡片都可拖。只允许从标题栏等区域拖动时，使用 `setDragHandle()`：

```cpp
grid->setDragHandle(titleBar);
```

每张卡片有各自的标题栏时，用解析器按卡片返回手柄：

```cpp
grid->setDragHandleProvider([](QWidget *card) -> QWidget * {
    return card->findChild<QWidget *>(QStringLiteral("cardHeader"));
});
```

解析器在每次按下时调用，返回 `nullptr` 表示该卡片整张可拖拽；设置解析器后 `setDragHandle()` 不再生效。手柄必须是已加入网格的卡片的子控件，所有权仍归卡片。

手柄子树内不要放按钮等会接受鼠标事件的控件，否则按下事件被它们吞掉，拖拽无法启动；只读提示用 `QLabel`。

## 键盘重排

子控件获得焦点且已启用拖拽时：

| 按键 | 行为 |
|---|---|
| `Space` | 拾取当前卡片 |
| 方向键 | 移动占位符，移出视口时自动滚动 |
| `Enter` | 放到占位符位置 |
| `Escape` | 取消，顺序不变，焦点回到被拖拽卡片 |

启用拖拽后，`Space` 优先于卡片内按钮的激活动作；输入框、下拉框、滑块和滚动区内的空格不受影响。方向键、`Enter`、`Escape` 只在拖拽进行中由网格接管。拖拽过程中调用 `setDragEnabled(false)` 会取消拖拽，顺序不变。

## 外观定制

占位符自带默认外观（浅色填充 + 面板边框），无需额外样式即可看见落点。任意 `#GridPlaceholder` 规则会覆盖默认背景与边框；只设置半透明背景色时会叠加在内置填充上，需要精确颜色时请用不透明色：

```css
#GridPlaceholder {
    background-color: rgba(74, 144, 226, 0.15);
    border: 2px dashed #4a90e2;
    border-radius: 12px;
}
```

空状态提示的 object name 为 `GridEmptyState`，拖拽镜像为 `GridDragGhost`。

## 完整 API

公共行为契约见 [API 行为契约](api.md)。

- `DragGridWidget(QWidget *parent = nullptr)`（0.6）/ `DragGridWidget(QScrollArea *scrollArea = nullptr, QWidget *parent = nullptr)`（0.5）— 创建网格容器。0.5 传入滚动区即可启用边缘自动滚动；0.6 在拖拽开始时沿父级链解析。
- `QScrollArea *scrollArea() const` / `void setScrollArea(QScrollArea *)`（0.6）— 返回/指定生效的滚动区域；`setScrollArea(nullptr)` 主动关闭自动滚动并停止父级链解析。
- `bool dragEnabled() const` / `void setDragEnabled(bool enable)` — 查询或启用/禁用拖拽重排。
- `bool isDragging() const` — 当前是否处于拖拽中（鼠标或键盘）；`dragStarted` 槽内已返回 `true`，`dragFinished` / `dragCanceled` 槽内返回 `false`。
- `int columnCount() const` / `void setColumnCount(int count)` — 查询或设置列数。
- `QSize minimumCellSize() const` / `void setMinimumCellSize(const QSize &size)` — 查询或设置单元格最小尺寸。
- `bool equalCellSizeEnabled() const` / `void setEqualCellSizeEnabled(bool enable)` — 查询或设置是否让所有单元格等宽。
- `bool fillIncompleteRowEnabled() const` / `void setFillIncompleteRowEnabled(bool enable)` — 查询或设置不完整行是否按剩余项目数填满整行。
- `bool compactWhenSparseEnabled() const` / `void setCompactWhenSparseEnabled(bool enable)` — 兼容旧接口，等同于 `fillIncompleteRowEnabled`。
- `void addWidget(QWidget *widget)` — 追加子控件；`void insertWidget(int index, QWidget *widget)` — 按 `widgets()` 顺序插入子控件，越界索引会收敛到有效范围。
- `void removeWidget(QWidget *widget)` / `void deleteWidget(QWidget *widget)` / `QWidget *takeWidget(int index)` — 移除子控件（`takeWidget` 的索引按 `widgets()` 顺序）；控件会被隐藏并解除父子关系，重新加入前需 `show()`；`deleteWidget()` 与 `clear()` 使用 `deleteLater()`。
- `void clear()` — 清空并销毁所有子控件。
- `int count() const` / `int widgetCount() const` — 布局项数量（含 spacer 等非 widget 项，它们同样占用网格槽位）/ 受管控件数量（只数控件）；`QList<QWidget *> widgets() const` — 当前控件顺序。
- `void orderChanged()` — 重排导致顺序变化后发出的信号（用户拖拽或成功的 `moveWidget`）。
- `void itemMoved(int from, int to)` — 重排导致顺序变化后发出移动前后的索引（按 `widgets()` 顺序）。
- `void orderUpdated(const QList<QWidget *> &widgets)` — 重排导致顺序变化后发出完整顺序。
- `void dragStarted(QWidget *)` / `void dragPlaceholderChanged(int)` / `void dragCanceled()` / `void dragFinished(QWidget *, int from, int to)` — 拖拽生命周期信号，顺序与语义见 [api.md](api.md)。
- `QWidget *widgetAt(int index)` / `int indexOf(const QWidget *)` — 按 `widgets()` 顺序查询控件与它的索引。
- `bool moveWidget(int from, int to)` — 程序化重排到最终位置；索引越界或位置未变返回 `false`，拖动中调用会先取消当前拖拽，成功后发出重排信号。
- `int dragThreshold() / void setDragThreshold(int)` — 触发拖拽的按压移动阈值（像素，默认 6）。
- `qreal ghostScale() / void setGhostScale(qreal)` — 拖拽镜像缩放比例（默认 1.05，取值 1.0–3.0）。
- `int animationDuration() / void setAnimationDuration(int)` — 布局过渡动画时长，单位毫秒（默认 200）。
- `int scrollTimerInterval() / void setScrollTimerInterval(int)` — 自动滚动定时器间隔，单位毫秒（默认 16）。
- `QWidget *dragHandle() / void setDragHandle(QWidget *)` — 可选拖拽手柄；仅在手柄区域内按下才启动拖拽。
- `DragHandleProvider dragHandleProvider() const / void setDragHandleProvider(DragHandleProvider provider)` — 每卡片手柄解析器；返回 `nullptr` 的卡片整张可拖拽，设置后 `setDragHandle()` 不再生效。
- `int autoScrollMargin() / void setAutoScrollMargin(int)` — 触发自动滚动的视口边缘距离（默认 40；超过视口较小边一半时按一半处理）。
- `int autoScrollMaxSpeed() / void setAutoScrollMaxSpeed(int)` — 自动滚动最大速度，单位像素（默认 16）。
- `qreal placeholderOpacity() / void setPlaceholderOpacity(qreal)` — 占位符透明度（默认 0.5，取值 0.0–1.0）。
- `int placeholderPulseDuration() / void setPlaceholderPulseDuration(int)` — 占位符脉冲动画时长，单位毫秒（默认 800；设为 0 关闭脉冲）。
- `QString emptyText() / void setEmptyText(const QString &)` — 设置空状态提示文本。
- `bool emptyStateVisible() / void setEmptyStateVisible(bool)` — 显示或隐藏空状态提示。

> 空网格会保留约 120 px 的建议高度（`minimumSize()` 仍只含边距），因此把网格放进普通布局也能看到空状态提示。

## 构建与测试

要求 Qt 5.15+ / Qt 6.x、CMake 3.16+（presets 需要 3.21+）、C++17 编译器。

```bash
cmake --preset debug        # Ninja + Debug，构建库、示例与测试
cmake --build --preset debug
ctest --preset debug

cmake --preset release      # Ninja + Release，只构建库与测试
cmake --preset vs2022       # Visual Studio 2022 x64（Windows）
cmake --preset sanitizers   # ASan/UBSan，仅 GCC/Clang
```

Qt 路径从 `QTDIR` 环境变量读取；未设置时改用 `-DCMAKE_PREFIX_PATH=/path/to/qt`。不用 presets 时：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

手工构建的示例程序位于 `build/examples/basic/`，多配置生成器下再进一层 `Release/`。Windows 上提示找不到 Qt DLL 时，把 `%QTDIR%\bin` 加入 `PATH` 后再运行。

## 安装与引入

### 安装后 find_package

```bash
cmake -S . -B build -DYJDRAGGRID_BUILD_EXAMPLES=OFF -DYJDRAGGRID_BUILD_TESTS=OFF
cmake --build build --config Release
cmake --install build --prefix /path/to/install
```

```cmake
find_package(YJDragGrid 0.6 CONFIG REQUIRED)   # 安装的是 0.5.x 时改为 0.5
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

0.x 期间只接受同一个次版本（`find_package(YJDragGrid 0.4)` 不会接受 0.5），1.0 之后恢复按主版本兼容。

### add_subdirectory

```cmake
add_subdirectory(path/to/YJDragGrid)
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

作为子目录引入时，示例、测试与安装规则默认关闭（`YJDRAGGRID_INSTALL` 跟随是否为顶层工程），Qt 主版本跟随宿主已选定的 Qt。

### 直接拷源码

不推荐：需要自己打开 `CMAKE_AUTOMOC` 并定义 `YJDRAGGRID_STATIC`，否则 Windows 上符号会按 dllimport 解析而链接失败。

### 旧 include 兼容

旧目标别名 `DragGrid` 与 `<DragGridWidget.h>` / `<DragGridLayout.h>` 包含路径仍保留但已弃用（包含时打印提示），将在 1.0 移除；新代码请用 `YJDragGrid::YJDragGrid` 与 `<YJDragGrid/DragGridWidget.h>`。

## 适用场景

| 场景 | 选择 |
|---|---|
| 仪表盘、插件面板、素材库：几十张卡片，需要增删与拖拽重排 | YJDragGrid |
| 固定表单、静态排版 | `QGridLayout` |
| 上万条数据、需要虚拟化 | `QListView` / `QTableView` + 自定义 delegate |
| 跨行跨列、瀑布流、QML 界面 | 不在当前范围 |

暂不包含：同一网格之外的重排（跨网格/跨应用拖拽）、随内容自适应的卡片高度、响应式列数、跨行跨列卡片、QML 和大量 item 虚拟化。版本变更见 [CHANGELOG.md](../CHANGELOG.md)。
