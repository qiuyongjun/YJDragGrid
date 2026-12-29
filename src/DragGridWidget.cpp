#include <YJDragGrid/DragGridWidget.h>

#include <YJDragGrid/DragGridLayout.h>

#include <QCursor>
#include <QAbstractScrollArea>
#include <QAbstractSlider>
#include <QApplication>
#include <QChildEvent>
#include <QColor>
#include <QComboBox>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGraphicsOpacityEffect>
#include <QKeyEvent>
#include <QLabel>
#include <QLayoutItem>
#include <QMouseEvent>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPointer>
#include <QPropertyAnimation>
#include <QResizeEvent>
#include <QScrollBar>
#include <QScrollArea>
#include <QTimer>
#include <QtGlobal>

#include <utility>

namespace YJDragGrid {

namespace {

// 文本输入、下拉、滑块与滚动区域对 Space 有独立语义，拖拽拾取不能抢占，
// 否则卡片内的输入框将无法输入空格。
bool spaceBelongsToFocusWidget(const QObject *watched)
{
    const auto *widget = qobject_cast<const QWidget *>(watched);
    if (!widget) {
        return true;
    }

    return widget->testAttribute(Qt::WA_InputMethodEnabled)
            || qobject_cast<const QComboBox *>(widget) != nullptr
            || qobject_cast<const QAbstractSlider *>(widget) != nullptr
            || qobject_cast<const QAbstractScrollArea *>(widget) != nullptr;
}

// 判断控件是否属于另一个（嵌套的）拖拽网格。嵌套网格自行管理按键，
// 外层不得把过滤器装到它的子树上，否则会抢走内层的 Space 拾取。
bool belongsToNestedGrid(const QWidget *widget, const DragGridWidget *owner)
{
    for (const QWidget *current = widget; current; current = current->parentWidget()) {
        if (const auto *grid = qobject_cast<const DragGridWidget *>(current)) {
            return grid != owner;
        }
    }
    return false;
}

} // namespace

DragGridWidget::DragGridWidget(QWidget *parent)
    : QWidget(parent)
{
    // orderUpdated 携带 QList<QWidget *>，队列连接与跨线程调用前需要注册。
    qRegisterMetaType<QList<QWidget *>>("QList<QWidget *>");

    setFocusPolicy(Qt::StrongFocus);

    m_gridLayout = new DragGridLayout(this);
    m_gridLayout->setAnimationDuration(m_animationDuration);
    setLayout(m_gridLayout);

    // 用 QFrame 承载占位符：它自带 frame 绘制路径，未提供 QSS 时也能看见落点；
    // 调用方仍可通过 #GridPlaceholder 样式表覆盖默认外观；半透明背景色会叠加在内置填充上。
    auto *placeholder = new QFrame(this);
    placeholder->setObjectName("GridPlaceholder");
    placeholder->setFrameShape(QFrame::StyledPanel);
    placeholder->setLineWidth(2);
    placeholder->setAttribute(Qt::WA_StyledBackground, true);
    QPalette placeholderPalette = placeholder->palette();
    QColor placeholderFill = placeholderPalette.color(QPalette::Highlight);
    placeholderFill.setAlpha(48);
    placeholderPalette.setColor(QPalette::Window, placeholderFill);
    placeholder->setPalette(placeholderPalette);
    placeholder->setAutoFillBackground(true);
    placeholder->setVisible(false);
    m_placeholderWidget = placeholder;

    auto *placeholderOpacity = new QGraphicsOpacityEffect(m_placeholderWidget);
    placeholderOpacity->setOpacity(m_placeholderOpacity);
    m_placeholderWidget->setGraphicsEffect(placeholderOpacity);

    m_placeholderPulseAnimation = new QPropertyAnimation(placeholderOpacity, "opacity", this);
    m_placeholderPulseAnimation->setDuration(m_placeholderPulseDuration);
    m_placeholderPulseAnimation->setStartValue(qMax(0.0, m_placeholderOpacity * 0.6));
    m_placeholderPulseAnimation->setKeyValueAt(0.5, qMin(1.0, m_placeholderOpacity * 1.4));
    m_placeholderPulseAnimation->setEndValue(qMax(0.0, m_placeholderOpacity * 0.6));
    m_placeholderPulseAnimation->setLoopCount(-1);

    m_emptyStateLabel = new QLabel(m_emptyText, this);
    m_emptyStateLabel->setObjectName("GridEmptyState");
    m_emptyStateLabel->setAlignment(Qt::AlignCenter);
    m_emptyStateLabel->hide();

    m_scrollTimer = new QTimer(this);
    m_scrollTimer->setInterval(m_scrollTimerInterval);

    connect(m_scrollTimer, &QTimer::timeout, this, &DragGridWidget::slot_scrollTimer_timeOut);

    // 布局是所有控件的唯一入口：直接经 QLayout::addWidget()/addItem() 加入的卡片
    // 也要接上 destroyed 回调、按键过滤器与空状态刷新，不能只覆盖 addWidget() 路径。
    // 放到成员初始化之后连接，处理器被触发时占位符、空状态等对象已经就绪。
    connect(m_gridLayout, &DragGridLayout::widgetAdded,
            this, &DragGridWidget::handleLayoutWidgetAdded);
    connect(m_gridLayout, &DragGridLayout::widgetRemoved,
            this, &DragGridWidget::handleLayoutWidgetRemoved);

    updateEmptyState();
}

QScrollArea *DragGridWidget::effectiveScrollArea() const
{
    if (m_scrollAreaExplicit) {
        return m_explicitScrollArea.data();
    }

    // 惰性解析而不是构造时缓存：调用方通常是先 new 出网格、再交给 QScrollArea
    // 或滚动区内部的布局，构造那一刻父级链还不完整。
    // 用 QWidget * 遍历而不是 const QWidget *：Qt 5 的 qobject_cast 在
    // const 源对象上只能返回 const 指针，转成非 const 的 QScrollArea * 编译不过。
    for (QWidget *ancestor = parentWidget(); ancestor; ancestor = ancestor->parentWidget()) {
        if (auto *scrollArea = qobject_cast<QScrollArea *>(ancestor)) {
            return scrollArea;
        }
    }
    return nullptr;
}

QScrollArea *DragGridWidget::scrollArea() const
{
    return effectiveScrollArea();
}

void DragGridWidget::setScrollArea(QScrollArea *scrollArea)
{
    m_scrollAreaExplicit = true;
    m_explicitScrollArea = scrollArea;

    // 拖拽进行中切换滚动区域：定时器的启停要跟着新目标走，否则会停在旧目标上
    // 空转，或者明明有滚动区域却不再滚动。
    if (m_dragState != DragState::Dragging) {
        return;
    }

    m_dragScrollArea = scrollArea;
    if (m_dragScrollArea && mouseGrabber() == this) {
        m_scrollTimer->start();
    } else {
        m_scrollTimer->stop();
    }
}

DragGridWidget::~DragGridWidget()
{
    // QWidget 的析构会在 ~QObject 的连接清理之前删除子控件（~QWidget 内部调用
    // deleteChildren()），受管控件的 destroyed 仍会投递到本对象；而此刻本类成员
    //（含 m_destructing 本身）已经结束生命周期，读它属于未定义行为。
    // 必须从"接收者"一侧断开：disconnect(this) 断开的是本对象作为发送者的连接，
    // 对 destroyed 回调完全无效——那样写等于没有防护。这里逐条按发送者断开。
    // 按全部子控件而不是 m_gridLayout->widgets() 断开：宿主直接操纵布局
    //（例如 layout()->takeAt()）摘走的控件已不在 widgets() 里，但仍是本对象的
    // 子控件，同样会在析构时触发 destroyed 回调。
    m_destructing = true;
    // 拖拽仍在进行时先收掉占位状态与抓取：~QWidget 后段会处理子控件与窗口状态，
    // 那时成员已销毁，事件处理器不能再进入拖拽逻辑。
    if (m_dragState == DragState::Dragging) {
        m_gridLayout->setIgnoredWidget(nullptr);
        m_gridLayout->setPlaceholderIndex(-1);
        cleanupDragUi();
    }
    const QList<QWidget *> childWidgets = findChildren<QWidget *>();
    for (QWidget *child : childWidgets) {
        disconnect(child, nullptr, this, nullptr);
    }
    disconnect(m_scrollTimer, nullptr, this, nullptr);
}

void DragGridWidget::addWidget(QWidget *widget)
{
    insertWidget(widgets().size(), widget);
}

void DragGridWidget::insertWidget(int index, QWidget *widget)
{
    if (!widget || indexOfWidget(widget) != -1) {
        return;
    }

    // 公共索引用 widgets() 顺序；布局中可能存在 spacer 等非 widget 项，
    // 必须换算成布局索引，否则插入位置会与 takeWidget() 的语义错位。
    const QList<QWidget *> currentWidgets = widgets();
    const int widgetIndex = qBound(0, index, currentWidgets.size());
    const int layoutIndex = widgetIndex < currentWidgets.size()
            ? m_gridLayout->indexOf(currentWidgets.at(widgetIndex))
            : m_gridLayout->count();

    // 入队后的接线由 widgetAdded 处理器统一完成，覆盖 addWidget() 与直接操作
    // layout()->addWidget()/addItem() 两条路径。
    m_gridLayout->insertWidget(layoutIndex, widget);
}

void DragGridWidget::handleLayoutWidgetAdded(QWidget *widget)
{
    if (!widget) {
        return;
    }

    // 同一控件可能先被摘出布局再重新入队：UniqueConnection 只保证本类的回调
    // 不重复，不会误删宿主自己连到网格上的 destroyed 连接。
    removeDragKeyFilters(widget);
    // 布局侧的 destroyed 回调先连接、先执行；本类回调在布局项摘除后运行，
    // 空状态刷新读到的才是准确数量。
    connect(widget, &QObject::destroyed, this, &DragGridWidget::handleWidgetDestroyed,
            Qt::UniqueConnection);

    // 卡片内部的按钮等控件会先截获按键，必须统一转交给网格的拖拽状态机。
    installDragKeyFilters(widget);

    widget->show();
    updateEmptyState();
    updateGeometry();
    refreshPlaceholderAfterLayoutChange();
}

void DragGridWidget::handleLayoutWidgetRemoved(QWidget *widget)
{
    if (m_destructing || !widget) {
        return;
    }

    // 无论哪条摘除路径（宿主直接 takeAt()、QLayout::removeWidget()、跨网格
    // addWidget() 触发的自动摘除），卡片都已不属于本网格：卸载按键过滤器并
    // 断开本类的 destroyed 回调，摘除后的控件不得再被本网格截获按键或污染状态。
    // 只断本类自己建立的连接：按接收者全断会连带移除业务层以本网格为 receiver
    // 的 destroyed 回调。
    removeDragKeyFilters(widget);
    disconnect(widget, &QObject::destroyed, this, &DragGridWidget::handleWidgetDestroyed);

    if (widget == m_draggedWidget && m_dragState != DragState::Dragging) {
        // startDragOperation 的同步回调里卡片被直接摘除：dragStarted 尚未发出，
        // 只清启动现场、不补发 dragCanceled，也不重显（可见性交由摘除方决定）。
        m_gridLayout->setIgnoredWidget(nullptr);
        m_gridLayout->setPlaceholderIndex(-1);
        cleanupDragUi();
        updateEmptyState();
        updateGeometry();
        return;
    }

    if (m_dragState == DragState::Dragging && widget == m_draggedWidget) {
        // 被拖卡片被摘走（典型是转交给另一个网格）：临时占位顺序不能提交。
        // 这里可能正处于 Qt 的 QLayout::addChildWidget() 内部，先同步做完全部
        // 内部收尾，再把 dragCanceled 排队到转移调用栈之外：槽函数若同步销毁
        // 卡片，Qt 返回后会继续访问已释放对象。
        // 重显同样排到栈外：此刻卡片可能正被改父，show()/setFocus() 作用在
        // 一半属于旧宿主的控件上；可见性与焦点应由新宿主决定，执行时再确认
        // 卡片是否仍归本网格。
        resetDragStateForCancel(false);
        QPointer<QWidget> removedWidget = widget;
        QMetaObject::invokeMethod(this, [this, removedWidget]() {
            if (removedWidget && removedWidget->parentWidget() == this) {
                removedWidget->show();
            }
        }, Qt::QueuedConnection);
        scheduleDragCanceled();
        updateEmptyState();
        updateGeometry();
        return;
    }

    // 按下的卡片被摘走：释放事件不会再到达本网格，按下态立即清回空闲。
    if (widget == m_pressWidget.data()) {
        resetToIdle();
    }

    updateEmptyState();
    updateGeometry();
    // 拖拽中摘走其他卡片时，占位符与镜像需按新布局刷新，与外部销毁路径一致；
    // 空闲时该调用立即返回。
    refreshPlaceholderAfterLayoutChange();
}

void DragGridWidget::handleWidgetDestroyed(QObject *obj)
{
    if (m_destructing) {
        return;
    }

    // 按下目标被销毁时状态机必须回到空闲，但"谁被销毁了"不能只靠下一行的
    // QPointer 比较：destroyed() 的发射点因对象类型而异——Qt 6 的 QWidget 在
    // ~QWidget 里自行发出（此时弱引用仍有效），普通 QObject 才在 ~QObject 里
    // 发出、且已在清空弱引用之后。把状态收敛绑死在这条内部时序上，一旦发射点
    // 或清理顺序变化，Pressed 就会滞留到下一次鼠标事件（Space 只在 Idle 生效，
    // 这段时间键盘拖拽按不动）。状态为 Pressed 而按下目标已为空，只可能是
    // 它被销毁了：QPointer 跟踪任何 QObject，这里直接复位状态机。
    if (m_dragState == DragState::Pressed && !m_pressWidget) {
        resetToIdle();
    }

    // startDragOperation 期间 m_draggedWidget 已指向目标而状态仍是 Idle（键盘路径），
    // 不能因为 Idle 提前返回而留下指向已析构卡片的 m_draggedWidget。
    if (m_dragState == DragState::Idle && obj != static_cast<QObject *>(m_draggedWidget)) {
        // 布局侧回调已先摘除布局项；此处补齐容器侧的空状态刷新。
        updateEmptyState();
        updateGeometry();
        return;
    }

    if (obj != static_cast<QObject *>(m_draggedWidget)
        && obj != static_cast<QObject *>(m_pressWidget.data())) {
        // 拖拽/按压目标之外的其他受管控件被外部销毁：布局侧已摘除布局项，
        // 这里补齐空状态、几何与占位符刷新即可，不终止进行中的拖拽。
        // 拖拽中与 API 移除路径共用同一刷新入口：占位符几何、键盘镜像与
        // 视口跟随都要按新槽位更新，只重画占位符会把镜像留在删除前的坐标。
        updateEmptyState();
        updateGeometry();
        if (m_dragState == DragState::Dragging) {
            refreshPlaceholderAfterLayoutChange();
        } else {
            m_gridLayout->activate();
            updatePlaceholder();
        }
        return;
    }

    // cleanupDragUi() 不触碰被拖拽控件，可安全在控件析构中调用；
    // 忽略标记和占位符索引需先复位，让布局回到无占位状态。
    if (m_dragState == DragState::Dragging || obj == static_cast<QObject *>(m_draggedWidget)) {
        m_gridLayout->setIgnoredWidget(nullptr);
        m_gridLayout->setPlaceholderIndex(-1);
    }
    cleanupDragUi();
    updateEmptyState();
    updateGeometry();
}

void DragGridWidget::removeWidget(QWidget *widget)
{
    // 将控件从布局中移除并解除父子关系；调用者获得 widget 所有权，需自行管理生命周期。
    // takeWidget() 按 widgets() 顺序取索引，不能直接传布局项索引（可能含 spacer）。
    const int index = widgets().indexOf(widget);
    if (index < 0 || !takeWidget(index)) {
        return;
    }

    updateGeometry();
}

void DragGridWidget::deleteWidget(QWidget *widget)
{
    const int index = widgets().indexOf(widget);
    if (index < 0) {
        return;
    }

    QWidget *targetWidget = takeWidget(index);
    if (!targetWidget) {
        return;
    }

    targetWidget->deleteLater();
    updateGeometry();
}

QWidget *DragGridWidget::takeWidget(int index)
{
    QWidget *targetWidget = m_gridLayout->widgets().value(index, nullptr);
    if (!targetWidget) {
        return nullptr;
    }

    // 删除拖拽中的控件时按取消处理，避免把临时占位顺序提交为业务顺序。
    if (targetWidget == m_draggedWidget) {
        cancelDrag();
    }

    // widgets() 会跳过非 widget 布局项（例如调用方加入的 spacer），它返回的索引
    // 不能直接当作布局索引使用，必须按控件重新换算，否则会摘错对象。
    const int layoutIndex = m_gridLayout->indexOf(targetWidget);
    if (layoutIndex < 0) {
        return nullptr;
    }

    targetWidget = m_gridLayout->takeWidget(layoutIndex);
    if (!targetWidget) {
        return nullptr;
    }

    // 控件已脱离网格，断开回调并卸载按键过滤器，避免移除后的操作触发无关状态。
    detachWidget(targetWidget);
    refreshPlaceholderAfterLayoutChange();
    updatePlaceholder();
    updateEmptyState();
    return targetWidget;
}

void DragGridWidget::detachWidget(QWidget *widget)
{
    if (!widget) {
        return;
    }

    removeDragKeyFilters(widget);
    // 与 handleLayoutWidgetRemoved 同一口径：只断本类自己的回调，不碰业务层
    // 以本网格为 receiver 的连接。
    disconnect(widget, &QObject::destroyed, this, &DragGridWidget::handleWidgetDestroyed);
    widget->hide();
    widget->setParent(nullptr);
}

void DragGridWidget::clear()
{
    // 拖拽目标也在待清列表里，先按取消处理，避免把临时占位顺序写回业务顺序。
    if (m_dragState == DragState::Dragging) {
        cancelDrag();
    }
    // dragCanceled() 槽函数可能再次拾取（取消收尾已把焦点交回卡片）：新一轮
    // 拖拽不能被复位打回空闲，否则隐藏卡片、占位符、镜像与键盘抓取都会失去
    // 收尾路径。保留该状态，让下面的摘除路径经 widgetRemoved 正常取消它。
    if (m_dragState != DragState::Dragging) {
        resetToIdle();
    }

    // 用 takeAt 而不是 count()+takeWidget()：布局中可能存在非 widget 项
    //（例如调用方通过 layout()->addItem() 加入的 spacer），此时 count() 永远
    // 大于 0，而 widgets() 取不到任何控件，循环会卡死。
    // takeAt 会在返回前同步发出 widgetRemoved，槽函数可能就地销毁控件：摘除前
    // 先挂 QPointer，控件已销毁时只回收布局项，不再 detachWidget()/deleteLater()。
    while (m_gridLayout->count() > 0) {
        QLayoutItem *existing = m_gridLayout->itemAt(0);
        QPointer<QWidget> widgetGuard = existing ? existing->widget() : nullptr;
        QLayoutItem *item = m_gridLayout->takeAt(0);
        if (!item) {
            // 控件在通知中被销毁且布局项不可回收：继续清理剩余项。
            continue;
        }
        QWidget *widget = widgetGuard.data();
        delete item;
        if (!widget) {
            continue;
        }
        detachWidget(widget);
        widget->deleteLater();
    }

    updatePlaceholder();
    updateEmptyState();
    updateGeometry();
}

int DragGridWidget::columnCount() const
{
    return m_gridLayout->columnCount();
}

int DragGridWidget::count() const
{
    return m_gridLayout->count();
}

int DragGridWidget::widgetCount() const
{
    // 只数控件项：布局里可能有调用方加入的 spacer，count() 会把它算进去。
    // 直接遍历布局项而不是 widgets()：这里只要数量，构造整张控件列表是
    // 一次无谓的分配，批量查询时会被放大。
    int widgets = 0;
    const int items = m_gridLayout->count();
    for (int index = 0; index < items; ++index) {
        // QLayoutItem::widget() 在 Qt 5 是非 const 成员（Qt 6 才改成 const），
        // 这里不能用 const 指针，否则 Qt 5 下报 discards qualifiers。
        QLayoutItem *item = m_gridLayout->itemAt(index);
        if (item && item->widget()) {
            ++widgets;
        }
    }
    return widgets;
}

QList<QWidget *> DragGridWidget::widgets() const
{
    return m_gridLayout->widgets();
}

QWidget *DragGridWidget::widgetAt(int index) const
{
    // 直接用布局的控件序取值：widgets() 会跳过 spacer 等非 widget 项，
    // 因此这里不需要再换算布局索引。
    return widgets().value(index, nullptr);
}

int DragGridWidget::indexOf(const QWidget *widget) const
{
    if (!widget) {
        return -1;
    }

    // QList<QWidget *>::indexOf() 要求非 const 指针，这里显式比较避免强转。
    const QList<QWidget *> current = widgets();
    for (int index = 0; index < current.size(); ++index) {
        if (current.at(index) == widget) {
            return index;
        }
    }
    return -1;
}

bool DragGridWidget::moveWidget(int from, int to)
{
    const QList<QWidget *> current = widgets();
    // 与 insertWidget() 不同，这里两个参数都必须是现存索引：静默收敛会退化成
    // "移动到末尾"，调用方的越界 bug 会被掩盖。
    if (from < 0 || from >= current.size() || to < 0 || to >= current.size()) {
        return false;
    }

    const int targetIndex = to;
    if (from == targetIndex) {
        return false;
    }

    // 按控件身份而不是索引跨过取消流程：cancelDrag() 会同步发 dragCanceled()，
    // 槽函数可能增删或重排卡片，取消前缓存的索引在信号之后不再可信。
    const QPointer<QWidget> widget = current.at(from);
    const QPointer<QWidget> anchor = current.at(targetIndex);

    // 与拖拽落位同等对待：占位槽会跟着布局项移动，残留的占位索引会指向错误槽位。
    if (m_dragState == DragState::Dragging) {
        cancelDrag();
    }
    if (m_dragState == DragState::Dragging) {
        // dragCanceled() 槽函数里开始了新一轮拖拽（取消收尾已把焦点交回卡片）：
        // 保留这轮拖拽并放弃本次重排。既不能在活动拖拽之上移动布局项，也不能
        // 把它复位成空闲——卡片会停在被隐藏状态，抓取与占位符无人归还。
        return false;
    }
    resetToIdle();

    // dragCanceled() 之后按原卡片重新定位；任一卡片已被移除就放弃，
    // 否则过期索引会移动错误的控件，发出的索引信号也和实际顺序对不上。
    if (!widget || !anchor) {
        return false;
    }
    const QList<QWidget *> resolved = widgets();
    const int resolvedFrom = resolved.indexOf(widget.data());
    const int resolvedTo = resolved.indexOf(anchor.data());
    if (resolvedFrom < 0 || resolvedTo < 0) {
        return false;
    }

    // moveItem() 的目标索引是"移动后的最终位置"，与目标控件当前所在槽位等价。
    const int layoutFrom = m_gridLayout->indexOf(widget.data());
    const int layoutTo = m_gridLayout->indexOf(anchor.data());
    if (layoutFrom < 0 || layoutTo < 0) {
        return false;
    }

    if (!m_gridLayout->moveItem(layoutFrom, layoutTo)) {
        return false;
    }

    m_gridLayout->invalidate();
    m_gridLayout->activate();
    updateGeometry();

    // 程序化重排与用户重排发同一组信号，业务层的持久化逻辑无需分支。
    emit itemMoved(resolvedFrom, resolvedTo);
    emit orderUpdated(widgets());
    emit orderChanged();
    return true;
}

void DragGridWidget::setColumnCount(int columnCount)
{
    // 比较钳位之后的值：layout 会把列数收敛到至少 1 列，设 0 与设 1 是同一状态。
    const int previous = m_gridLayout->columnCount();
    m_gridLayout->setColumnCount(columnCount);
    if (m_gridLayout->columnCount() == previous) {
        return;
    }
    updateGeometry();
    refreshPlaceholderAfterLayoutChange();
    // 拖拽中上面的刷新会同步激活布局并派发 resize：槽内重入恢复原值并已通知时
    // 不再补发；发出时回读实时值，避免把入口缓存值当成当前列数发出。
    if (m_gridLayout->columnCount() != previous) {
        emit columnCountChanged(m_gridLayout->columnCount());
    }
}

QSize DragGridWidget::minimumCellSize() const
{
    return m_gridLayout->minimumCellSize();
}

void DragGridWidget::setMinimumCellSize(const QSize &size)
{
    const QSize previous = m_gridLayout->minimumCellSize();
    m_gridLayout->setMinimumCellSize(size);
    if (m_gridLayout->minimumCellSize() == previous) {
        return;
    }
    updateGeometry();
    refreshPlaceholderAfterLayoutChange();
    // 与 setColumnCount 同理：同步布局刷新中的重入恢复不重复通知，参数取实时值。
    if (m_gridLayout->minimumCellSize() != previous) {
        emit minimumCellSizeChanged(m_gridLayout->minimumCellSize());
    }
}

void DragGridWidget::setDragEnabled(bool enable)
{
    const bool previous = m_dragEnable;
    if (previous == enable) {
        // 值没变时只允许复位尚未越过阈值的按下。进行中的拖拽必须走
        // cancelDrag()：旧实现无条件把状态机打回 Idle，卡片却仍隐藏、
        // 占位符与镜像仍在，之后连释放都走不到落位。
        if (m_dragState == DragState::Pressed) {
            resetToIdle();
        }
        return;
    }

    // 先落新值再取消：cancelDrag() 同步发 dragCanceled，槽函数里可能再次
    // 触发拾取（取消收尾已把焦点交回卡片）。标记若仍是旧值，那一轮启动会被
    // startDragOperation() 当成合法启动，随后又被本函数尾部打回 Idle：卡片
    // 停在被隐藏状态、占位符与镜像残留，键盘抓取也没有人再归还。
    m_dragEnable = enable;

    if (!enable && m_dragState == DragState::Dragging) {
        cancelDrag();
        m_gridLayout->activate();
    }

    // 取消的槽函数若已开始新一轮拖拽，状态必须保留：无条件复位会让那轮
    // 拖拽失去收尾路径。
    if (m_dragState != DragState::Dragging) {
        resetToIdle();
    }

    // 内层重入 setDragEnabled(true) 若已把值改回入口值并发出通知，外层不再补发一次。
    if (m_dragEnable != previous) {
        emit dragEnabledChanged(m_dragEnable);
    }
}

bool DragGridWidget::dragEnabled() const
{
    return m_dragEnable;
}

bool DragGridWidget::isDragging() const
{
    // 只有 Dragging 才算拖拽：Pressed 只是按下尚未越过阈值，对外仍视为空闲。
    return m_dragState == DragState::Dragging;
}

int DragGridWidget::dragThreshold() const
{
    return m_dragThreshold;
}

void DragGridWidget::setDragThreshold(int threshold)
{
    const int clamped = qMax(0, threshold);
    if (m_dragThreshold == clamped) {
        return;
    }
    m_dragThreshold = clamped;
    emit dragThresholdChanged(m_dragThreshold);
}

qreal DragGridWidget::ghostScale() const
{
    return m_ghostScale;
}

void DragGridWidget::setGhostScale(qreal scale)
{
    // 上限用于约束镜像位图的内存占用：缩放比例按面积增长。
    const qreal clamped = qBound(1.0, scale, 3.0);
    if (qFuzzyCompare(m_ghostScale, clamped)) {
        return;
    }
    m_ghostScale = clamped;
    emit ghostScaleChanged(m_ghostScale);
}

QWidget *DragGridWidget::dragHandle() const
{
    return m_dragHandle;
}

void DragGridWidget::setDragHandle(QWidget *handle)
{
    m_dragHandle = handle;
}

void DragGridWidget::setDragHandleProvider(DragHandleProvider provider)
{
    // 只在按下时解析，因此切换解析器不影响进行中的拖拽。
    m_dragHandleProvider = std::move(provider);
}

DragGridWidget::DragHandleProvider DragGridWidget::dragHandleProvider() const
{
    return m_dragHandleProvider;
}

int DragGridWidget::scrollTimerInterval() const
{
    return m_scrollTimerInterval;
}

void DragGridWidget::setScrollTimerInterval(int ms)
{
    const int clamped = qMax(1, ms);
    if (m_scrollTimerInterval == clamped) {
        return;
    }
    m_scrollTimerInterval = clamped;
    m_scrollTimer->setInterval(m_scrollTimerInterval);
    emit scrollTimerIntervalChanged(m_scrollTimerInterval);
}

int DragGridWidget::animationDuration() const
{
    return m_animationDuration;
}

void DragGridWidget::setAnimationDuration(int ms)
{
    const int clamped = qMax(0, ms);
    if (m_animationDuration == clamped) {
        return;
    }
    m_animationDuration = clamped;
    m_gridLayout->setAnimationDuration(m_animationDuration);
    emit animationDurationChanged(m_animationDuration);
}

int DragGridWidget::autoScrollMargin() const
{
    return m_autoScrollMargin;
}

void DragGridWidget::setAutoScrollMargin(int margin)
{
    const int clamped = qMax(0, margin);
    if (m_autoScrollMargin == clamped) {
        return;
    }
    m_autoScrollMargin = clamped;
    emit autoScrollMarginChanged(m_autoScrollMargin);
}

int DragGridWidget::autoScrollMaxSpeed() const
{
    return m_autoScrollMaxSpeed;
}

void DragGridWidget::setAutoScrollMaxSpeed(int speed)
{
    const int clamped = qMax(0, speed);
    if (m_autoScrollMaxSpeed == clamped) {
        return;
    }
    m_autoScrollMaxSpeed = clamped;
    emit autoScrollMaxSpeedChanged(m_autoScrollMaxSpeed);
}

qreal DragGridWidget::placeholderOpacity() const
{
    return m_placeholderOpacity;
}

void DragGridWidget::setPlaceholderOpacity(qreal opacity)
{
    const qreal clamped = qBound(0.0, opacity, 1.0);
    if (qFuzzyCompare(m_placeholderOpacity, clamped)) {
        return;
    }
    m_placeholderOpacity = clamped;

    auto *opacityEffect = qobject_cast<QGraphicsOpacityEffect *>(m_placeholderWidget->graphicsEffect());
    if (opacityEffect) {
        opacityEffect->setOpacity(m_placeholderOpacity);
    }

    // 脉冲关键帧在构造时按初始透明度固定，改透明度必须同步，否则脉冲仍在旧区间振荡。
    m_placeholderPulseAnimation->setStartValue(qMax(0.0, m_placeholderOpacity * 0.6));
    m_placeholderPulseAnimation->setKeyValueAt(0.5, qMin(1.0, m_placeholderOpacity * 1.4));
    m_placeholderPulseAnimation->setEndValue(qMax(0.0, m_placeholderOpacity * 0.6));

    emit placeholderOpacityChanged(m_placeholderOpacity);
}

int DragGridWidget::placeholderPulseDuration() const
{
    return m_placeholderPulseDuration;
}

void DragGridWidget::setPlaceholderPulseDuration(int ms)
{
    const int clamped = qMax(0, ms);
    if (m_placeholderPulseDuration == clamped) {
        return;
    }
    m_placeholderPulseDuration = clamped;

    if (m_placeholderPulseDuration <= 0) {
        // 0 时长表示关闭脉冲；停止后恢复基础透明度，避免停在中间帧。
        m_placeholderPulseAnimation->stop();
        auto *opacityEffect = qobject_cast<QGraphicsOpacityEffect *>(m_placeholderWidget->graphicsEffect());
        if (opacityEffect) {
            opacityEffect->setOpacity(m_placeholderOpacity);
        }
    } else {
        m_placeholderPulseAnimation->setDuration(m_placeholderPulseDuration);
        // 拖拽中从 0 改回正值时动画已停止，需要立即恢复，而不是等下一次拖拽。
        if (m_dragState == DragState::Dragging && m_placeholderWidget->isVisible()
            && m_placeholderPulseAnimation->state() != QAbstractAnimation::Running) {
            m_placeholderPulseAnimation->start();
        }
    }

    emit placeholderPulseDurationChanged(m_placeholderPulseDuration);
}

void DragGridWidget::setEqualCellSizeEnabled(bool enable)
{
    const bool previous = m_gridLayout->equalCellSizeEnabled();
    m_gridLayout->setEqualCellSizeEnabled(enable);
    if (m_gridLayout->equalCellSizeEnabled() == previous) {
        return;
    }
    updateGeometry();
    refreshPlaceholderAfterLayoutChange();
    emit equalCellSizeEnabledChanged(m_gridLayout->equalCellSizeEnabled());
}

bool DragGridWidget::equalCellSizeEnabled() const
{
    return m_gridLayout->equalCellSizeEnabled();
}

void DragGridWidget::setFillIncompleteRowEnabled(bool enable)
{
    const bool previous = m_gridLayout->fillIncompleteRowEnabled();
    m_gridLayout->setFillIncompleteRowEnabled(enable);
    const bool current = m_gridLayout->fillIncompleteRowEnabled();
    if (current == previous) {
        return;
    }
    updateGeometry();
    refreshPlaceholderAfterLayoutChange();
    emit fillIncompleteRowEnabledChanged(current);
}

bool DragGridWidget::fillIncompleteRowEnabled() const
{
    return m_gridLayout->fillIncompleteRowEnabled();
}

QString DragGridWidget::emptyText() const
{
    return m_emptyText;
}

void DragGridWidget::setEmptyText(const QString &text)
{
    if (m_emptyText == text) {
        return;
    }
    m_emptyText = text;
    m_emptyStateLabel->setText(m_emptyText);
    updateEmptyState();
    emit emptyTextChanged(m_emptyText);
}

bool DragGridWidget::emptyStateVisible() const
{
    return m_emptyStateVisible;
}

void DragGridWidget::setEmptyStateVisible(bool visible)
{
    if (m_emptyStateVisible == visible) {
        return;
    }
    m_emptyStateVisible = visible;
    updateEmptyState();
    emit emptyStateVisibleChanged(m_emptyStateVisible);
}

void DragGridWidget::mousePressEvent(QMouseEvent *event)
{
    if (!m_dragEnable || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    // 键盘拖拽进行中不得被鼠标按下覆盖状态：否则 m_draggedWidget 成为孤儿，
    // 被隐藏的卡片无人恢复，Escape/Enter 也因状态不是 Dragging 而失效。
    // 取消当前拖拽后按正常流程重新判定目标，允许用户直接用鼠标接着拖。
    // cancelDrag() 只处理 Dragging：残留的 Pressed（释放事件丢失）也要在这里
    // 清掉，否则按在空白处返回后，下一次带左键的移动会按过期按下信息起拖。
    if (m_dragState == DragState::Dragging) {
        cancelDrag();
    }
    if (m_dragState == DragState::Dragging) {
        // dragCanceled() 槽函数里开启了新一轮拖拽：保留它，本次按下不再覆盖；
        // 同时忽略本次按下，避免它继续与后续物理释放配对。
        QWidget::mousePressEvent(event);
        return;
    }
    resetToIdle();
    // 取消的槽函数可能顺手禁用拖拽：本次按下不得再进入按下态，否则随后的
    // 左键移动会带着过期按下信息进入启动流程再回滚。
    if (!m_dragEnable) {
        QWidget::mousePressEvent(event);
        return;
    }

    QWidget *hitWidget = childAt(event->pos());
    if (!hitWidget) {
        QWidget::mousePressEvent(event);
        return;
    }

    // 命中的通常是卡片内部子控件，需要映射回布局管理的卡片。
    QWidget *targetWidget = nullptr;
    for (QWidget *w : widgets()) {
        if (w == hitWidget || w->isAncestorOf(hitWidget)) {
            targetWidget = w;
            break;
        }
    }

    if (!targetWidget) {
        QWidget::mousePressEvent(event);
        return;
    }

    // 手柄按卡片解析（解析器优先，其次全局手柄）：只有手柄子树内的按下才启动拖拽。
    // 解析需要先确定卡片，因此这一步必须在 targetWidget 之后。
    if (QWidget *handle = dragHandleForCard(targetWidget)) {
        if (!isUnderDragHandle(hitWidget, handle)) {
            QWidget::mousePressEvent(event);
            return;
        }
    }

    m_dragState = DragState::Pressed;
    m_pressWidget = targetWidget;
    m_pressPos = event->pos();
    m_pressOffset = event->pos() - targetWidget->pos();
    event->accept();
}

void DragGridWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragState == DragState::Pressed) {
        // 释放事件可能丢失（窗口系统抢占、隐藏后重新显示等），移动事件自带
        // 的按键状态才是当前真值：左键已松开时不得按过期按下态启动拖拽。
        if (!(event->buttons() & Qt::LeftButton)) {
            resetToIdle();
            QWidget::mouseMoveEvent(event);
            return;
        }
        if ((event->pos() - m_pressPos).manhattanLength() > m_dragThreshold) {
            // 启动失败（如按住的控件已被程序移除，或已被销毁到 QPointer 置空）
            // 时不得进入 Dragging，否则状态机卡死：cancelDrag 会因
            // m_draggedWidget 为空而直接返回。
            if (!startDragOperation(m_pressWidget.data(), m_pressOffset)) {
                // 启动钩子（clearFocus/hide 的同步事件）里若已重入开启新一轮
                // 拖拽，不得把它复位成空闲：隐藏卡片、占位符、镜像与抓取都
                // 属于那轮新拖拽。
                if (m_dragState != DragState::Dragging) {
                    resetToIdle();
                }
                QWidget::mouseMoveEvent(event);
                return;
            }
            enterDraggingState(m_draggedWidget);
        } else {
            return;
        }
    }

