#ifndef DRAGGRIDWIDGET_H
#define DRAGGRIDWIDGET_H

#include <QList>
#include <QPointer>
#include <QSize>
#include <QWidget>

#include <functional>

#include <YJDragGrid/YJDragGridGlobal.h>

class QEvent;
class QLabel;
class QKeyEvent;
class QMouseEvent;
class QPropertyAnimation;
class QResizeEvent;
class QScrollArea;
class QTimer;

namespace YJDragGrid {

class DragGridLayout;

class YJDRAGGRID_EXPORT DragGridWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int columnCount READ columnCount WRITE setColumnCount NOTIFY columnCountChanged)
    Q_PROPERTY(QSize minimumCellSize READ minimumCellSize WRITE setMinimumCellSize NOTIFY minimumCellSizeChanged)
    Q_PROPERTY(bool dragEnabled READ dragEnabled WRITE setDragEnabled NOTIFY dragEnabledChanged)
    Q_PROPERTY(int dragThreshold READ dragThreshold WRITE setDragThreshold NOTIFY dragThresholdChanged)
    Q_PROPERTY(qreal ghostScale READ ghostScale WRITE setGhostScale NOTIFY ghostScaleChanged)
    Q_PROPERTY(int scrollTimerInterval READ scrollTimerInterval WRITE setScrollTimerInterval NOTIFY scrollTimerIntervalChanged)
    Q_PROPERTY(int animationDuration READ animationDuration WRITE setAnimationDuration NOTIFY animationDurationChanged)
    Q_PROPERTY(int autoScrollMargin READ autoScrollMargin WRITE setAutoScrollMargin NOTIFY autoScrollMarginChanged)
    Q_PROPERTY(int autoScrollMaxSpeed READ autoScrollMaxSpeed WRITE setAutoScrollMaxSpeed NOTIFY autoScrollMaxSpeedChanged)
    Q_PROPERTY(qreal placeholderOpacity READ placeholderOpacity WRITE setPlaceholderOpacity NOTIFY placeholderOpacityChanged)
    Q_PROPERTY(int placeholderPulseDuration READ placeholderPulseDuration WRITE setPlaceholderPulseDuration NOTIFY placeholderPulseDurationChanged)
    Q_PROPERTY(bool equalCellSizeEnabled READ equalCellSizeEnabled WRITE setEqualCellSizeEnabled NOTIFY equalCellSizeEnabledChanged)
    Q_PROPERTY(bool fillIncompleteRowEnabled READ fillIncompleteRowEnabled WRITE setFillIncompleteRowEnabled NOTIFY fillIncompleteRowEnabledChanged)
    Q_PROPERTY(QString emptyText READ emptyText WRITE setEmptyText NOTIFY emptyTextChanged)
    Q_PROPERTY(bool emptyStateVisible READ emptyStateVisible WRITE setEmptyStateVisible NOTIFY emptyStateVisibleChanged)

