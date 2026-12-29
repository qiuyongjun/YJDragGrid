#ifndef DRAGGRIDLAYOUT_H
#define DRAGGRIDLAYOUT_H

#include <QHash>
#include <QList>
#include <QLayout>
#include <QPointer>
#include <QSize>
#include <QtGlobal>

#include <YJDragGrid/YJDragGridGlobal.h>

class QEvent;
class QPropertyAnimation;
class QWidget;

namespace YJDragGrid {

class YJDRAGGRID_EXPORT DragGridLayout : public QLayout
{
    Q_OBJECT
    Q_DISABLE_COPY(DragGridLayout)

public:
    // 创建拖拽网格布局。
    explicit DragGridLayout(QWidget *parent = nullptr);
    ~DragGridLayout() override;

    // 添加布局项，所有权转移给布局。支持两类项：控件项与 spacer 等非控件项。
    // 控件项会像 QLayout::addWidget() 一样经 addChildWidget() 归入布局宿主，
    // 成为宿主的子控件；两类项都占用一个槽位并收到分配的几何矩形（控件带
    // 动画，非控件项直接 setGeometry()）。
    // 嵌套布局（item->layout() 非空）不受支持：子布局里的控件进不了控件视图，
    // 空状态、按键过滤、摘除与 clear() 都无法管理它们。addItem() 会打印警告
    // 并丢弃该项（所有权已转移，项随调用销毁）。卡片自带的内部布局不受影响：
    // addWidget() 包装的是卡片本身，不是它的布局。
    void addItem(QLayoutItem *item) override;
    void addWidget(QWidget *widget, Qt::Alignment alignment = {});
    void insertWidget(int index, QWidget *widget, Qt::Alignment alignment = {});

    QLayoutItem *itemAt(int index) const override;
    QLayoutItem *takeAt(int index) override;
    int count() const override;

    void setGeometry(const QRect &rect) override;
    QSize sizeHint() const override;
    QSize minimumSize() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    Qt::Orientations expandingDirections() const override;

    // 返回配置的最大列数。
    int columnCount() const;
    // 设置最大列数，非法值会被限制为至少 1 列。
    void setColumnCount(int columnCount);

    // 返回配置的单元格最小尺寸。
    QSize minimumCellSize() const;
    // 设置单元格最小尺寸，布局会同时考虑子控件最小尺寸。
    void setMinimumCellSize(const QSize &size);

    // 返回是否启用等宽单元格。
    bool equalCellSizeEnabled() const;
    // 设置是否按可用宽度扩展所有单元格。
    void setEqualCellSizeEnabled(bool enable);

    // 返回是否让不完整行按剩余项目数填满整行。
    bool fillIncompleteRowEnabled() const;
    // 设置不完整行是否填满整行。
    void setFillIncompleteRowEnabled(bool enable);

    // 返回当前实际用于布局的列数。
    int effectiveColumnCount() const;

    // 返回拖拽中被布局临时忽略的控件。
    QWidget *ignoredWidget() const;
    // 设置拖拽中临时忽略的控件，由占位符补齐它的视觉位置。
    void setIgnoredWidget(QWidget *widget);

    // 返回布局几何动画时长。
    int animationDuration() const;
    // 设置布局几何动画时长，单位毫秒。
    void setAnimationDuration(int ms);

    // 返回当前占位符索引，-1 表示未显示占位符。
    int placeholderIndex() const;
    // 设置占位符索引，越界值会被限制到有效范围。
    void setPlaceholderIndex(int index);

    // 按当前顺序返回布局管理的控件。
    QList<QWidget *> widgets() const;
    // 返回控件在布局项序列中的索引（spacer 等非控件项同样计数），未找到返回 -1。
    // 这是布局索引空间，与 DragGridWidget::indexOf() 的控件索引空间不同。
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    int indexOf(const QWidget *widget) const override;
#else
    int indexOf(QWidget *widget) const override;
    int indexOf(const QWidget *widget) const;
#endif
    // 取出指定索引控件并释放布局项，不销毁控件。
    QWidget *takeWidget(int index);
    // 移动布局项到移动后的最终索引，索引无效或未变化时返回 false。
    // from 与 to 都必须是现存布局项索引（0 至 count()-1）；越界的 to 不会被
    // 收敛到首位或末位，而是直接拒绝，且不改动布局顺序。
    bool moveItem(int from, int to);
    // 返回指定视觉索引对应的单元格矩形。
    QRect cellRectForIndex(int index, const QRect &contentsRect) const;