    if (m_dragState != DragState::Dragging) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    // 键盘拖拽未抓鼠标：忽略仍按住左键的无关移动（如重入拾取后尚未松开的旧按下），
    // 避免改写键盘拖拽的落点与镜像；无按键悬停维持原行为。
    if (mouseGrabber() != this && (event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }

    const QPoint cursorPos = event->pos();
    updateDragFeedback(cursorPos);

    event->accept();
}

void DragGridWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    if (m_dragState == DragState::Dragging) {
        // 只有持有鼠标抓取的拖拽才由鼠标释放提交落位：键盘拖拽未抓鼠标，收到无关
        // 释放（如重入拾取后旧物理按下松开）时不得误结束本轮拖拽。
        if (mouseGrabber() != this) {
            QWidget::mouseReleaseEvent(event);
            return;
        }
        // 释放事件的坐标才是最终落点：事件压缩可能丢掉最后一次 MouseMove，
        // 只按缓存的占位索引提交会把卡片放到旧格。坐标没变则不重算：拖拽中
        // 外部增删卡片后占位索引已随布局调整，重算会丢掉保持的落点槽位。
        if (event->pos() != m_lastDragFeedbackPos) {
            updateDragFeedback(event->pos());
        }
        finishDrag();
        // show() 可能已经消费掉 dirty 标记，而落位动画需要一次以幽灵位置为
        // 起点的布局计算，这里强制重新布局。
        m_gridLayout->invalidate();
        m_gridLayout->activate();
        event->accept();
        return;
    }

