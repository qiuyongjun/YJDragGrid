#include <YJDragGrid/DragGridLayout.h>

#include <QDebug>
#include <QEvent>
#include <QLayoutItem>
#include <QMargins>
#include <QPointer>
#include <QPropertyAnimation>
#include <QSizePolicy>
#include <QStyle>
#include <QWidget>
#include <QWidgetItem>
#include <QtGlobal>

namespace YJDragGrid {

namespace {

// 空网格的建议高度。布局为空时没有单元格可依据，sizeHint()/heightForWidth()
// 若返回 0，网格放进普通布局会被压成 0 高，空状态提示（在 rect() 内缩 20px）
// 得到无效矩形而永远不可见；放在 QScrollArea 里则被视口撑开，看不出问题。
// 只抬高"建议尺寸"，minimumSize() 仍返回 0，容器依旧可以被压缩。
constexpr int kEmptyStateHintHeight = 120;

// 隐藏控件的“可见口径”最小尺寸。
// QWidgetItem::minimumSize() 对隐藏控件返回 0；拖拽中被拖卡片恰好会被隐藏，
// 若它独占最大尺寸约束，单元格、行高、占位符与滚动范围都会随之收缩。
// 这里按 qSmartMinSize 的公开口径（sizeHint / minimumSizeHint / minimumSize /
// maximumSize / sizePolicy）补算，让约束不随隐藏消失。
QSize visibleMinimumSizeForHiddenWidget(const QWidget *widget)
{
    const QSizePolicy policy = widget->sizePolicy();
    QSize size(0, 0);

    if (policy.horizontalPolicy() != QSizePolicy::Ignored) {
        size.setWidth(policy.horizontalPolicy() & QSizePolicy::ShrinkFlag
                ? widget->minimumSizeHint().width()
                : qMax(widget->sizeHint().width(), widget->minimumSizeHint().width()));
    }
    if (policy.verticalPolicy() != QSizePolicy::Ignored) {
        size.setHeight(policy.verticalPolicy() & QSizePolicy::ShrinkFlag
                ? widget->minimumSizeHint().height()
                : qMax(widget->sizeHint().height(), widget->minimumSizeHint().height()));
    }

    size = size.boundedTo(widget->maximumSize());
    if (widget->minimumSize().width() > 0) {
        size.setWidth(widget->minimumSize().width());
    }
    if (widget->minimumSize().height() > 0) {
        size.setHeight(widget->minimumSize().height());
    }
    return size.expandedTo(QSize(0, 0));
}

} // namespace

DragGridLayout::DragGridLayout(QWidget *parent)
    : QLayout(parent)
{
}

DragGridLayout::~DragGridLayout()
{
    // 布局拆解属于宿主析构流程，此时再发 widgetRemoved 只会让观察者访问
    // 半销毁的容器；各方的生命周期清理由析构路径自己负责。
    m_destroying = true;
    QLayoutItem *item = nullptr;
    while ((item = takeAt(0)) != nullptr) {
        delete item;
    }
}

bool DragGridLayout::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::LayoutRequest) {
        auto *widget = qobject_cast<QWidget *>(watched);
        if (widget && indexOf(widget) >= 0) {
            // 子控件内部布局变化后，其 minimumSize 可能已改变。
            invalidate();
        }
    }
    return QLayout::eventFilter(watched, event);
}