public:
    // 每卡片拖拽手柄解析器：入参为一张已加入网格的卡片，返回它的拖拽区域。
    // 返回 nullptr 表示该卡片整张可拖拽；设置了解析器后 setDragHandle() 不再生效。
    using DragHandleProvider = std::function<QWidget *(QWidget *card)>;

    // 创建拖拽网格容器。构造参数只有 parent：Qt Designer 提升控件生成的代码是
    // new Xxx(parentWidget)，与代码构造共用一个签名。
    explicit DragGridWidget(QWidget *parent = nullptr);
    ~DragGridWidget() override;

    // 返回当前生效的滚动区域：显式设置过就是该值，否则是父级链上最近的
    // QScrollArea；都没有时返回 nullptr（拖拽正常，只是没有边缘自动滚动）。
    QScrollArea *scrollArea() const;
    // 显式指定边缘自动滚动所用的滚动区域。传 nullptr 表示主动关闭自动滚动，
    // 此后再也不从父级链解析。拖拽进行中调用会立即生效。
    void setScrollArea(QScrollArea *scrollArea);

    // 添加控件并纳入网格布局管理；控件会被显示（此前被显式隐藏的也会恢复可见）。
    void addWidget(QWidget *widget);
    // 按 widgets() 顺序在指定位置插入控件；越界索引会被限制到有效范围。控件会被显示。
    void insertWidget(int index, QWidget *widget);
    // 从网格移除控件，不销毁对象；控件会被隐藏并解除父子关系，之后由调用方管理。
    void removeWidget(QWidget *widget);
    // 从网格移除控件并延迟销毁。
    void deleteWidget(QWidget *widget);
    // 按 widgets() 顺序的索引取出控件，不销毁对象；返回的控件已被隐藏且没有父对象。
    QWidget *takeWidget(int index);
    // 清空并销毁所有控件。
    void clear();

    // 返回当前布局列数。
    int columnCount() const;
    // 设置布局列数，非法值会被限制为至少 1 列。
    void setColumnCount(int columnCount);
    // 返回布局项数量，含 spacer 等非 widget 项；控件顺序请用 widgets()。
    int count() const;
    // 返回受管控件的数量（不含 spacer 等非 widget 项），等于 widgets().size()。
    // 用 count() 当卡片总数会在布局里存在 spacer 时偏大。
    int widgetCount() const;
    // 按当前顺序返回所有子控件。
    QList<QWidget *> widgets() const;
    // 按 widgets() 顺序返回指定位置的控件，越界返回 nullptr。
    QWidget *widgetAt(int index) const;
    // 返回控件在 widgets() 顺序中的索引，未找到返回 -1。
    int indexOf(const QWidget *widget) const;
    // 按 widgets() 顺序把控件从 from 移到 to（移动后的最终位置）；from 或 to
    // 越界、位置未变化时返回 false 且不改动任何状态。成功移动前会先取消当前拖拽，
    // 取消后按原卡片身份重新定位：dragCanceled() 槽函数增删或重排卡片导致原卡片
    // 或目标卡片已不在网格时返回 false；槽函数里开始新一轮拖拽时同样返回 false，
    // 并保留这轮新拖拽不改动。成功时与拖拽重排一样发出 itemMoved /
    // orderUpdated / orderChanged。
    bool moveWidget(int from, int to);

    // 返回单元格最小尺寸。
    QSize minimumCellSize() const;
    // 设置单元格最小尺寸，避免控件被压缩到不可用大小。
    void setMinimumCellSize(const QSize &size);

    // 启用或禁用拖拽；禁用时会取消正在进行的拖拽。
    void setDragEnabled(bool enable);
    // 返回是否允许拖拽重排。
    bool dragEnabled() const;
    // 返回当前是否处于拖拽中（鼠标或键盘拖拽）。业务层在拖拽期间需要禁用
    // 自己的删除/保存等动作时，用本函数判断，不必自己维护影子状态。
    // 在 dragStarted 槽内已经返回 true；进入 dragFinished / dragCanceled 槽时返回 false。
    bool isDragging() const;

    // 返回触发拖拽所需的鼠标移动阈值。
    int dragThreshold() const;
    // 设置拖拽触发阈值，负数会按 0 处理。
    void setDragThreshold(int threshold);

    // 返回拖拽镜像缩放比例。
    qreal ghostScale() const;
    // 设置拖拽镜像缩放比例，取值范围 1.0 到 3.0。
    void setGhostScale(qreal scale);

    // 返回当前拖拽手柄控件。
    QWidget *dragHandle() const;
    // 设置鼠标拖拽手柄；仅手柄自身或其子控件可启动鼠标拖拽（键盘 Space 拾取不受手柄限制）。
    // 手柄必须位于某个已加入网格的卡片子树内，否则鼠标拖拽永远不会启动。
    void setDragHandle(QWidget *handle);
    // 设置每卡片手柄解析器；传入空 std::function 取消解析器并回落到 setDragHandle()。
    void setDragHandleProvider(DragHandleProvider provider);
    // 返回当前每卡片手柄解析器，未设置时为空。
    DragHandleProvider dragHandleProvider() const;

    // 返回自动滚动定时器间隔。
    int scrollTimerInterval() const;
    // 设置自动滚动定时器间隔，单位毫秒。
    void setScrollTimerInterval(int ms);

    // 返回拖拽落位和布局过渡动画时长。
    int animationDuration() const;
    // 设置拖拽落位和布局过渡动画时长，单位毫秒。
    void setAnimationDuration(int ms);

    // 返回触发自动滚动的视口边缘距离。
    int autoScrollMargin() const;
    // 设置触发自动滚动的视口边缘距离，超过视口较小边一半时按一半处理。
    void setAutoScrollMargin(int margin);

    // 返回自动滚动最大步进速度。
    int autoScrollMaxSpeed() const;
    // 设置自动滚动最大步进速度，单位像素。
    void setAutoScrollMaxSpeed(int speed);

    // 返回拖拽占位符透明度。
    qreal placeholderOpacity() const;
    // 设置拖拽占位符透明度，取值会限制在 0.0 到 1.0。
    void setPlaceholderOpacity(qreal opacity);

    // 返回占位符脉冲动画周期。
    int placeholderPulseDuration() const;
    // 设置占位符脉冲动画周期，单位毫秒；0 表示关闭脉冲。
    void setPlaceholderPulseDuration(int ms);

    // 设置是否让所有单元格使用统一宽度。
    void setEqualCellSizeEnabled(bool enable);
    // 返回是否启用统一单元格宽度。
    bool equalCellSizeEnabled() const;
    // 设置不完整行是否按剩余项目数填满整行。
    void setFillIncompleteRowEnabled(bool enable);
    // 返回是否启用不完整行填满整行。
    bool fillIncompleteRowEnabled() const;

    // 返回空状态提示文本。
    QString emptyText() const;
    // 设置网格为空时显示的提示文本。
    void setEmptyText(const QString &text);

    // 返回空状态提示是否可见。
    bool emptyStateVisible() const;
    // 设置网格为空时是否显示提示。
    void setEmptyStateVisible(bool visible);