    if (m_dragState == DragState::Pressed) {
        resetToIdle();
    }

    QWidget::mouseReleaseEvent(event);
}

void DragGridWidget::keyPressEvent(QKeyEvent *event)
{
    if (!m_dragEnable) {
        QWidget::keyPressEvent(event);
        return;
    }

    switch (event->key()) {
    case Qt::Key_Space:
        if (m_dragState == DragState::Idle) {
            startKeyboardDrag();
            if (m_dragState == DragState::Dragging) {
                event->accept();
            } else {
                // 没找到可拖拽的卡片时不吞按键，交还原控件（如按钮激活）。
                QWidget::keyPressEvent(event);
            }
        } else {
            QWidget::keyPressEvent(event);
        }
        return;

    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
        if (m_dragState == DragState::Dragging) {
            movePlaceholderByKey(event->key());
            event->accept();
        } else {
            QWidget::keyPressEvent(event);
        }
        return;

    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_dragState == DragState::Dragging) {
            finishDrag();
            m_gridLayout->invalidate();
            m_gridLayout->activate();
            event->accept();
        } else {
            QWidget::keyPressEvent(event);
        }
        return;

    case Qt::Key_Escape:
        if (m_dragState == DragState::Dragging) {
            cancelDrag();
            event->accept();
        } else if (m_dragState == DragState::Pressed) {
            resetToIdle();
            event->accept();
        } else {
            QWidget::keyPressEvent(event);
        }
        return;

    default:
        QWidget::keyPressEvent(event);
    }
}

void DragGridWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateEmptyState();
    refreshPlaceholderAfterLayoutChange();
}

bool DragGridWidget::eventFilter(QObject *watched, QEvent *event)
{
    // 卡片加入网格后才创建的子控件不会经过 insertWidget()，必须在这里补装过滤器。
    // 否则运行期构建的按钮会吞掉 Space，键盘拾取对该卡片失效。
    // 移出的子控件必须摘掉过滤器：重父化到卡片外之后它仍会被本网格截获方向键等。
    // 直接销毁也会走 ChildRemoved，但此时控件已退化为 QObject（qobject_cast
    // 返回空），不会去触碰正在析构的对象。
    if (event->type() == QEvent::ChildAdded || event->type() == QEvent::ChildRemoved) {
        auto *childEvent = static_cast<QChildEvent *>(event);
        if (auto *childWidget = qobject_cast<QWidget *>(childEvent->child())) {
            if (event->type() == QEvent::ChildAdded) {
                installDragKeyFilters(childWidget);
            } else {
                removeDragKeyFilters(childWidget);
            }
        }
        return QWidget::eventFilter(watched, event);
    }

    if (m_dragEnable) {
        if (event->type() == QEvent::KeyRelease && m_dragState == DragState::Dragging) {
            auto *releaseEvent = static_cast<QKeyEvent *>(event);
            if (releaseEvent->key() == Qt::Key_Space) {
                // 与拾取时被吞掉的 KeyPress 配对，避免按钮收到无按下状态的释放。
                return true;
            }
        }

        if (event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            const int key = keyEvent->key();
            // 拖拽进行中，导航与提交键必须由网格独占；空闲时只接管 Space（拾取）。
            // 其余按键保持控件原有语义，避免影响卡片内的输入框、按钮等。
            const bool dragNavigationKey =
                    m_dragState == DragState::Dragging
                    && (key == Qt::Key_Left || key == Qt::Key_Right
                        || key == Qt::Key_Up || key == Qt::Key_Down
                        || key == Qt::Key_Return || key == Qt::Key_Enter
                        || key == Qt::Key_Escape);

            if (dragNavigationKey
                || (key == Qt::Key_Space && !spaceBelongsToFocusWidget(watched))) {
                keyPressEvent(keyEvent);
                if (keyEvent->isAccepted()) {
                    return true;
                }
            }
        }
    }

    return QWidget::eventFilter(watched, event);
}