void DragGridLayout::addItem(QLayoutItem *item)
{
    if (!item) {
        return;
    }

    // 契约：一个槽位承载一个控件或一个 spacer 类非控件项。嵌套布局不受支持。
    // 布局能把单元格矩形转交给子布局的 setGeometry()，但子布局里的控件不在
    // widgets()/count() 的控件视图里：空状态、按键过滤器、destroyed 接线与
    // clear() 都管不到它们，等于半托管——卡片看得见、拖不动、移除后仍留在宿主
    // 上。与其半支持，不如明确拒绝；所有权按约定已转移，这里连同项一起释放，
    // 避免调用方无从得知的泄漏。
    if (item->layout()) {
        qWarning("YJDragGrid::DragGridLayout::addItem: nested layouts are not supported; "
                 "the layout item was deleted");
        delete item;
        return;
    }

    // 通过基类 QLayout::addWidget()（非虚函数）或手工 addItem() 加入的控件
    // 只会经过这里：必须补齐与 insertWidget 相同的生命周期管理，否则外部
    // 销毁后布局项残留、count() 虚高、m_ignoredWidget 比对失效。
    // spacer 等非控件项不在此列，仍按裸布局项对待。
    QWidget *widget = item->widget();
    if (widget) {
        if (indexOf(widget) != -1) {
            // 同一控件重复入队会留下两个指向它的布局项：count()/widgets() 出现
            // 重复项，而 removeDestroyedWidget() 只摘除首个匹配项，残留项会在
            // 下一次 setGeometry() 中解引用已销毁控件。QLayout::addWidget 路径
            // 已由 addChildWidget() 去重，手工 addItem() 则没有。
            delete item;
            return;
        }

        // 手工 addItem() 的控件此前可能没有宿主：补齐父对象管理，与
        // insertWidget / QLayout::addWidget 路径一致。不补时 parentWidget()
        // 为空，show() 会把它显示成独立窗口，销毁也不随布局宿主回收。
        addChildWidget(widget);
        widget->installEventFilter(this);
        // 外部直接销毁受管控件时自动摘除布局项，避免布局持有悬垂指针。
        connect(widget, &QObject::destroyed, this, &DragGridLayout::handleWidgetDestroyed);
    }

    m_items.append(Item{item});
    invalidate();
    if (widget) {
        emit widgetAdded(widget);
    }
}

void DragGridLayout::addWidget(QWidget *widget, Qt::Alignment alignment)
{
    insertWidget(m_items.size(), widget, alignment);
}

void DragGridLayout::insertWidget(int index, QWidget *widget, Qt::Alignment alignment)
{
    if (!widget || indexOf(widget) != -1) {
        return;
    }

    addChildWidget(widget);
    widget->installEventFilter(this);
    // 外部直接销毁受管控件时自动摘除布局项，避免布局持有悬垂指针。
    connect(widget, &QObject::destroyed, this, &DragGridLayout::handleWidgetDestroyed);
    const int insertIndex = clampedInsertIndex(index);
    const int placeholderAnchor = placeholderAnchorIndex();

    auto *item = new QWidgetItem(widget);
    // 对齐信息只存在布局项里：QLayout::setAlignment() 修改的也是它，
    // 布局另存一份会在继承接口修改后读到过期值。
    item->setAlignment(alignment);
    m_items.insert(insertIndex, Item{item});

    // 新项插在占位锚点之前时，占位槽随锚点右移；插在锚点处或之后则保持原位。
    if (m_placeholderIndex >= 0) {
        const int adjustedAnchor = insertIndex < placeholderAnchor
                ? placeholderAnchor + 1
                : placeholderAnchor;
        m_placeholderIndex = visualIndexFromAnchor(adjustedAnchor);
    }

    invalidate();
    emit widgetAdded(widget);
}

QLayoutItem *DragGridLayout::itemAt(int index) const
{
    if (index < 0 || index >= m_items.size()) {
        return nullptr;
    }

    return m_items[index].layoutItem;
}

QLayoutItem *DragGridLayout::takeAt(int index)
{
    if (index < 0 || index >= m_items.size()) {
        return nullptr;
    }

    const int placeholderAnchor = placeholderAnchorIndex();
    Item item = m_items.takeAt(index);
    QWidget *removedWidget = item.layoutItem ? item.layoutItem->widget() : nullptr;
    const bool removedIgnoredWidget = removedWidget && removedWidget == m_ignoredWidget;

    if (removedWidget) {
        removedWidget->removeEventFilter(this);
        // 控件已脱离布局，断开布局自己建立的 destroyed 回调；不能按接收者
        // 全断，否则会连带移除业务层以本布局为 receiver 的连接。
        disconnect(removedWidget, &QObject::destroyed, this, &DragGridLayout::handleWidgetDestroyed);
        stopAnimationForWidget(removedWidget);
    }

    // 占位槽以锚点为基准：删除锚点之前的项时锚点左移，删除锚点处及其后的项
    // 则锚点不动；被忽略项被移除时占位含义直接消失。
    if (removedIgnoredWidget) {
        m_ignoredWidget = nullptr;
        m_placeholderIndex = -1;
    } else if (m_placeholderIndex >= 0) {
        const int adjustedAnchor = index < placeholderAnchor
                ? placeholderAnchor - 1
                : placeholderAnchor;
        m_placeholderIndex = visualIndexFromAnchor(adjustedAnchor);
    }

    invalidate();
    // 状态已收敛后通知容器层：摘除路径（直接 takeAt、QLayout::removeWidget、
    // 跨布局 addWidget 的自动摘除）共用同一收尾入口。析构阶段不通知。
    if (removedWidget && !m_destroying) {
        emit widgetRemoved(removedWidget);
    }
    return item.layoutItem;
}