signals:
    // 配置属性变化通知。每个 Q_PROPERTY 都配有对应的 NOTIFY 信号，参数是
    // 钳位之后实际生效的取值；重复设置同一个值不会发出。重入嵌套修改时，
    // 外层不会重复补发内层已经恢复并通知过的值。
    void columnCountChanged(int columnCount);
    void minimumCellSizeChanged(const QSize &size);
    void dragEnabledChanged(bool enabled);
    void dragThresholdChanged(int threshold);
    void ghostScaleChanged(qreal scale);
    void scrollTimerIntervalChanged(int ms);
    void animationDurationChanged(int ms);
    void autoScrollMarginChanged(int margin);
    void autoScrollMaxSpeedChanged(int speed);
    void placeholderOpacityChanged(qreal opacity);
    void placeholderPulseDurationChanged(int ms);
    void equalCellSizeEnabledChanged(bool enabled);
    void fillIncompleteRowEnabledChanged(bool enabled);
    void emptyTextChanged(const QString &text);
    void emptyStateVisibleChanged(bool visible);

    // 用户通过拖拽改变控件顺序后发出。
    void orderChanged();
    // 用户拖拽导致单个控件位置变化后发出。
    void itemMoved(int from, int to);
    // 用户拖拽改变顺序后发出当前完整顺序。
    void orderUpdated(const QList<QWidget *> &widgets);

    // 拖拽开始：卡片已隐藏、占位符已就位、键盘已抓取（鼠标拖拽时鼠标也已抓取）。
    // 状态机此刻已是 Dragging，槽函数里可以安全调用 setDragEnabled(false)。
    void dragStarted(QWidget *widget);
    // 拖拽进行中落点变化，参数为新的占位索引。只由拖拽反馈（鼠标悬停、方向键）
    // 触发；外部增删导致布局自动调整占位索引时不会发出。结束与取消不单独发 -1，
    // 用 dragFinished / dragCanceled 收尾即可。
    void dragPlaceholderChanged(int index);
    // 拖拽被取消：常见触发包括 Escape、setDragEnabled(false)、通过 removeWidget()/
    // deleteWidget()/takeWidget()/clear() 移除被拖拽卡片、拖拽中隐藏网格、键盘拖拽中
    // 按下鼠标左键。取消不改变顺序。布局摘除路径（宿主 takeAt() / 跨网格转移）先同步
    // 收尾，本信号在转移调用返回后发出，槽函数可以安全销毁卡片。直接经布局 takeAt()
    // 摘除且卡片仍是本网格子控件时，恢复显示也排到事件循环下一轮执行，且不再主动
    // setFocus()；此时卡片已不在布局中，调用方需自行接管其位置，避免与补位卡片重叠。
    // 进入本信号槽时 isDragging() 为 false；槽内允许再次拾取新拖拽（新拖拽的 dragStarted
    // 在本信号开始发出之后才发出）。拖拽内部清理（恢复显示/焦点/布局）期间与顺序信号
    // 槽内的重入拾取不会启动新拖拽，请在收尾信号返回后再拾取。
    // 被拖拽卡片被外部直接 delete 或网格容器自身析构时不发本信号。
    void dragCanceled();
    // 拖拽落位完成，参数为被拖拽卡片与它在 widgets() 顺序中的前后索引。
    // 顺序信号（itemMoved / orderUpdated / orderChanged）先于本信号发出，
    // 且顺序未变时同样发出本信号。顺序信号的槽函数若销毁了被拖卡片，
    // widget 参数为 nullptr——此后不得再访问该卡片。
    void dragFinished(QWidget *widget, int from, int to);