bool DragGridWidget::event(QEvent *event)
{
    // 容器被隐藏后收不到鼠标释放，按下与拖拽都必须就地收尾：拖拽走取消路径，
    // 只按下则清回空闲，否则按下态会滞留到重新显示，无按键的移动事件也会
    // 按过期的按下信息启动拖拽。析构阶段不再处理：此时本类成员已结束生命周期，
    // ~QWidget 处理窗口状态时可能再次进入这里。
    if (!m_destructing && event->type() == QEvent::Hide && m_dragState != DragState::Idle) {
        if (m_dragState == DragState::Dragging) {
            cancelDrag();
        } else {
            resetToIdle();
        }
    }

    // 布局项序列或布局参数变化不一定经过本类的 setter：宿主摘除 spacer、
    // layout()->setSpacing() 等操作只让 QLayout::invalidate() 给宿主投递
    // LayoutRequest。拖拽中必须借这个统一入口重算占位符几何与键盘镜像，
    // 否则落点提示会停在旧矩形，直到下一次鼠标移动或方向键。
    // 这里不滚动视口：布局被动变化不代表用户想跳到占位符所在位置。
    if (!m_destructing && event->type() == QEvent::LayoutRequest) {
        const bool handled = QWidget::event(event);
        refreshPlaceholderAfterLayoutChange(false);
        return handled;
    }

    return QWidget::event(event);
}

void DragGridWidget::installDragKeyFilters(QWidget *root)
{
    if (!root) {
        return;
    }

    // 若整棵子树属于嵌套网格，交给内层自行处理。
    if (belongsToNestedGrid(root, this)) {
        return;
    }

    // 卡片通常在构造期就建好全部子控件；对已存在的后代统一安装即可。
    root->installEventFilter(this);
    const QList<QWidget *> descendants = root->findChildren<QWidget *>();
    for (QWidget *child : descendants) {
        if (belongsToNestedGrid(child, this)) {
            continue;
        }
        child->installEventFilter(this);
    }
}

void DragGridWidget::removeDragKeyFilters(QWidget *root)
{
    if (!root) {
        return;
    }

    root->removeEventFilter(this);
    const QList<QWidget *> descendants = root->findChildren<QWidget *>();
    for (QWidget *child : descendants) {
        child->removeEventFilter(this);
    }
}

void DragGridWidget::slot_scrollTimer_timeOut()
{
    autoScroll();
}

int DragGridWidget::indexOfWidget(const QWidget *widget) const
{
    return m_gridLayout->indexOf(widget);
}