int DragGridLayout::count() const
{
    return m_items.size();
}

void DragGridLayout::setGeometry(const QRect &rect)
{
    QLayout::setGeometry(rect);

    if (m_items.isEmpty()) {
        return;
    }

    const QMargins margins = contentsMargins();
    const QRect contentRect = rect.adjusted(margins.left(), margins.top(), -margins.right(), -margins.bottom());
    const int columns = effectiveColumnCount();
    const QSize cellSize = effectiveCellSize(contentRect);
    // 只有"忽略项仍在布局中且占位索引有效"时才是真正的拖拽态：缺一项就退回
    // 普通布局，否则被跳过的项不会被占位槽顶替，视觉槽位比实际项数少一个，
    // 行数与不完整行拉伸都会按多一项计算。
    const bool placeholderActive = hasActivePlaceholder();
    const int slotCount = visualItemCount();
    int visualIndex = 0;

    for (int index = 0; index < m_items.size(); ++index) {
        QLayoutItem *item = m_items[index].layoutItem;
        if (!item) {
            continue;
        }

        QWidget *widget = item->widget();
        // spacer 等非控件项同样占用槽位：rowCount()、minimumSize() 与拖拽
        // 索引都按 m_items 序列计数，空闲时跳过它们会让拖拽前后槽位错位。
        if (widget && placeholderActive && widget == m_ignoredWidget) {
            continue;
        }

        // 只有拖拽忽略项存在时才预留占位槽，避免结束拖拽后残留索引挤开布局。
        if (placeholderActive && visualIndex == m_placeholderIndex) {
            ++visualIndex;
        }

        QRect cell = cellRect(visualIndex, contentRect, columns, cellSize, slotCount);
        ++visualIndex;
        QRect itemRect = cell;
        // 读布局项自身的 alignment：addWidget() 参数与 QLayout::setAlignment()
        // 都写入这里，布局不再维护第二份对齐状态。
        const Qt::Alignment alignment = item->alignment();
        if (alignment) {
            // 未设置对齐的轴填满单元格，与 QGridLayout 一致：只写 AlignTop
            // 时不得把宽度一并收缩到 sizeHint。QStyle::alignedRect() 对缺失
            // 的轴按居中处理，配合填满尺寸等价于不约束。
            const QSize preferred = expandedSizeForItem(m_items[index], cell.size());
            const Qt::Alignment horizontal = alignment & Qt::AlignHorizontal_Mask;
            const Qt::Alignment vertical = alignment & Qt::AlignVertical_Mask;
            const QSize alignedSize(horizontal ? preferred.width() : cell.width(),
                                    vertical ? preferred.height() : cell.height());
            itemRect = QStyle::alignedRect(Qt::LeftToRight,
                                           alignment,
                                           alignedSize,
                                           cell);
        }

        setItemGeometry(item, itemRect);
    }
}

QSize DragGridLayout::sizeHint() const
{
    if (m_items.isEmpty()) {
        const QMargins margins = contentsMargins();
        return QSize(margins.left() + margins.right(),
                     margins.top() + margins.bottom() + kEmptyStateHintHeight);
    }

    return minimumSize();
}