protected:
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    // 拦截受管控件内部的按键，避免 Space 被卡片内按钮抢走。
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void slot_scrollTimer_timeOut();

private:
    enum class DragState { Idle, Pressed, Dragging };

    int indexOfWidget(const QWidget *widget) const;
    bool reorderForPlaceholder();
    // 从网格摘除控件：卸载事件过滤器、断开 destroyed 回调、隐藏并清除父子关系。
    void detachWidget(QWidget *widget);
    // 在受管控件及其后代上安装/卸载拖拽按键过滤器。
    void installDragKeyFilters(QWidget *root);
    void removeDragKeyFilters(QWidget *root);
    // 同步拖拽镜像与占位符到指定光标位置（容器本地坐标）。
    void updateDragFeedback(const QPoint &cursorPos);
    // 控件被外部直接销毁时的清理入口，不触碰垂死的控件对象。
    void handleWidgetDestroyed(QObject *obj);
    // 布局新增控件时的统一接线：destroyed 回调、按键过滤器、显示与空状态。
    void handleLayoutWidgetAdded(QWidget *widget);
    // 布局摘除控件时的统一收尾：卸载按键过滤器与回调，清理按下/拖拽状态
    // 并刷新空状态；覆盖宿主直接 takeAt() 与跨网格转移等所有摘除路径。
    void handleLayoutWidgetRemoved(QWidget *widget);
    // 启动拖拽；控件不在网格中时返回 false 且不改变拖拽状态。
    // mouseDrag 为 true 表示鼠标拖拽：抓取鼠标并启用边缘自动滚动；
    // 为 false 表示键盘拖拽。两条路径都会抓取键盘，保证拖拽期间按键投递到网格。
    bool startDragOperation(QWidget *widget, const QPoint &offset, bool mouseDrag = true);
    bool finishDrag();
    void cancelDrag();
    // 取消拖拽的内部收尾（状态、占位符、镜像与抓取），不发 dragCanceled。
    // widgetRemoved 路径要在对外通知前先把状态清干净，且通知必须离开
    // Qt 的转移调用栈，因此拆成两步。
    // restoreWidget 为 false 时不重显/不抢焦点：摘除路径发生在 Qt 的
    // addChildWidget() 内部，卡片可能正在改父，可见性与焦点归新宿主决定。
    bool resetDragStateForCancel(bool restoreWidget = true);
    // 把 dragCanceled 排到当前调用栈之后发出；重复调度只发一次。
    void scheduleDragCanceled();
    // 立即补发排队中的 dragCanceled（新拖拽开始前调用，保证信号顺序）。
    void flushPendingDragCanceled();
    void cleanupDragUi();
    void updatePlaceholder();
    // 拖拽中布局参数或顺序变化后重算占位符几何，并把键盘拖拽的镜像对齐到
    // 新占位符中心，避免落点提示与镜像停在旧矩形。scrollToPlaceholder 为 false
    // 时不滚动视口：被动布局变化（LayoutRequest）不得抢走用户的滚动位置。
    void refreshPlaceholderAfterLayoutChange(bool scrollToPlaceholder = true);
    void autoScroll();
    void ensurePlaceholderVisible();

    void startKeyboardDrag();
    void movePlaceholderByKey(int key);

    // 返回该卡片当前生效的拖拽手柄：解析器优先，其次全局手柄；都没有时返回 nullptr
    // （表示整张卡片可拖拽）。
    QWidget *dragHandleForCard(QWidget *card) const;
    // 返回拖拽期间应使用的滚动区域：显式设置的优先，否则按父级链解析。
    QScrollArea *effectiveScrollArea() const;
    // 判断控件是否位于指定手柄的子树内。
    bool isUnderDragHandle(QWidget *widget, const QWidget *handle) const;
    // 置位 Dragging 并发 dragStarted：先改状态，槽函数里看到的才是完整拖拽态。
    void enterDraggingState(QWidget *widget);
    // 把状态机收敛回空闲并清掉按下目标：所有复位路径共用，避免某条分支
    // 只改 m_dragState 而把 Pressed 残留到下一次事件。
    void resetToIdle();
    // 设置占位索引，拖拽进行中变化时发 dragPlaceholderChanged。
    void applyPlaceholderIndex(int index);

    void createDragGhost(QWidget *source);
    void updateDragGhostPosition(const QPoint &cursorPos);
    void clearDragGhost();

    void updateEmptyState();

