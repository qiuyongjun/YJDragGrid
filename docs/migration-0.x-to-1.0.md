# 从 0.x 迁移到 1.0

1.0 不改变拖拽行为，只移除 0.x 的兼容层并冻结公共接口。下面四类旧接口在 1.0 中已删除，按顺序替换即可。

## 1. include 路径

两个把符号注入全局命名空间的兼容头已删除：

```cpp
// 0.x
#include <DragGridWidget.h>
#include <DragGridLayout.h>

// 1.0
#include <YJDragGrid/DragGridWidget.h>
#include <YJDragGrid/DragGridLayout.h>
using YJDragGrid::DragGridWidget;   // 需要短名字时自行引入
using YJDragGrid::DragGridLayout;
```

## 2. CMake 目标

构建树与安装导出的别名 `DragGrid` 均删除，只保留带命名空间的目标：

```cmake
# 0.x
target_link_libraries(YourApp PRIVATE DragGrid)

# 1.0
target_link_libraries(YourApp PRIVATE YJDragGrid::YJDragGrid)
```

## 3. CMake 构建选项

```bash
# 0.x
cmake -S . -B build -DYJDRAGGRID_BUILD_DEMO=OFF

# 1.0
cmake -S . -B build -DYJDRAGGRID_BUILD_EXAMPLES=OFF
```

## 4. `compactWhenSparseEnabled` 别名

`DragGridWidget` 的同名 `Q_PROPERTY`、getter/setter、`compactWhenSparseEnabledChanged` 信号，以及 `DragGridLayout` 的两个方法全部删除。它们与 `fillIncompleteRowEnabled` 本来就读写同一个标志，改用主接口即可：

```cpp
// 0.x
grid->setCompactWhenSparseEnabled(true);
connect(grid, &DragGridWidget::compactWhenSparseEnabledChanged, ...);

// 1.0
grid->setFillIncompleteRowEnabled(true);
connect(grid, &DragGridWidget::fillIncompleteRowEnabledChanged, ...);
```

`DragGridLayout` 调用方把 `setCompactWhenSparseEnabled()` / `compactWhenSparseEnabled()` 换成 `setFillIncompleteRowEnabled()` / `fillIncompleteRowEnabled()`。

## 5. 版本与 ABI

- 安装包版本兼容级别改为 `SameMajorVersion`：`find_package(YJDragGrid 1.0)` 接受后续 1.x，不再要求次版本完全一致。
- 共享库 `SOVERSION` 变为 `1`；0.x 的 `libYJDragGrid.so.0.x` 不会被当作兼容库加载，下游需要重新编译并部署 1.0 的库文件。
- Qt 5.15+ / Qt 6.x、C++17 的要求不变。

## 6. 自查清单

- 全局搜索 `DragGridWidget.h`、`DragGridLayout.h`、`DragGrid`（链接目标）、`YJDRAGGRID_BUILD_DEMO`、`compactWhenSparse`。
- 替换后重新配置并构建；静态库无需额外步骤，共享库需重新链接。
- 若订阅了 `compactWhenSparseEnabledChanged`，替换为 `fillIncompleteRowEnabledChanged`。
- 使用 `find_package(YJDragGrid 0.x)` 的项目改为 `find_package(YJDragGrid 1.0 CONFIG REQUIRED)`。