QSize DragGridLayout::minimumSize() const
{
    if (m_items.isEmpty()) {
        const QMargins margins = contentsMargins();
        return QSize(margins.left() + margins.right(), margins.top() + margins.bottom());
    }

    const QSize cellSize = minimumCellSizeForItems();
    const int columns = minimumColumnCount();
    const int rows = rowCount();
    const int layoutSpacing = qMax(0, spacing());
    const int spacingX = layoutSpacing * qMax(0, columns - 1);
    const int spacingY = layoutSpacing * qMax(0, rows - 1);
    const QMargins margins = contentsMargins();

    return QSize(columns * cellSize.width() + spacingX + margins.left() + margins.right(),
                 rows * cellSize.height() + spacingY + margins.top() + margins.bottom());
}

bool DragGridLayout::hasHeightForWidth() const
{
    return true;
}

int DragGridLayout::heightForWidth(int width) const
{
    const QMargins margins = contentsMargins();
    if (m_items.isEmpty()) {
        // 与 sizeHint() 口径一致：布局含 heightForWidth 时父布局优先采用这里的
        // 返回值，仅改 sizeHint() 不足以让空状态在 QVBoxLayout 中拿到高度。
        return margins.top() + margins.bottom() + kEmptyStateHintHeight;
    }

    const QRect contentRect(0, 0, qMax(0, width - margins.left() - margins.right()), 0);
    const QSize cellSize = effectiveCellSize(contentRect);
    const int rows = rowCount();
    return rows * cellSize.height() + qMax(0, rows - 1) * qMax(0, spacing()) + margins.top() + margins.bottom();
}

Qt::Orientations DragGridLayout::expandingDirections() const
{
    return Qt::Horizontal;
}

int DragGridLayout::columnCount() const
{
    return m_columnCount;
}

void DragGridLayout::setColumnCount(int columnCount)
{
    const int safeColumnCount = qMax(1, columnCount);
    if (m_columnCount == safeColumnCount) {
        return;
    }

    m_columnCount = safeColumnCount;
    invalidate();
}

QSize DragGridLayout::minimumCellSize() const
{
    return m_minimumCellSize;
}

void DragGridLayout::setMinimumCellSize(const QSize &size)
{
    const QSize safeSize(qMax(1, size.width()), qMax(1, size.height()));
    if (m_minimumCellSize == safeSize) {
        return;
    }

    m_minimumCellSize = safeSize;
    invalidate();
}

bool DragGridLayout::equalCellSizeEnabled() const
{
    return m_equalCellSizeEnabled;
}

void DragGridLayout::setEqualCellSizeEnabled(bool enable)
{
    if (m_equalCellSizeEnabled == enable) {
        return;
    }

    m_equalCellSizeEnabled = enable;
    invalidate();
}

bool DragGridLayout::fillIncompleteRowEnabled() const
{
    return m_fillIncompleteRowEnabled;
}

void DragGridLayout::setFillIncompleteRowEnabled(bool enable)
{
    if (m_fillIncompleteRowEnabled == enable) {
        return;
    }

    m_fillIncompleteRowEnabled = enable;
    invalidate();
}

QList<QWidget *> DragGridLayout::widgets() const
{
    QList<QWidget *> result;
    result.reserve(m_items.size());
    for (const Item &item : m_items) {
        if (item.layoutItem && item.layoutItem->widget()) {
            result.append(item.layoutItem->widget());
        }
    }
    return result;
}

int DragGridLayout::indexOf(const QWidget *widget) const
{
    if (!widget) {
        return -1;
    }

    for (int index = 0; index < m_items.size(); ++index) {
        if (m_items[index].layoutItem && m_items[index].layoutItem->widget() == widget) {
            return index;
        }
    }
    return -1;
}

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
int DragGridLayout::indexOf(QWidget *widget) const
{
    return indexOf(static_cast<const QWidget *>(widget));
}
#endif

QWidget *DragGridLayout::takeWidget(int index)
{
    // takeAt() 会在摘除后同步发出 widgetRemoved，槽函数可能就地销毁控件。
    // 通知前先给控件挂 QPointer：通知后再读 item->widget() 可能已是悬垂指针，
    // 交回调用方会让后续 hide()/setParent() 落在已释放对象上。
    QLayoutItem *existing = itemAt(index);
    QPointer<QWidget> widgetGuard = existing ? existing->widget() : nullptr;

    QLayoutItem *item = takeAt(index);
    if (!item) {
        return nullptr;
    }

    QWidget *widget = widgetGuard.data();
    delete item;
    return widget;
}

