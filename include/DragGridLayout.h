#ifndef YJDRAGGRID_COMPAT_DRAGGRIDLAYOUT_H
#define YJDRAGGRID_COMPAT_DRAGGRIDLAYOUT_H

// 兼容头：0.5 之前 <DragGridLayout.h> 是唯一的 include 路径，因此把符号注入
// 全局命名空间。新代码请用 <YJDragGrid/DragGridLayout.h>；本头自 0.6 开发线
// 起标记弃用，1.0 删除。
// 这里用 pragma message 而不是 [[deprecated]]：后者在 -Werror 下会直接打断
// 仍在用旧路径的项目，而迁移窗口期内应该只是提醒，不是编译失败。
#pragma message("<DragGridLayout.h> is deprecated; include <YJDragGrid/DragGridLayout.h> instead. This header will be removed in 1.0.")

#include <YJDragGrid/DragGridLayout.h>

using YJDragGrid::DragGridLayout;

#endif // YJDRAGGRID_COMPAT_DRAGGRIDLAYOUT_H