bool DragGridWidget::startDragOperation(QWidget *widget, const QPoint &offset, bool mouseDrag)
{
    // 取消/落位的内部清理与顺序信号槽内不启动新拖拽：否则新 dragStarted 会排到
    // 旧 dragCanceled / dragFinished 之前。终止信号本身发出时该守卫已解除。
    if (m_dragTeardownActive) {
        return false;
    }

    // 上一轮摘除触发的取消通知若还排在队列里，先补发：新拖拽的 dragStarted
    // 必须排在上一轮的 dragCanceled 之后，监听方看到的生命周期才有序。
    // 槽函数可能销毁入参卡片，先用 QPointer 观察再取回。
    QPointer<QWidget> guardedWidget = widget;
    flushPendingDragCanceled();
    widget = guardedWidget.data();

    // 补发的 dragCanceled() 槽函数里可能再次拾取并开启新一轮拖拽：保留它，
    // 本次启动直接放弃，避免覆盖新拖拽的目标、镜像与占位状态。
    if (m_dragState == DragState::Dragging) {
        return false;
    }

    if (!widget || !isVisible()) {
        return false;
    }

    int originalIndex = indexOfWidget(widget);
    if (originalIndex < 0) {
        return false;
    }

    // 拖拽开始时固化生效的滚动区域（显式设置优先，否则按父级链解析），整段
    // 拖拽沿用同一个目标：否则拖拽期间的 reparent 会让自动滚动在两次定时器
    // 回调之间换目标。
    m_dragScrollArea = effectiveScrollArea();

    m_draggedWidget = widget;
    m_dragPointOffset = offset;
    m_dragGhostCursorOffset = QPoint();

    // 启动期间 m_dragState 尚未进入 Dragging（调用方在返回 true 后才 enterDraggingState），
    // 但 grab/createDragGhost/clearFocus/hide/activate/show/grabMouse 都会同步跑业务代码，
    // 因此每个可能派发事件的阶段之后都必须按同一口径复核。
    const auto startIsStillValid = [this](QWidget *candidate) {
        return candidate && m_dragEnable && m_draggedWidget == candidate
                && m_dragState != DragState::Dragging
                && isVisible() && indexOfWidget(candidate) >= 0;
    };

    // 只清"仍属于本卡片"的临时状态：focusOut/hide 的槽函数若已接管拖拽
    //（取消或开始了另一张卡片的拖拽），不得清掉对方的状态。
    const auto rollbackStart = [this, &guardedWidget]() {
        QWidget *current = guardedWidget.data();
        if (!current || m_draggedWidget == current) {
            cleanupDragUi();
        }
    };

    // 统一回滚：若已有重入开启的完整拖拽（Dragging）接管现场，绝不清它的镜像/占位/抓取，
    // 只把本次已隐藏、且不再是当前被拖目标的卡片恢复显示；已被业务移出网格的卡片不强行放回。
    const auto abortStart = [this, &guardedWidget, &rollbackStart]() {
        if (m_dragState != DragState::Dragging) {
            rollbackStart();
        }
        QWidget *current = guardedWidget.data();
        if (current && current->isHidden() && m_draggedWidget != current
                && indexOfWidget(current) >= 0) {
            current->show();
        }
    };

    createDragGhost(widget);

    widget = guardedWidget.data();
    if (!startIsStillValid(widget) || !m_dragGhostWidget) {
        abortStart();
        return false;
    }

    // 焦点若在被拖拽控件（或其子控件）上，先收走焦点再隐藏：
    // 否则焦点会转移到下一个控件，QScrollArea 会随之滚动视口（Qt 6.9+ 行为），
    // 表现为拖拽一开始内容就跳走。
    QWidget *focusedWidget = QApplication::focusWidget();
    if (focusedWidget && (focusedWidget == widget || widget->isAncestorOf(focusedWidget))) {
        focusedWidget->clearFocus();
    }

    // clearFocus() 与随后的 hide() 都会同步派发事件，业务槽函数可能在这一刻
    // 禁用拖拽、把卡片移出网格、销毁它，甚至把整个网格隐藏掉：此时尚未进入
    // Dragging，释放与取消路径都兜不住底。启动必须按"卡片仍存活、仍受管、
    // 仍是本次拖拽目标、拖拽仍启用、容器仍可见"重新核对，任一失效都回滚。
    // 容器已隐藏仍继续启动时，卡片会停在被隐藏状态、占位符与镜像残留，且
    // 键盘抓取锁在一个不可见的控件上，用户没有任何可见的收尾入口。
    widget = guardedWidget.data();
    if (!startIsStillValid(widget)) {
        abortStart();
        return false;
    }
    originalIndex = indexOfWidget(widget);

    widget->hide();

    // hide() 之后同样重新核对：卡片在自己的 Hide 事件里被移出是最隐蔽的一条
    // 重入路径，不复查就会带着已摘除的卡片进入 Dragging。
    widget = guardedWidget.data();
    if (!startIsStillValid(widget)) {
        abortStart();
        return false;
    }

    // hide() 同样同步派发 Hide 事件：卡片的 Hide 处理器可能增删或重排其他
    // 卡片，使被拖卡片的布局索引在 hide() 之后已经变化。占位符必须落在它
    // 当前所在的槽位，否则落点错位，原地释放还会意外换序。
    originalIndex = indexOfWidget(widget);

    // 键盘也必须由网格接管：clearFocus() 之后没有任何控件持有焦点，被拖卡片又
    // 被隐藏，Escape / 方向键 / Enter 会投递给窗口而不是网格。鼠标拖拽同样受影响
    // ——按下卡片不会转移焦点，用户按住鼠标拖起来后按 Escape 通常取消不掉。
    // 用 grabKeyboard() 而不是 setFocus()：后者会触发 QScrollArea 的焦点滚动，
    // 正是上面 clearFocus() 要规避的那个问题。
    QWidget::grabKeyboard();

    m_gridLayout->setIgnoredWidget(widget);
    m_gridLayout->setPlaceholderIndex(originalIndex);
    m_gridLayout->activate();
    updatePlaceholder();

    // duration=0 的无限循环动画会立即完成并无限重启，占满事件循环 tick；
    // 0 时长表示"不要脉冲"，直接跳过启动。
    if (m_placeholderPulseDuration > 0) {
        m_placeholderPulseAnimation->start();
    }

    if (mouseDrag) {
        QWidget::grabMouse();
    }

    // 尾部的 activate()/占位符 show()/grabMouse() 同样同步跑业务代码：处理器若在此时
    // 禁用拖拽、摘除或销毁卡片、隐藏网格或另起拖拽，上面的 hide() 复查已经过了，
    // 必须在返回 true 前再核对一次，不能把失效现场交给 enterDraggingState。
    widget = guardedWidget.data();
    if (!startIsStillValid(widget)
        || m_gridLayout->ignoredWidget() != widget
        || m_gridLayout->placeholderIndex() < 0
        || !m_dragGhostWidget) {
        abortStart();
        return false;
    }

    // 边缘自动滚动依赖真实鼠标位置，只在鼠标拖拽（已抓取鼠标）时启动定时器；
    // 键盘拖拽的视口滚动由 ensurePlaceholderVisible() 负责。
    // 没有滚动区域时 autoScroll() 首行即返回，定时器空转只是白占 tick。
    if (mouseDrag && m_dragScrollArea) {
        m_scrollTimer->start();
    }
    return true;
}

void DragGridWidget::startKeyboardDrag()
{
    // 必须用应用级当前焦点：QWidget::focusWidget() 返回的是"最后一个获得过焦点的子控件"，
    // 焦点已经移出网格时它会给出过期结果，导致按 Space 拾取到错误的卡片。
    QWidget *focus = QApplication::focusWidget();
    if (!focus || (focus != this && !isAncestorOf(focus))) {
        return;
    }

    // eventFilter 的 Space 豁免只覆盖首次投递：滑块、滚动区等不消费 Space 时，
    // 未接受的按键会沿父链传播到网格，必须在拾取入口按当前焦点再判一次。
    if (spaceBelongsToFocusWidget(focus)) {
        return;
    }

    QWidget *targetWidget = nullptr;
    for (QWidget *w : widgets()) {
        if (w == focus || w->isAncestorOf(focus)) {
            targetWidget = w;
            break;
        }
    }

    if (!targetWidget) {
        return;
    }

    if (!startDragOperation(targetWidget, QPoint(targetWidget->width() / 2, targetWidget->height() / 2), false)) {
        return;
    }
    enterDraggingState(m_draggedWidget);
}

void DragGridWidget::resetToIdle()
{
    // 空闲态必须连同按下目标一起清掉：Pressed 残留会让下一次移动事件按过期
    // 按下信息启动拖拽，也让键盘拾取在错误的目标上生效。释放、取消、隐藏、
    // 销毁与 API 移出都经由这里，避免某条分支只改了一半。
    m_dragState = DragState::Idle;
    m_pressWidget = nullptr;
}

void DragGridWidget::enterDraggingState(QWidget *widget)
{
    // 先置位状态再发信号：槽函数里调用 setDragEnabled(false)、moveWidget()
    // 或再次拾取时，看到的是一个完整一致的拖拽状态。
    m_dragState = DragState::Dragging;
    emit dragStarted(widget);
}

void DragGridWidget::applyPlaceholderIndex(int index)
{
    if (m_gridLayout->placeholderIndex() == index) {
        return;
    }

    m_gridLayout->setPlaceholderIndex(index);
    // 只有进行中的拖拽才对外通知：开始/结束/取消都由各自的信号表达，
    // 这里回读钳位后的值，保证参数与布局实际状态一致。
    if (m_dragState == DragState::Dragging) {
        emit dragPlaceholderChanged(m_gridLayout->placeholderIndex());
    }
}

QWidget *DragGridWidget::dragHandleForCard(QWidget *card) const
{
    if (m_dragHandleProvider) {
        // 解析器返回 nullptr 表示该卡片整张可拖拽。此时不回落到全局手柄：
        // 否则"这张卡片没有手柄"的语义会被历史 setDragHandle() 调用改写。
        return card ? m_dragHandleProvider(card) : nullptr;
    }
    return m_dragHandle.data();
}

bool DragGridWidget::isUnderDragHandle(QWidget *widget, const QWidget *handle) const
{
    if (!handle || !widget) {
        return false;
    }

    for (const QWidget *w = widget; w; w = w->parentWidget()) {
        if (w == handle) {
            return true;
        }
    }
    return false;
}

void DragGridWidget::movePlaceholderByKey(int key)
{
    const int columns = m_gridLayout->effectiveColumnCount();
    if (columns <= 0) {
        return;
    }

    const int itemCount = count();
    if (itemCount <= 1) {
        return;
    }

    int current = m_gridLayout->placeholderIndex();
    if (current < 0) {
        current = 0;
    }

    int next = current;
    switch (key) {
    case Qt::Key_Left:
        next = current - 1;
        break;
    case Qt::Key_Right:
        next = current + 1;
        break;
    case Qt::Key_Up:
        next = current - columns;
        break;
    case Qt::Key_Down:
        next = current + columns;
        break;
    }

    next = qBound(0, next, itemCount - 1);
    if (next != current) {
        applyPlaceholderIndex(next);
        m_gridLayout->activate();
        updatePlaceholder();
        // 键盘拖拽没有鼠标移动事件驱动镜像：把它对齐到占位符中心，否则镜像会
        // 僵在原格不动，看起来像卡片根本没被拾取。鼠标拖拽的镜像由
        // updateDragFeedback() 跟随光标，两条路径各有一个驱动源。
        // 占位索引必须重新读取：dragPlaceholderChanged 的槽函数可能增删卡片，
        // 布局会把占位索引换算到新槽位，按本次算出的 next 定位会让镜像与
        // 占位符错开一格。
        const QRect placeholderRect = m_gridLayout->placeholderRectAt(m_gridLayout->placeholderIndex());
        if (placeholderRect.isValid()) {
            updateDragGhostPosition(placeholderRect.center());
        }
        ensurePlaceholderVisible();
    }
}