bool DragGridLayout::moveItem(int from, int to)
{
    // 两个参数都必须是现存索引。把越界的 to 收敛到首位或末位等于替调用方
    // 执行一次"移到开头/结尾"：调用方的索引 bug 被掩盖成一次看似成功的重排，
    // 而接口约定是索引无效即拒绝。与 DragGridWidget::moveWidget() 同一口径。
    if (from < 0 || from >= m_items.size() || to < 0 || to >= m_items.size()) {
        return false;
    }

    if (from == to) {
        return false;
    }

    Item item = m_items.takeAt(from);
    m_items.insert(to, item);
    invalidate();
    return true;
}

QRect DragGridLayout::cellRectForIndex(int index, const QRect &contentRect) const
{
    if (index < 0 || m_items.isEmpty()) {
        return QRect();
    }

    const int columns = effectiveColumnCount();
    if (columns <= 0) {
        return QRect();
    }

    return cellRect(index, contentRect, columns, effectiveCellSize(contentRect), visualItemCount());
}

int DragGridLayout::effectiveColumnCount() const
{
    if (m_items.isEmpty()) {
        return 0;
    }

    return qMax(1, m_columnCount);
}

QWidget *DragGridLayout::ignoredWidget() const
{
    return m_ignoredWidget;
}

void DragGridLayout::setIgnoredWidget(QWidget *widget)
{
    if (m_ignoredWidget == widget) {
        return;
    }

    m_ignoredWidget = widget;
    invalidate();
}

int DragGridLayout::animationDuration() const
{
    return m_animationDuration;
}

void DragGridLayout::setAnimationDuration(int ms)
{
    m_animationDuration = qMax(0, ms);
}

int DragGridLayout::placeholderIndex() const
{
    return m_placeholderIndex;
}

void DragGridLayout::setPlaceholderIndex(int index)
{
    const int safeIndex = qBound(-1, index, m_items.size() - 1);
    if (m_placeholderIndex == safeIndex) {
        return;
    }

    m_placeholderIndex = safeIndex;
    invalidate();
}

QSize DragGridLayout::effectiveCellSize(const QRect &contentRect) const
{
    QSize cellSize = minimumCellSizeForItems();
    const int columns = effectiveColumnCount();
    if (!m_equalCellSizeEnabled || columns <= 0) {
        return cellSize;
    }

    const int availableWidth = qMax(0, contentRect.width());
    const int spacingWidth = qMax(0, spacing()) * qMax(0, columns - 1);
    const int computedWidth = (availableWidth - spacingWidth) / columns;
    cellSize.setWidth(qMax(cellSize.width(), computedWidth));
    return cellSize;
}

QSize DragGridLayout::minimumCellSizeForItems() const
{
    // 最小单元格尺寸需要同时满足配置值和所有子控件的 minimumSize。
    // 不缓存：子控件可在运行期改最小尺寸，而 LayoutRequest 只发给父控件，
    // 布局无法可靠收到通知，缓存一旦过期会让卡片被压到低于自身最小尺寸。
    QSize cellSize = m_minimumCellSize;
    for (const Item &item : m_items) {
        if (!item.layoutItem) {
            continue;
        }

        // 拖拽中被忽略的卡片处于隐藏状态，QWidgetItem 对隐藏控件返回零最小
        // 尺寸：若它独占最大约束，网格会在拾起卡片的瞬间整体收缩。
        QWidget *widget = item.layoutItem->widget();
        const QSize itemMinimumSize = widget && widget == m_ignoredWidget && widget->isHidden()
                ? visibleMinimumSizeForHiddenWidget(widget)
                : item.layoutItem->minimumSize();
        cellSize = cellSize.expandedTo(itemMinimumSize);
    }
    return cellSize;
}

int DragGridLayout::minimumColumnCount() const
{
    if (m_items.isEmpty()) {
        return 0;
    }

    return qMax(1, qMin(m_columnCount, m_items.size()));
}

int DragGridLayout::rowCount() const
{
    if (m_items.isEmpty()) {
        return 0;
    }

    const int columns = effectiveColumnCount();
    if (columns <= 0) {
        return 0;
    }

    return (m_items.size() + columns - 1) / columns;
}