private:
    DragGridLayout *m_gridLayout = nullptr;
    QWidget *m_placeholderWidget = nullptr;
    QTimer *m_scrollTimer = nullptr;

    // 「显式设置的滚动区域」与「是否设置过」必须分开存：setScrollArea(nullptr)
    // 是主动关闭自动滚动，和从未设置过（要按父级链解析）是两件事。
    QPointer<QScrollArea> m_explicitScrollArea;
    bool m_scrollAreaExplicit = false;
    // 拖拽开始时固化的生效滚动区域。一次拖拽内不再重新解析，避免拖拽期间
    // reparent 让自动滚动的目标在两次定时器回调之间跳变。
    QPointer<QScrollArea> m_dragScrollArea;

    DragState m_dragState = DragState::Idle;
    // 按下目标与拖拽目标都可能被业务层在按下/拖拽期间移出网格甚至销毁。
    // 拖拽目标有 destroyed 回调兜底，按下目标不能依赖调用方遵守约定，
    // 因此同样用 QPointer 持有，避免留下悬垂指针。
    QPointer<QWidget> m_pressWidget;
    QWidget *m_draggedWidget = nullptr;
    QPoint m_pressPos;
    QPoint m_pressOffset;
    QPoint m_dragPointOffset;
    QPoint m_dragGhostCursorOffset;
    // 最近一次鼠标拖拽反馈使用的容器坐标。释放坐标与它相同就不再重算落点：
    // 拖拽期间外部增删卡片会让占位索引随布局调整，按坐标重算会把"保持的
    // 槽位"改成坐标下的新槽位。
    QPoint m_lastDragFeedbackPos;

    QWidget *m_dragGhostWidget = nullptr;
    QLabel  *m_emptyStateLabel = nullptr;
    QPropertyAnimation *m_placeholderPulseAnimation = nullptr;

    bool m_dragEnable = false;
    int m_dragThreshold = 6;
    qreal m_ghostScale = 1.05;
    QPointer<QWidget> m_dragHandle;
    // 每卡片手柄解析器；非空时优先于 m_dragHandle。
    DragHandleProvider m_dragHandleProvider;
    int m_scrollTimerInterval = 16;
    int m_animationDuration = 200;

    int m_autoScrollMargin = 40;
    int m_autoScrollMaxSpeed = 16;
    qreal m_placeholderOpacity = 0.5;
    int m_placeholderPulseDuration = 800;

    QString m_emptyText = QStringLiteral("No items.");
    bool m_emptyStateVisible = true;
    // widgetRemoved 发生在 Qt 的 QLayout::addChildWidget() 内部时，dragCanceled
    // 的槽函数若同步销毁卡片，Qt 返回后会继续访问已释放对象；该标记把通知
    // 排队到调用栈退出之后，并保证一次取消只发一次信号。
    bool m_dragCancelPending = false;
    // 取消/落位的内部清理与顺序信号阶段置位，阻止重入拾取把新 dragStarted 插到
    // dragCanceled / dragFinished 之前；终止信号本身发出前已复位。
    bool m_dragTeardownActive = false;
    // 析构标记。析构函数会先断开受管控件与定时器到本对象的连接；该标记是二次
    // 防护，覆盖将来新增的连接，避免回调进入成员已结束生命周期的对象。
    bool m_destructing = false;
};

} // namespace YJDragGrid

Q_DECLARE_METATYPE(QList<QWidget *>)

#endif // DRAGGRIDWIDGET_H