void DragGridWidget::cleanupDragUi()
{
    // 先回到 Idle 再归还抓取：归还抓取可能触发同步事件，处理器若读到仍在
    // Dragging 会重入 cancelDrag。
    resetToIdle();
    m_draggedWidget = nullptr;
    m_dragPointOffset = QPoint();
    m_dragGhostCursorOffset = QPoint();
    m_lastDragFeedbackPos = QPoint();

    m_scrollTimer->stop();
    m_dragScrollArea = nullptr;
    // 布局层的忽略标记与占位索引一并复位：只隐藏占位符控件会留下占位槽与被忽略项，
    // 启动尾段回滚等不经 resetDragStateForCancel 的路径也靠这里兜底。
    m_gridLayout->setIgnoredWidget(nullptr);
    m_gridLayout->setPlaceholderIndex(-1);
    clearDragGhost();
    m_placeholderWidget->hide();
    m_placeholderPulseAnimation->stop();
    auto *opacityEffect = qobject_cast<QGraphicsOpacityEffect *>(m_placeholderWidget->graphicsEffect());
    if (opacityEffect) {
        opacityEffect->setOpacity(m_placeholderOpacity);
    }

    if (mouseGrabber() == this) {
        releaseMouse();
    }
    if (keyboardGrabber() == this) {
        releaseKeyboard();
    }
}

bool DragGridWidget::resetDragStateForCancel(bool restoreWidget)
{
    if (m_dragState != DragState::Dragging || !m_draggedWidget) {
        return false;
    }

    // 拖拽期间布局顺序从未改动（只移动占位槽），取消时无需回移。
    // 也不能按拖拽起始索引 moveItem：期间外部增删卡片会让该索引失效，
    // 反而把卡片挪到错误位置。
    m_gridLayout->setIgnoredWidget(nullptr);
    m_gridLayout->setPlaceholderIndex(-1);

    // 内部清理（cleanup/show/setFocus/activate）期间不允许重入开启新拖拽，
    // 否则新 dragStarted 会排在 dragCanceled 之前。dragCanceled 在本函数返回后发出。
    m_dragTeardownActive = true;

    // cleanupDragUi() 会同步隐藏占位符并派发事件，处理器可能在期间销毁被拖
    // 卡片；用 QPointer 跨越清理过程，销毁后不再 show()/setFocus()。
    QPointer<QWidget> draggedWidget = m_draggedWidget;

    cleanupDragUi();

    if (draggedWidget && restoreWidget) {
        draggedWidget->show();
        draggedWidget->setFocus();
    }

    // show() 可能同步激活布局并清掉 dirty，这里再推一次，保证占位槽被回收。
    m_gridLayout->invalidate();
    m_gridLayout->activate();
    m_dragTeardownActive = false;
    return true;
}

void DragGridWidget::cancelDrag()
{
    if (!resetDragStateForCancel()) {
        return;
    }

    // 在状态与几何都回到空闲之后再通知，槽函数里读到的顺序、可见性都已确定。
    emit dragCanceled();
}

void DragGridWidget::scheduleDragCanceled()
{
    if (m_dragCancelPending) {
        return;
    }

    // 以 this 为上下文排队：对象先于事件销毁时该调用自动取消。widgetRemoved
    // 可能正处于 QLayout::addChildWidget() 内部，同步发信号时槽函数若销毁
    // 卡片，Qt 返回后会继续访问已释放对象；状态已在调用方同步收尾，这里只
    // 把对外通知移出转移栈。
    m_dragCancelPending = true;
    QMetaObject::invokeMethod(this, [this]() {
        flushPendingDragCanceled();
    }, Qt::QueuedConnection);
}

void DragGridWidget::flushPendingDragCanceled()
{
    if (!m_dragCancelPending) {
        return;
    }

    m_dragCancelPending = false;
    emit dragCanceled();
}

bool DragGridWidget::reorderForPlaceholder()
{
    if (!m_draggedWidget) {
        return false;
    }

    return m_gridLayout->moveItem(indexOfWidget(m_draggedWidget), m_gridLayout->placeholderIndex());
}

bool DragGridWidget::finishDrag()
{
    if (m_dragState != DragState::Dragging) {
        cleanupDragUi();
        return false;
    }

    // 顺序信号的槽函数可能销毁被拖卡片（例如落库后清理旧控件），之后还要发
    // dragFinished：全程用 QPointer 观察，销毁后按 nullptr 通知，绝不交出裸指针。
    QPointer<QWidget> draggedWidget = m_draggedWidget;

    // 收尾信号发出前不允许重入拾取插进新拖拽，保证 dragFinished 槽入口 isDragging() 为 false。
    m_dragTeardownActive = true;

    // 对外报告的索引以 widgets() 的控件序为准；布局序可能含非 widget 项，
    // 直接暴露会让调用方与 orderUpdated() 给出的顺序对不上。
    const int movedFrom = widgets().indexOf(draggedWidget.data());
    reorderForPlaceholder();
    const int movedTo = widgets().indexOf(draggedWidget.data());

    // "顺序是否真的变了"必须按 widgets() 索引判定，不能用 moveItem() 的返回值：
    // 布局里存在 spacer 等非 widget 项时，卡片可能只在 spacer 前后移动，控件
    // 顺序根本没变，此时发出 itemMoved(from, from) 与 orderChanged 会违反
    // "仅当最终顺序变化时才发信号"的公开契约，业务层会收到无意义的保存通知。
    const bool hasOrderChanged = movedFrom >= 0 && movedTo >= 0 && movedFrom != movedTo;

    m_gridLayout->setIgnoredWidget(nullptr);
    m_gridLayout->setPlaceholderIndex(-1);

    // 只记录幽灵位置作为落位动画的起点；终点交给布局计算。
    // 此处不能用 layout 的 geometry 手工推算目标矩形：布局可能尚未刷新，
    // 算出的矩形与 activate() 的真实结果不一致，落位会先跳到错误尺寸再纠正。
    QRect ghostRect;
    if (m_dragGhostWidget) {
        ghostRect = m_dragGhostWidget->geometry();
    }

    cleanupDragUi();

    if (draggedWidget) {
        // show() 会同步激活布局，必须在它之后再写入起点，否则起点会被覆盖。
        draggedWidget->show();
    }
    if (draggedWidget && hasOrderChanged && ghostRect.isValid() && m_animationDuration > 0) {
        draggedWidget->setGeometry(ghostRect);
    }
    if (draggedWidget) {
        draggedWidget->setFocus();
    }

    if (hasOrderChanged) {
        emit itemMoved(movedFrom, movedTo);
        emit orderUpdated(widgets());
        emit orderChanged();
    }

    m_dragTeardownActive = false;

    // dragFinished 一律发出（含落点未变的情形），且排在顺序信号之后：
    // 业务层先在 itemMoved/orderUpdated 里存新顺序，再在本信号里收尾 UI。
    // 顺序信号的槽若销毁了卡片，QPointer 已置空，这里收到的是 nullptr。
    emit dragFinished(draggedWidget.data(), movedFrom, movedTo);
    return true;
}

void DragGridWidget::updatePlaceholder()
{
    const int index = m_gridLayout->placeholderIndex();
    if (index < 0 || count() == 0) {
        m_placeholderWidget->hide();
        return;
    }

    const QRect placeholderRect = m_gridLayout->placeholderRectAt(index);
    if (!placeholderRect.isValid()) {
        m_placeholderWidget->hide();
        return;
    }

    m_placeholderWidget->setGeometry(placeholderRect);
    m_placeholderWidget->show();
    m_placeholderWidget->lower();
}

void DragGridWidget::refreshPlaceholderAfterLayoutChange(bool scrollToPlaceholder)
{
    if (m_dragState != DragState::Dragging) {
        return;
    }

    m_gridLayout->activate();
    updatePlaceholder();

    // 键盘拖拽没有鼠标移动事件驱动镜像：布局参数或顺序变化后镜像必须跟着
    // 占位符走，否则会停在旧坐标，直到下一次方向键。鼠标拖拽的镜像跟随
    // 光标，由 updateDragFeedback() 驱动，这里不能抢先移动。
    if (mouseGrabber() != this && keyboardGrabber() == this) {
        const QRect placeholderRect = m_gridLayout->placeholderRectAt(m_gridLayout->placeholderIndex());
        if (placeholderRect.isValid()) {
            updateDragGhostPosition(placeholderRect.center());
        }
    }

    // 被动布局变化（LayoutRequest）不得滚动视口：那等于替用户把内容拖到
    // 占位符处，键盘拖拽刚开始就会把滚动位置从当前位置拽回卡片所在行。
    if (scrollToPlaceholder) {
        ensurePlaceholderVisible();
    }
}