bool DragGridLayout::hasActivePlaceholder() const
{
    // 忽略项必须仍在布局中，且索引落在有效槽位内，否则预留槽会与真实项目错位。
    return m_ignoredWidget && indexOf(m_ignoredWidget) >= 0
            && m_placeholderIndex >= 0 && m_placeholderIndex < m_items.size();
}

int DragGridLayout::placeholderAnchorIndex() const
{
    if (m_placeholderIndex < 0) {
        return -1;
    }

    // 忽略项在槽位之前时会被布局跳过，槽位对应的插入点因此后移一项。
    const int ignoredIndex = m_ignoredWidget ? indexOf(m_ignoredWidget) : -1;
    const int anchor = m_placeholderIndex
            + (ignoredIndex >= 0 && ignoredIndex <= m_placeholderIndex ? 1 : 0);
    return qBound(0, anchor, m_items.size());
}

int DragGridLayout::visualIndexFromAnchor(int anchor) const
{
    if (m_items.isEmpty()) {
        return -1;
    }

    // 锚点是"布局项序列中的插入点"，占位索引是"视觉槽位序号"：被忽略的项不占
    // 视觉槽，所以位于锚点之前的忽略项要把它换算出的序号减一。三处维护占位索引
    // 的路径共用本函数，条件一旦写反只会在一个地方错，而不是三处各错一遍。
    const int ignoredIndex = m_ignoredWidget ? indexOf(m_ignoredWidget) : -1;
    const int visualIndex = anchor - (ignoredIndex >= 0 && ignoredIndex < anchor ? 1 : 0);
    return qBound(0, visualIndex, m_items.size() - 1);
}

int DragGridLayout::visualItemCount() const
{
    return m_items.size();
}

QSize DragGridLayout::expandedSizeForItem(const Item &item, const QSize &cellSize) const
{
    if (!item.layoutItem) {
        return cellSize;
    }

    QSize itemSize = item.layoutItem->sizeHint().boundedTo(cellSize);
    itemSize = itemSize.expandedTo(item.layoutItem->minimumSize());
    return itemSize.boundedTo(cellSize);
}

int DragGridLayout::clampedInsertIndex(int index) const
{
    return qBound(0, index, m_items.size());
}

QRect DragGridLayout::cellRect(int index, const QRect &contentRect, int columns,
                               const QSize &cellSize, int itemCount) const
{
    if (index < 0 || columns <= 0 || cellSize.isEmpty() || itemCount <= 0) {
        return QRect();
    }

    const int safeIndex = qBound(0, index, itemCount - 1);
    const int row = safeIndex / columns;
    const int rowStart = row * columns;
    const int itemsInRow = qMin(columns, itemCount - rowStart);
    const int col = safeIndex - rowStart;
    const int layoutSpacing = qMax(0, spacing());
    const bool fillRow = m_fillIncompleteRowEnabled && itemsInRow > 0 && itemsInRow < columns;

    int x = contentRect.x() + col * (cellSize.width() + layoutSpacing);
    int rowCellWidth = cellSize.width();
    if (fillRow) {
        const int availableWidth = qMax(0, contentRect.width()) - layoutSpacing * (itemsInRow - 1);
        const int baseWidth = availableWidth / itemsInRow;
        const int remainder = availableWidth % itemsInRow;
        if (baseWidth >= cellSize.width()) {
            rowCellWidth = baseWidth + (col < remainder ? 1 : 0);
            x = contentRect.x() + col * (baseWidth + layoutSpacing) + qMin(col, remainder);
        }
    }

    const int y = contentRect.y() + row * (cellSize.height() + layoutSpacing);
    return QRect(x, y, rowCellWidth, cellSize.height());
}

void DragGridLayout::setItemGeometry(QLayoutItem *item, const QRect &target)
{
    if (!item) {
        return;
    }

    if (QWidget *widget = item->widget()) {
        setWidgetGeometryAnimated(widget, target);
        return;
    }

    // spacer 等非控件项不需要绘制，但 setGeometry() 是 QLayoutItem 的契约：
    // 布局负责给每个项分配矩形，宿主自定义项可能靠这次回调定位自己的内容。
    // 此前只处理 QWidget，非控件项的矩形永远为空。
    item->setGeometry(target);
}