    // 根据鼠标位置计算目标插入索引（已考虑前后半区、首/尾/空白区域；
    // 拖拽中会对被保留的占位槽做补偿，返回值可直接用作 moveItem 的目标索引）。
    int targetIndexAt(const QPoint &pos) const;
    // 返回指定占位索引在当前布局中的几何矩形。
    QRect placeholderRectAt(int placeholderIndex) const;

signals:
    // 控件成为布局项时发出。QLayout::addWidget()、手工 addItem() 等所有入队路径
    // 都会经过这里，容器层据此补建生命周期回调与按键过滤。
    void widgetAdded(QWidget *widget);
    // 控件布局项被 takeAt() 摘除时发出：宿主直接操作布局、QLayout::removeWidget()
    // 与跨布局 addWidget() 触发的自动摘除都会经过这里。控件本身仍存活，调用方
    // 仍持有布局项；控件析构与布局自身析构触发的摘除不会发出。直接用 takeAt()
    // 摘除正在拖拽的卡片且卡片仍是网格子控件时，卡片会在下一轮事件循环恢复显示
    // 在旧坐标上，调用方需自行接管其位置/显隐，避免与补位卡片重叠。
    void widgetRemoved(QWidget *widget);

private:
    struct Item {
        QLayoutItem *layoutItem = nullptr;
    };

    bool eventFilter(QObject *watched, QEvent *event) override;

    QSize effectiveCellSize(const QRect &contentRect) const;
    // 每次按子控件当前 minimumSize 现算：控件最小尺寸可能在运行期变化，
    // 缓存无法可靠失效（LayoutRequest 发送给父控件而非控件自身）。
    // 拖拽中被忽略的隐藏控件按可见口径补算，避免其约束随隐藏丢失。
    QSize minimumCellSizeForItems() const;
    int minimumColumnCount() const;
    int rowCount() const;
    bool hasActivePlaceholder() const;
    // 返回占位槽在布局项序列中的锚点：槽位位于该索引项之前，等于 count() 表示末尾；
    // 无占位槽时返回 -1。
    int placeholderAnchorIndex() const;
    // 把"布局项序列中的锚点"换算成"视觉槽位序号"并收敛到有效范围；空布局返回 -1。
    // 三处维护占位索引的路径（插入、显式移除、外部销毁）共用同一换算，避免各自
    // 重写忽略项偏移而分叉。
    int visualIndexFromAnchor(int anchor) const;
    int visualItemCount() const;
    QSize expandedSizeForItem(const Item &item, const QSize &cellSize) const;
    int clampedInsertIndex(int index) const;

    QRect cellRect(int index, const QRect &contentRect, int columns,
                   const QSize &cellSize, int itemCount) const;
    int targetIndexInRow(const QPoint &pos, int row, const QRect &contentRect,
                         int columns, const QSize &cellSize, int itemCount) const;

    void setWidgetGeometryAnimated(QWidget *widget, const QRect &target);
    // 把单元格矩形分配给布局项：控件走几何过渡，非控件项直接 setGeometry()。
    void setItemGeometry(QLayoutItem *item, const QRect &target);
    void stopAnimationForWidget(QWidget *widget);
    // 控件被外部直接销毁时调用：摘除布局项并清理残留状态，不触碰控件本身。
    // 用成员函数而不是 lambda 建立 destroyed 连接，摘除时才能只断开布局
    // 自己这一条，不波及其他以本布局为 receiver 的连接。
    void handleWidgetDestroyed(QObject *obj);
    void removeDestroyedWidget(QWidget *widget);

private:
    QList<Item> m_items;
    int m_columnCount = 4;
    QSize m_minimumCellSize = QSize(400, 300);
    bool m_equalCellSizeEnabled = true;
    bool m_fillIncompleteRowEnabled = false;
    QWidget *m_ignoredWidget = nullptr;
    int m_placeholderIndex = -1;
    int m_animationDuration = 200;
    // 析构标记：拆解布局时不再发 widgetRemoved，观察者不该在半销毁阶段被通知。
    bool m_destroying = false;

    // 控件几何过渡动画
    QHash<QWidget *, QPointer<QPropertyAnimation>> m_geometryAnimations;
};

} // namespace YJDragGrid

#endif // DRAGGRIDLAYOUT_H