void DragGridWidget::createDragGhost(QWidget *source)
{
    clearDragGhost();
    QPointer<QWidget> sourceGuard = source;
    if (!sourceGuard) {
        return;
    }

    // grab() 返回的是 DPR-aware 位图：像素尺寸 = 逻辑尺寸 * devicePixelRatio。
    // scaled() 按设备像素处理，所以先归一到 DPR 1.0 再缩放，最后按原 DPR 交还，
    // 否则 150%/200% 缩放下镜像的逻辑尺寸会被缩小一半、锚点也随之偏移。
    // grab() 同步派发绘制事件、new QLabel/子事件也会触发过滤器和观察者：
    // 处理期间源卡片或镜像可能被销毁，跨这些调用必须持 QPointer 复核。
    QPixmap sourcePixmap = sourceGuard->grab();
    if (!sourceGuard) {
        return;
    }
    const qreal sourceDpr = sourcePixmap.devicePixelRatio() > 0.0
            ? sourcePixmap.devicePixelRatio() : 1.0;
    sourcePixmap.setDevicePixelRatio(1.0);

    const QSize scaledPixels(qMax(1, qRound(sourcePixmap.width() * m_ghostScale)),
                             qMax(1, qRound(sourcePixmap.height() * m_ghostScale)));
    const QPixmap scaledPixmap = sourcePixmap.scaled(scaledPixels,
                                                     Qt::KeepAspectRatio,
                                                     Qt::SmoothTransformation);

    // 生成半透明镜像（子控件用 QPainter 控制 alpha，比 setWindowOpacity 更可靠）。
    QPixmap ghostPixmap(scaledPixmap.size());
    ghostPixmap.fill(Qt::transparent);
    {
        QPainter painter(&ghostPixmap);
        painter.setOpacity(0.85);
        painter.drawPixmap(0, 0, scaledPixmap);
    }
    // 物理像素不变，逻辑尺寸回到 source * ghostScale。
    ghostPixmap.setDevicePixelRatio(sourceDpr);

    auto *ghost = new QLabel(this);
    m_dragGhostWidget = ghost;
    QPointer<QWidget> ghostGuard = ghost;
    ghost->setObjectName("GridDragGhost");
    ghost->setPixmap(ghostPixmap);
    ghost->resize(qRound(ghostPixmap.width() / sourceDpr),
                  qRound(ghostPixmap.height() / sourceDpr));
    ghost->setAttribute(Qt::WA_TransparentForMouseEvents);

    auto *shadowEffect = new QGraphicsDropShadowEffect(ghost);
    shadowEffect->setBlurRadius(20);
    shadowEffect->setColor(QColor(0, 0, 0, 120));
    shadowEffect->setOffset(4, 4);
    ghost->setGraphicsEffect(shadowEffect);

    if (!sourceGuard || !ghostGuard) {
        clearDragGhost();
        return;
    }

    const QPoint centerOffset((ghost->width() - sourceGuard->width()) / 2,
                              (ghost->height() - sourceGuard->height()) / 2);
    m_dragGhostCursorOffset = m_dragPointOffset + centerOffset;

    // 创建和移动使用同一个鼠标锚点，避免非中心按下时镜像突然偏移。
    ghost->move(sourceGuard->pos() - centerOffset);
    ghost->raise();
    ghost->show();
    // show() 的同步处理器若绕开 cleanupDragUi 直接删掉镜像，把成员同步回 nullptr，
    // 让紧随其后的 startDragOperation 复核能拦下这次启动（不新增 QPointer 成员以免改变类大小）。
    if (!ghostGuard) {
        m_dragGhostWidget = nullptr;
    }
}

void DragGridWidget::updateDragGhostPosition(const QPoint &cursorPos)
{
    if (!m_dragGhostWidget) {
        return;
    }

    m_dragGhostWidget->move(cursorPos - m_dragGhostCursorOffset);
}

void DragGridWidget::updateDragFeedback(const QPoint &cursorPos)
{
    m_lastDragFeedbackPos = cursorPos;
    updateDragGhostPosition(cursorPos);

    const int placeholderIndex = m_gridLayout->targetIndexAt(cursorPos);
    if (placeholderIndex >= 0 && placeholderIndex != m_gridLayout->placeholderIndex()) {
        applyPlaceholderIndex(placeholderIndex);
        m_gridLayout->activate();
        updatePlaceholder();
    }
}

void DragGridWidget::clearDragGhost()
{
    QPointer<QWidget> ghost = m_dragGhostWidget;
    m_dragGhostWidget = nullptr;
    if (ghost) {
        ghost->hide();
    }
    if (ghost) {
        ghost->deleteLater();
    }
}

void DragGridWidget::updateEmptyState()
{
    // 空状态判断基于"是否有受管控件"，而不是布局项数：调用方通过 layout()->addItem()
    // 加入的 spacer 会让 count() 大于 0，但网格里一张卡片也没有。
    const bool show = widgets().isEmpty() && m_emptyStateVisible;
    m_emptyStateLabel->setVisible(show);
    if (show) {
        m_emptyStateLabel->setGeometry(rect().adjusted(20, 20, -20, -20));
    }
}

void DragGridWidget::ensurePlaceholderVisible()
{
    if (!m_dragScrollArea) {
        return;
    }

    const int index = m_gridLayout->placeholderIndex();
    if (index < 0) {
        return;
    }

    const QRect rect = m_gridLayout->placeholderRectAt(index);
    if (!rect.isValid()) {
        return;
    }

    // rect 是网格局部坐标，而 ensureVisible() 的坐标相对滚动区的 widget()；
    // 网格位于滚动区内部容器布局时两者不重合，直接传会让键盘拖拽滚到偏位。
    // 映射必须走全局坐标中转：mapFrom/mapTo 要求对方在父链上，网格与内容容器
    // 或滚动区可能没有直接父子关系（setScrollArea 允许指定任意滚动区），
    // 方向传反时 Qt 5 会断言、release 构建下解引用空指针崩溃。
    QWidget *content = m_dragScrollArea->widget();
    if (!content) {
        return;
    }
    const QPoint center = content->mapFromGlobal(mapToGlobal(rect.center()));

    m_dragScrollArea->ensureVisible(center.x(), center.y(),
                                    rect.width() / 2 + 10, rect.height() / 2 + 10);
}

void DragGridWidget::autoScroll()
{
    // 内容滚动会改变网格在屏幕上的位置，缓存的网格坐标换算出的"鼠标位置"会随
    // 内容漂移；必须读取真实光标位置，鼠标静止在边缘时才能持续滚动。
    if (m_dragState != DragState::Dragging || !m_dragScrollArea || !m_dragScrollArea->viewport()
        || mouseGrabber() != this) {
        return;
    }

    const int maxSpeed = m_autoScrollMaxSpeed;
    if (maxSpeed <= 0) {
        // 速度为 0（或负值）时按"不自动滚动"处理，避免 edgeSpeed 的
        // qBound 上界小于下界导致速度退化为常量 1。
        return;
    }

    const QPoint mouseInViewport = m_dragScrollArea->viewport()->mapFromGlobal(QCursor::pos());

    auto *vBar = m_dragScrollArea->verticalScrollBar();
    auto *hBar = m_dragScrollArea->horizontalScrollBar();

    int dy = 0;
    int dx = 0;

    const int viewportHeight = m_dragScrollArea->viewport()->height();
    const int viewportWidth = m_dragScrollArea->viewport()->width();

    // 边缘区不得超过视口的一半：上下（或左右）边缘区重叠时，else-if 会让
    // 上半区/左半区永远获胜，光标在视口中部也可能持续滚动。先按半视口
    // 收窄，再按 qint64 求平方，避免 margin*margin 在 int 下溢出。
    const int margin = qMin(m_autoScrollMargin,
                            qMax(1, qMin(viewportWidth, viewportHeight) / 2));
    const qint64 marginSquared = qMax<qint64>(1, qint64(margin) * qint64(margin));

    // 越靠近边缘滚动越快，平方曲线能减少刚进入边缘区域时的突兀跳动；
    // 速度在 margin 处饱和于 maxSpeed，远离边缘不会无限加速，也避免乘法溢出。
    const auto edgeSpeed = [maxSpeed, marginSquared](qint64 distance) -> int {
        const qint64 speed = maxSpeed * distance * distance / marginSquared;
        return int(qBound<qint64>(qint64(1), speed, qint64(maxSpeed)));
    };

    if (mouseInViewport.y() < margin) {
        dy = -edgeSpeed(margin - mouseInViewport.y());
    } else if (mouseInViewport.y() > viewportHeight - margin) {
        dy = edgeSpeed(mouseInViewport.y() - (viewportHeight - margin));
    }

    if (mouseInViewport.x() < margin) {
        dx = -edgeSpeed(margin - mouseInViewport.x());
    } else if (mouseInViewport.x() > viewportWidth - margin) {
        dx = edgeSpeed(mouseInViewport.x() - (viewportWidth - margin));
    }

    bool contentScrolled = false;
    if (dy != 0) {
        const int before = vBar->value();
        vBar->setValue(qBound(vBar->minimum(), before + dy, vBar->maximum()));
        contentScrolled = contentScrolled || (vBar->value() != before);
    }
    if (dx != 0) {
        const int before = hBar->value();
        hBar->setValue(qBound(hBar->minimum(), before + dx, hBar->maximum()));
        contentScrolled = contentScrolled || (hBar->value() != before);
    }

    if (contentScrolled) {
        // 内容滚动后，同一个屏幕位置对应的容器坐标已经改变：镜像与占位符必须
        // 立即按真实光标重算，否则落点提示会随内容一起从光标处漂开。
        updateDragFeedback(mapFromGlobal(QCursor::pos()));
    }
}

} // namespace YJDragGrid