void DragGridLayout::setWidgetGeometryAnimated(QWidget *widget, const QRect &target)
{
    if (!widget) {
        return;
    }

    if (widget->geometry() == target) {
        // 已到位也不能直接返回：可能仍有动画在跑向旧目标，停掉它，
        // 否则控件会继续滑向过期几何。
        stopAnimationForWidget(widget);
        return;
    }

    if (m_animationDuration <= 0) {
        stopAnimationForWidget(widget);
        widget->setGeometry(target);
        return;
    }

    // 首次布局或隐藏控件时直接定位，避免初始加载动画。
    // 直接定位前必须先停掉旧动画：隐藏期间动画仍在运行，结束时会按旧目标
    // 写回几何，把这之后的直接定位覆盖掉（探针复现：宽度 600 被写回 400）。
    if (!widget->isVisible() || widget->geometry().isEmpty()) {
        stopAnimationForWidget(widget);
        widget->setGeometry(target);
        return;
    }

    QPropertyAnimation *animation = m_geometryAnimations.value(widget).data();
    if (!animation) {
        animation = new QPropertyAnimation(widget, "geometry", widget);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        m_geometryAnimations[widget] = animation;
        // 结束后必须释放动画对象：只摘除表项会让它以控件为父对象长期留存，
        // 每次重排都会新增一批，长时间运行持续增长。
        const QPointer<QPropertyAnimation> guard(animation);
        connect(animation, &QPropertyAnimation::finished, this, [this, widget, guard]() {
            m_geometryAnimations.remove(widget);
            if (guard) {
                guard->deleteLater();
            }
        });
    }
    // 目标与时长都没变时不要重启：stop()+start() 会把缓动进度清零，拖拽中
    // 每个布局 pass 都让卡片从当前位置重新开始挪，看起来永远追不上目标槽位。
    if (animation->state() == QAbstractAnimation::Running
        && animation->endValue().toRect() == target
        && animation->duration() == m_animationDuration) {
        return;
    }

    animation->setDuration(m_animationDuration);

    animation->stop();
    animation->setStartValue(widget->geometry());
    animation->setEndValue(target);
    animation->start();
}

void DragGridLayout::stopAnimationForWidget(QWidget *widget)
{
    if (!widget) {
        return;
    }

    QPointer<QPropertyAnimation> animation = m_geometryAnimations.take(widget);
    if (animation) {
        animation->stop();
        delete animation.data();
    }
}

void DragGridLayout::handleWidgetDestroyed(QObject *obj)
{
    removeDestroyedWidget(qobject_cast<QWidget *>(obj));
}

void DragGridLayout::removeDestroyedWidget(QWidget *widget)
{
    if (!widget) {
        return;
    }

    // 此时控件处于析构中：只删除布局项、清理动画表项与忽略标记，
    // 不得调用控件任何成员函数。
    const int placeholderAnchor = placeholderAnchorIndex();
    int removedIndex = -1;
    for (int index = 0; index < m_items.size(); ++index) {
        const Item &item = m_items.at(index);
        if (item.layoutItem && item.layoutItem->widget() == widget) {
            delete item.layoutItem;
            m_items.removeAt(index);
            removedIndex = index;
            break;
        }
    }

    // 几何动画以控件为父对象，会随控件一起销毁；这里只需清掉表项。
    m_geometryAnimations.remove(widget);

    if (m_ignoredWidget == widget) {
        // 被忽略项即占位槽的"洞"，控件没了占位含义也随之消失。
        m_ignoredWidget = nullptr;
        m_placeholderIndex = -1;
    } else if (m_placeholderIndex >= 0) {
        const int adjustedAnchor = removedIndex >= 0 && removedIndex < placeholderAnchor
                ? placeholderAnchor - 1
                : placeholderAnchor;
        m_placeholderIndex = visualIndexFromAnchor(adjustedAnchor);
    }

    invalidate();
}

int DragGridLayout::targetIndexAt(const QPoint &pos) const
{
    if (m_items.isEmpty()) {
        return -1;
    }

    const QMargins margins = contentsMargins();
    const QRect contentRect = geometry().adjusted(margins.left(), margins.top(),
                                                   -margins.right(), -margins.bottom());
    if (!contentRect.isValid()) {
        return -1;
    }

    const int columns = effectiveColumnCount();
    if (columns <= 0) {
        return -1;
    }

    const QSize cellSize = effectiveCellSize(contentRect);
    if (cellSize.isEmpty()) {
        return -1;
    }

    const int itemCount = visualItemCount();
    if (pos.y() < contentRect.top()) {
        return 0;
    }

    const int layoutSpacing = qMax(0, spacing());
    const int stepHeight = qMax(1, cellSize.height() + layoutSpacing);
    const int rows = qMax(1, (itemCount + columns - 1) / columns);

    // 最后一行下方的空白不属于任何单元格：把 y 限制进末行后仍由 x 决定落点，
    // 会把"拖到网格下方"错算成末行中间的插入位（4 项 2 列时返回索引 1）。
    // 该区域直接视为追加到末尾，后续占位补偿照常生效。
    const int lastRowBottom = contentRect.top() + rows * stepHeight - layoutSpacing;
    const int slotIndex = pos.y() >= lastRowBottom
            ? itemCount
            : targetIndexInRow(pos,
                               qBound(0, (pos.y() - contentRect.top()) / stepHeight, rows - 1),
                               contentRect, columns, cellSize, itemCount);

    // 拖拽中被拖项的占位槽被保留：光标命中的是"含占位槽"的静态单元格序号，
    // 换算为"排除被拖项后的插入位"时，位于占位槽右侧的序号要减 1。补偿
    // 基准用当前占位索引而非被拖项的原始索引：拖拽开始时两者相等，快速
    // 释放（一两个 move 事件即释放）正确；占位符移动后若仍按原始索引补偿，
    // 稳态落点会过冲，悬停占位格时占位符会从光标下逃走一格。以占位索引
    // 补偿时，落点恒等于"光标左侧已渲染项数"，悬停占位格任何半区都原地
    // 不动。键盘拖拽直接写 placeholderIndex，不经此路径，不受补偿影响。
    // 补偿只认"实际生效的占位"（hasActivePlaceholder）：忽略项不在布局中或
    // 占位索引失效时，静态序号里没有被跳过的格子，减一会让落点前移一格。
    const int placeholderIndex = hasActivePlaceholder() ? m_placeholderIndex : -1;
    const int insertionIndex = placeholderIndex >= 0 && placeholderIndex < slotIndex
            ? slotIndex - 1
            : slotIndex;
    return qBound(0, insertionIndex, m_items.size() - 1);
}

int DragGridLayout::targetIndexInRow(const QPoint &pos, int row, const QRect &contentRect,
                                     int columns, const QSize &cellSize, int itemCount) const
{
    // 返回静态槽位序号，允许等于 itemCount 表示"追加到末尾"；
    // 越界 clamp 由 targetIndexAt 的补偿逻辑统一处理。
    const int rowStart = row * columns;
    if (rowStart >= itemCount) {
        return itemCount;
    }

    const int rowEnd = qMin(itemCount - 1, rowStart + columns - 1);
    for (int index = rowStart; index <= rowEnd; ++index) {
        const QRect cell = cellRect(index, contentRect, columns, cellSize, itemCount);
        if (!cell.isValid()) {
            continue;
        }

        if (pos.x() < cell.left()) {
            return index;
        }
        if (pos.x() <= cell.right()) {
            if (columns == 1) {
                return (pos.y() - cell.top()) * 2 >= cell.height()
                        ? index + 1
                        : index;
            }
            return (pos.x() - cell.left()) * 2 >= cell.width()
                    ? index + 1
                    : index;
        }
    }

    return rowEnd + 1;
}

QRect DragGridLayout::placeholderRectAt(int placeholderIndex) const
{
    const QMargins margins = contentsMargins();
    const QRect contentRect = geometry().adjusted(margins.left(), margins.top(),
                                                  -margins.right(), -margins.bottom());
    return cellRectForIndex(placeholderIndex, contentRect);
}

} // namespace YJDragGrid

