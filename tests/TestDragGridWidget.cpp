#include <QTest>
#include <QAbstractAnimation>
#include <QApplication>
#include <QCursor>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QMetaProperty>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalSpy>
#include <QScrollArea>
#include <QSlider>
#include <QSpacerItem>
#include <QVBoxLayout>
#include <QWidget>
#include <QWidgetItem>
#include <QWindow>

#include <functional>

#include <YJDragGrid/DragGridLayout.h>
#include <YJDragGrid/DragGridWidget.h>

using YJDragGrid::DragGridWidget;

class TestDragGridWidget : public QObject
{
    Q_OBJECT

private slots:
    void metaProperties_areExposed();
    void dragEnabled_togglesState();
    void isDragging_tracksDragLifecycle();
    void setDragEnabled_trueDuringDrag_keepsDragAlive();
    void propertyNotifications_fireOnChange();
    void fillIncompleteRowEnabled_roundTrip();
    void placeholderProperties_roundTrip();
    void dragHandle_canBeSet();
    void emptyText_defaultAndCustom();
    void emptyStateVisible_togglesVisibility();
    void mouseDrag_reordersWidgets();
    void mouseDrag_fastReleaseLeftHalfKeepsOrder();
    void mouseDrag_steadyStateDropMatchesCursor();
    void keyboardDrag_emitsDetailedSignals();
    void keyboardDrag_reordersWidgets();
    void keyboardDrag_nestedContainer_scrollsToPlaceholder();
    void escapeDuringDrag_restoresOriginalOrder();
    void dragTakesKeyboardGrab_soEscapeReachesGrid();
    void keyboardDrag_ghostFollowsPlaceholder();
    void keyboardDrag_layoutChange_keepsGhostOnPlaceholder();
    void keyboardDrag_externalDeleteRecentersGhost();
    void deleteWidget_duringDrag_removesDraggedWidget();
    void setDragEnabled_falseDuringDrag_cancelsDrag();
    void zeroAnimationDuration_reordersDirectly();
    void mouseDrag_smallMoveKeepsGhostAnchored();
    void mouseDrag_releasePositionWinsOverLastMove();
    void mouseDrag_releaseAtOriginalIndexRestoresGeometry();
    void mouseDrag_reordersWithStretchedLastRow();
    void keyboardDrag_doesNotAutoScroll();
    void keyboardDrag_startDoesNotScrollViewport();
    void externalDelete_duringDrag_cleansUp();
    void externalDelete_whenIdle_showsEmptyState();
    void removeWidget_betweenPressAndMove_doesNotEnterDrag();
    void destroyPressedCard_spaceStartsKeyboardDrag();
    void destroyDuringDrag_doesNotCrash();
    void destructor_afterDirectLayoutTakeAt_doesNotCrash();
    void placeholderOpacity_updatesPulseKeyframes();
    void zeroPlaceholderPulseDuration_skipsPulseAnimation();
    void mouseDrag_ghostSizeHonorsScale();
    void mouseDrag_reorderUsesSingleGeometryAnimation();
    void spaceOnCardButton_startsDragInsteadOfClick();
    void placeholder_isVisibleWithoutStyleSheet();
    void clear_withSpacerItemCompletes();
    void clear_widgetRemovedSlotDeletesCard_doesNotCrash();
    void layout_isQObjectCastable();
    void takeWidget_skipsNonWidgetItems();
    void widgetCount_ignoresNonWidgetItems();
    void insertWidget_usesWidgetOrderWhenSpacersPresent();
    void removeWidget_usesWidgetOrderWhenSpacersPresent();
    void externalDelete_otherCardDuringDrag_keepsPlaceholderInRange();
    void resizeDuringDrag_refreshesPlaceholderGeometry();
    void externalDeleteBeforePlaceholder_keepsDropSlot();
    void escapeAfterExternalDelete_preservesOrder();
    void spaceInCardLineEdit_typesSpaceInsteadOfDragging();
    void spaceOnCardSlider_doesNotStartDrag();
    void layoutAddedWidget_usesManagedWiring();
    void layoutAddedWidget_viaDirectAddItem_reparentsAndWires();
    void layoutAddedWidget_destroyedDuringDrag_cleansUp();
    void layoutDirectTakeAt_cleansWiringAndEmptyState();
    void layoutDirectTakeAt_otherCardDuringDrag_ignoresKeys();
    void layoutDirectTakeAt_draggedCard_cancelsDrag();
    void crossGridTransfer_cancelsSourceDragAndWiresTarget();
    void crossGridTransfer_cancelSlotDeletesCard_doesNotCrash();
    void cancelDrag_placeholderHideSlotDeletesCard_doesNotCrash();
    void crossGridTransfer_thenReAddSameCard_keepsWiring();
    void hideDuringDrag_cancelsDrag();
    void hideAfterPress_doesNotStartDragOnMove();
    void dragStart_focusOutRemovesCard_abortsWithoutDragging();
    void dragStart_focusOutDisablesDrag_keepsCardVisible();
    void dragStart_hideEventRemovesCard_abortsSafely();
    void windowMousePress_onCardChild_startsDrag();
    void windowMousePress_onCardButton_doesNotStartDrag();
    void nestedGrid_keepsKeyHandlingOnInnerGrid();
    void keyFilters_removedWhenChildReparentedOutOfCard();
    void mousePressDuringKeyboardDrag_doesNotHideCard();
    void geometryAnimations_areReleasedAfterReorder();
    void spaceOnLateAddedCardButton_startsDrag();
    void dragHandle_restrictsDragToHandleSubtree();
    void clear_duringDrag_endsDragState();
    void mouseDrag_edgeAutoScrollMovesViewport();
    void emptyGrid_keepsHeightForEmptyState();
    void widgetAtAndIndexOf_trackWidgetOrder();
    void moveWidget_reordersAndEmits();
    void moveWidget_skipsNonWidgetItems();
    void moveWidget_duringDrag_cancelsDrag();
    void moveWidget_canceledSlotReorders_movesOriginalCards();
    void moveWidget_canceledSlotRemovesAnchor_returnsFalse();
    void dragSignals_reportFinishedDrag();
    void dragSignals_reportCanceledDrag();
    void dragFinished_reportsNullWhenReorderSlotDeletesCard();
    void dragHandleProvider_resolvesPerCard();
    void scrollArea_defaultsToNull();
    void scrollArea_resolvesFromParentChain();
    void setScrollArea_overridesParentChain();
    void dragStart_focusOutHidesGrid_abortsWithoutGrabbing();
    void setDragEnabled_falseDuringDrag_cancelSlotRetriesPickup_keepsStateClean();
    void layoutDirectTakeAt_draggedCard_defersVisibilityRestore();
    void keyboardDrag_placeholderSlotInsertsCard_keepsGhostAligned();
    void keyboardDrag_spacerRemoval_refreshesPlaceholder();
    void removeWidget_keepsBusinessDestroyedConnection();
    void moveWidget_canceledSlotRetriesPickup_preservesNewDrag();
    void clear_canceledSlotRetriesPickup_cleansNewDrag();
    void mousePress_onEmptyAreaAfterStalePress_clearsPressedState();
    void dragStart_hideEventRemovesEarlierCard_keepsPlaceholderSlot();
    void dragStart_hideEventStartsAnotherDrag_mouseMovePreservesIt();
    void keyboardDrag_pendingCancelSlotStartsNewDrag_preservesIt();
    void mousePress_cancelSlotDisablesDrag_doesNotArmPress();
    void setDragEnabled_reentrantRestoreInCancelSlot_emitsNotifyOnce();
    void setColumnCount_reentrantRestoreInResizeSlot_emitsOnceWithRestoredValue();
    void setMinimumCellSize_reentrantRestoreInResizeSlot_emitsOnceWithRestoredValue();
    void mousePress_emptyAreaDuringReentrantNewDrag_keepsNewDrag();
    void mousePress_otherCardDuringReentrantNewDrag_keepsNewDrag();
    void mouseDragStart_tailDisablesDrag_rollsBackWithoutDragging();
    void keyboardDragStart_tailDisablesDrag_rollsBackWithoutDragging();
    void mouseDragStart_tailDeletesDraggedCard_abortsWithoutDanglingTarget();
    void keyboardDragStart_tailDeletesDraggedCard_abortsAndEscapeSafe();
    void mouseDragStart_tailRemovesDraggedCard_doesNotEnterDraggingOrReshow();
    void mouseDragStart_tailLayoutTakeAtDraggedCard_doesNotEnterDragging();
    void dragStart_ghostCreationDeletesCard_abortsCleanly();
    void cancelDrag_internalRestoreStartsPickup_cancelsBeforeNextStart();
    void finishDrag_orderSlotStartsPickup_finishesBeforeNextStart();
    void isDragging_insideLifecycleSlots_matchesContract();
    void nestedGrid_innerDragEnabled_realMouseStartsInnerOnly();
    void nestedGrid_innerDragDisabled_realMouseStartsOuterCard();
};

namespace {

QWidget *createItem(const QString &name)
{
    auto *widget = new QWidget;
    widget->setObjectName(name);
    widget->setMinimumSize(100, 100);
    widget->resize(100, 100);
    widget->setFocusPolicy(Qt::StrongFocus);
    return widget;
}

void prepareGrid(DragGridWidget *grid, QWidget *first, QWidget *second, QWidget *third = nullptr)
{
    grid->setColumnCount(3);
    grid->setMinimumCellSize(QSize(100, 100));
    grid->setAnimationDuration(0);
    grid->resize(360, 140);
    grid->show();
    QVERIFY(QTest::qWaitForWindowExposed(grid));

    grid->addWidget(first);
    grid->addWidget(second);
    if (third) {
        grid->addWidget(third);
    }
    grid->layout()->activate();
    QCoreApplication::processEvents();
}

QStringList objectNames(const QList<QWidget *> &widgets)
{
    QStringList names;
    for (QWidget *widget : widgets) {
        names << widget->objectName();
    }
    return names;
}

// 显式构造携带按键状态的鼠标事件：Qt 5.15 的 QTest::mouseMove(QWidget *) 只移动
// 真实光标、不派发事件（offscreen 下等于空操作），拖拽因此根本无法开始。
// 事件必须发给网格本身：mousePressEvent 内部用 childAt() 反查命中的卡片，
// 这样才能覆盖 dragHandle 的命中判定。
void sendMouseToGrid(DragGridWidget *grid, QEvent::Type type, const QPoint &pos,
                     Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, pos, grid->mapToGlobal(pos), button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(grid, &event);
}

// 在目标控件收到指定事件时同步执行一次回调：模拟业务槽函数在拖拽启动的
// clearFocus()/hide() 同步派发过程中重入网格 API。
class OneShotEventHook : public QObject
{
public:
    explicit OneShotEventHook(QEvent::Type type) : m_type(type) {}

    std::function<void()> callback;

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == m_type && callback) {
            auto action = std::move(callback);
            callback = nullptr;
            action();
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QEvent::Type m_type;
};

void dragThroughPoints(DragGridWidget *grid, const QPoint &from,
                       const QList<QPoint> &waypoints, const QPoint &to)
{
    // 与 dragFromTo 相同的事件序列，但支持任意多个中间 move 事件：
    // 稳态落点行为（占位符已离位、被拖项原始索引 ≠ 当前占位索引）
    // 需要至少一次使占位符移动的 move 才能覆盖。
    grid->activateWindow();
    QCoreApplication::processEvents();

    sendMouseToGrid(grid, QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(grid, QEvent::MouseMove, from + QPoint(30, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    for (const QPoint &waypoint : waypoints) {
        sendMouseToGrid(grid, QEvent::MouseMove, waypoint, Qt::NoButton, Qt::LeftButton);
        QCoreApplication::processEvents();
    }
    sendMouseToGrid(grid, QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    sendMouseToGrid(grid, QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
}

void dragFromTo(DragGridWidget *grid, const QPoint &from, const QPoint &to)
{
    dragThroughPoints(grid, from, {}, to);
}

// 按下并移动到目标点，不释放：调用方可在拖拽中插入断言或外部变化。
void beginMouseDrag(DragGridWidget *grid, const QPoint &from, const QPoint &to)
{
    grid->activateWindow();
    QCoreApplication::processEvents();

    sendMouseToGrid(grid, QEvent::MouseButtonPress, from, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(grid, QEvent::MouseMove, from + QPoint(30, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    sendMouseToGrid(grid, QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
}

} // namespace

void TestDragGridWidget::metaProperties_areExposed()
{
    DragGridWidget grid;
    const QMetaObject *meta = grid.metaObject();

    QVERIFY(meta->indexOfProperty("columnCount") >= 0);
    QVERIFY(meta->indexOfProperty("dragEnabled") >= 0);
    QVERIFY(meta->indexOfProperty("animationDuration") >= 0);
    QVERIFY(meta->indexOfProperty("emptyText") >= 0);

    QVERIFY(grid.setProperty("columnCount", 2));
    QCOMPARE(grid.columnCount(), 2);
    QVERIFY(grid.setProperty("dragEnabled", true));
    QVERIFY(grid.dragEnabled());
}

void TestDragGridWidget::dragEnabled_togglesState()
{
    DragGridWidget grid;
    QVERIFY(!grid.dragEnabled());

    grid.setDragEnabled(true);
    QVERIFY(grid.dragEnabled());

    grid.setDragEnabled(false);
    QVERIFY(!grid.dragEnabled());
}

void TestDragGridWidget::isDragging_tracksDragLifecycle()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    // 空闲与 Pressed 阶段都不算拖拽：越过阈值进入 Dragging 才对外可见。
    QVERIFY(!grid.isDragging());

    const QPoint dropPos = second->geometry().center() + QPoint(60, 0);
    beginMouseDrag(&grid, first->geometry().center(), dropPos);
    QVERIFY(grid.isDragging());

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, dropPos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());

    // 取消路径同样要回到空闲，否则业务层会一直以为自己处在拖拽中。
    beginMouseDrag(&grid, second->geometry().center(), first->geometry().center() + QPoint(60, 0));
    QVERIFY(grid.isDragging());
    grid.setDragEnabled(false);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::setDragEnabled_trueDuringDrag_keepsDragAlive()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    const QPoint dropPos = second->geometry().center() + QPoint(60, 0);
    beginMouseDrag(&grid, first->geometry().center(), dropPos);
    QVERIFY(grid.isDragging());

    // 把 dragEnabled 设成当前值不应打断进行中的拖拽：旧实现会把状态机打回
    // Idle，却留下隐藏的卡片、占位符与镜像，之后的释放走不到落位。
    grid.setDragEnabled(true);
    QVERIFY(grid.isDragging());
    QVERIFY(!first->isVisible());

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, dropPos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::propertyNotifications_fireOnChange()
{
    DragGridWidget grid;

    // 每个自有属性都必须绑定 NOTIFY：没有通知的 Q_PROPERTY 只能写不能观察，
    // Designer、QML 绑定与任何依赖变更信号的宿主都收不到更新。
    const QMetaObject *meta = grid.metaObject();
    for (int i = meta->propertyOffset(); i < meta->propertyCount(); ++i) {
        const QMetaProperty property = meta->property(i);
        QVERIFY2(property.hasNotifySignal(),
                 qPrintable(QStringLiteral("property %1 has no NOTIFY signal")
                                .arg(QString::fromLatin1(property.name()))));
    }

    QSignalSpy columnSpy(&grid, &DragGridWidget::columnCountChanged);
    grid.setColumnCount(3);
    QCOMPARE(columnSpy.count(), 1);
    grid.setColumnCount(3);
    QCOMPARE(columnSpy.count(), 1); // 同值不重复发
    grid.setColumnCount(0);
    QCOMPARE(columnSpy.count(), 2); // 钳位后是新值，必须发出
    QCOMPARE(columnSpy.last().at(0).toInt(), 1);

    QSignalSpy scaleSpy(&grid, &DragGridWidget::ghostScaleChanged);
    grid.setGhostScale(5.0);
    QCOMPARE(scaleSpy.count(), 1);
    QCOMPARE(scaleSpy.last().at(0).toReal(), 3.0); // 发的是钳位后的值

    QSignalSpy fillSpy(&grid, &DragGridWidget::fillIncompleteRowEnabledChanged);
    grid.setFillIncompleteRowEnabled(true);
    QCOMPARE(fillSpy.count(), 1);

    QSignalSpy textSpy(&grid, &DragGridWidget::emptyTextChanged);
    grid.setEmptyText(QStringLiteral("empty"));
    grid.setEmptyText(QStringLiteral("empty"));
    QCOMPARE(textSpy.count(), 1);
}

void TestDragGridWidget::fillIncompleteRowEnabled_roundTrip()
{
    DragGridWidget grid;

    QVERIFY(!grid.fillIncompleteRowEnabled());

    grid.setFillIncompleteRowEnabled(true);
    QVERIFY(grid.fillIncompleteRowEnabled());

    grid.setFillIncompleteRowEnabled(false);
    QVERIFY(!grid.fillIncompleteRowEnabled());
}

void TestDragGridWidget::placeholderProperties_roundTrip()
{
    DragGridWidget grid;

    grid.setPlaceholderOpacity(0.8);
    QCOMPARE(grid.placeholderOpacity(), 0.8);

    grid.setPlaceholderOpacity(1.5); // 应被限制到 1.0
    QCOMPARE(grid.placeholderOpacity(), 1.0);

    grid.setPlaceholderOpacity(-0.5); // 应被限制到 0.0
    QCOMPARE(grid.placeholderOpacity(), 0.0);

    grid.setPlaceholderPulseDuration(1200);
    QCOMPARE(grid.placeholderPulseDuration(), 1200);

    grid.setAutoScrollMargin(60);
    QCOMPARE(grid.autoScrollMargin(), 60);

    grid.setAutoScrollMaxSpeed(32);
    QCOMPARE(grid.autoScrollMaxSpeed(), 32);
}

void TestDragGridWidget::dragHandle_canBeSet()
{
    DragGridWidget grid;
    QWidget handle;

    QVERIFY(!grid.dragHandle());
    grid.setDragHandle(&handle);
    QCOMPARE(grid.dragHandle(), &handle);
}

void TestDragGridWidget::emptyText_defaultAndCustom()
{
    DragGridWidget grid;

    QCOMPARE(grid.emptyText(), QStringLiteral("No items."));

    auto *label = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(label);
    QCOMPARE(label->text(), QStringLiteral("No items."));

    grid.setEmptyText(QStringLiteral("Custom empty text"));
    QCOMPARE(grid.emptyText(), QStringLiteral("Custom empty text"));
    QCOMPARE(label->text(), QStringLiteral("Custom empty text"));
}

void TestDragGridWidget::emptyStateVisible_togglesVisibility()
{
    DragGridWidget grid;

    QVERIFY(grid.emptyStateVisible());

    auto *label = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(label);
    QVERIFY(!label->isHidden());

    grid.setEmptyStateVisible(false);
    QVERIFY(!grid.emptyStateVisible());
    QVERIFY(label->isHidden());

    grid.setEmptyStateVisible(true);
    QVERIFY(grid.emptyStateVisible());
    QVERIFY(!label->isHidden());
}

void TestDragGridWidget::mouseDrag_reordersWidgets()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    dragFromTo(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("first")}));
    QCOMPARE(orderSpy.count(), 1);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::mouseDrag_fastReleaseLeftHalfKeepsOrder()
{
    // 特征测试：向右快速拖拽（一两个 move 事件即释放）时，落点须按静态
    // 单元格计算并对被保留的占位槽做补偿。悬停某单元格左半区表示
    // "插在该项目之前"——目标顺序不变时不得重排。
    // 复现修复前故障：拖 first 到 second 单元格左半区释放，结果过冲成
    // [second, first, third]，且向左拖正确、向右拖偏后一位，方向不对称。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    const QRect secondCell = second->geometry();
    const QPoint target(secondCell.left() + secondCell.width() / 4, secondCell.center().y());
    dragFromTo(&grid, first->geometry().center(), target);

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::mouseDrag_steadyStateDropMatchesCursor()
{
    // 特征测试：占位符移动后（被拖项原始索引 ≠ 当前占位索引），落点补偿
    // 必须以当前占位索引为基准，落点 = 光标左侧已渲染项数。
    // 复现修复前故障：按被拖项原始索引补偿——拖 first 越过 second 进入
    // 稳态后，悬停占位格（second 原槽位）左半区会把占位符从光标下向左
    // 挤走一格，释放结果仍是 [first, second, third]。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    const QRect secondCell = second->geometry();
    const QRect thirdCell = third->geometry();

    // first → third 左半区（占位符进入 second 与 third 之间，进入稳态），
    // 再悬停占位格左半区释放：占位符不得逃逸，落点钉在 second 之前。
    const QList<QPoint> waypoints{
        QPoint(thirdCell.left() + thirdCell.width() / 4, thirdCell.center().y())};
    dragThroughPoints(&grid, first->geometry().center(), waypoints,
                      QPoint(secondCell.left() + secondCell.width() / 4,
                             secondCell.center().y()));

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("first"),
                                                       QStringLiteral("third")}));
    QCOMPARE(orderSpy.count(), 1);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::keyboardDrag_reordersWidgets()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    QTest::keyClick(&grid, Qt::Key_Space);
    QTest::keyClick(&grid, Qt::Key_Right);
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("first")}));
    QCOMPARE(orderSpy.count(), 1);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::keyboardDrag_nestedContainer_scrollsToPlaceholder()
{
    // 回归测试：网格位于滚动区内容容器的内部布局（不是滚动区的 widget()
    // 本身）时，占位符坐标必须先换算到内容坐标系再交给 ensureVisible()。
    // 修复前方向传反（把后代当祖先），键盘拖拽滚动到错误位置；Qt 5 下
    // 该调用路径还会断言、release 构建下解引用空指针。
    QScrollArea scrollArea;
    auto *content = new QWidget;
    auto *contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(40, 60, 40, 60);
    contentLayout->setSpacing(0);
    auto *grid = new DragGridWidget;
    contentLayout->addWidget(grid);
    scrollArea.setWidget(content);
    scrollArea.setWidgetResizable(true);
    scrollArea.resize(300, 300);
    scrollArea.show();
    QVERIFY(QTest::qWaitForWindowExposed(&scrollArea));

    grid->setColumnCount(2);
    grid->setMinimumCellSize(QSize(100, 100));
    grid->setAnimationDuration(0);
    grid->setDragEnabled(true);
    for (int index = 0; index < 16; ++index) {
        grid->addWidget(createItem(QStringLiteral("item%1").arg(index)));
    }
    grid->layout()->activate();
    QCoreApplication::processEvents();

    auto *vBar = scrollArea.verticalScrollBar();
    QVERIFY(vBar->maximum() > 0);

    auto *target = grid->widgets().first();
    grid->activateWindow();
    target->setFocus();
    QCoreApplication::processEvents();
    // 焦点转移可能引发滚动，把滚动基准重置到顶部。
    vBar->setValue(0);

    QTest::keyClick(grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid->isDragging());

    // 逐行下移到倒数第四排：占位符移到视口下方但未到内容底部。目标若取最后
    // 一行，错误映射也会因滚动条钳位到底而碰巧可见；中间行才能暴露坐标偏移。
    for (int step = 0; step < 4; ++step) {
        QTest::keyClick(grid, Qt::Key_Down);
        QCoreApplication::processEvents();
    }

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid->layout());
    QVERIFY(layout);
    const QRect placeholderRect = layout->placeholderRectAt(layout->placeholderIndex());
    QVERIFY(placeholderRect.isValid());

    QWidget *viewport = scrollArea.viewport();
    const QRect inViewport(viewport->mapFromGlobal(grid->mapToGlobal(placeholderRect.topLeft())),
                           viewport->mapFromGlobal(grid->mapToGlobal(placeholderRect.bottomRight())));
    QVERIFY2(viewport->rect().contains(inViewport),
             qPrintable(QStringLiteral("placeholder rect (%1,%2 %3x%4) outside viewport %5x%6, scroll %7")
                        .arg(inViewport.x()).arg(inViewport.y())
                        .arg(inViewport.width()).arg(inViewport.height())
                        .arg(viewport->width()).arg(viewport->height())
                        .arg(vBar->value())));

    // 滚动条的精确落点：ensureVisible() 以内容坐标系为准，位于视口下方的目标
    // 会把点停在距底边 ymargin 处。错误映射（漏掉网格在内容中的偏移）得到
    // 的值会明显偏小，恰好在视口内"碰巧可见"时也能被这条断言识别。
    const int expectedValue = grid->pos().y() + placeholderRect.center().y()
            - viewport->height() + (placeholderRect.height() / 2 + 10);
    QVERIFY(expectedValue < vBar->maximum()); // 未被滚动条上界钳位，落点有区分度
    QCOMPARE(vBar->value(), expectedValue);

    QTest::keyClick(grid, Qt::Key_Return);
    QCoreApplication::processEvents();
    QVERIFY(!grid->isDragging());
}

void TestDragGridWidget::keyboardDrag_emitsDetailedSignals()
{
    qRegisterMetaType<QList<QWidget *>>();

    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QSignalSpy movedSpy(&grid, &DragGridWidget::itemMoved);
    QSignalSpy detailedOrderSpy(&grid, &DragGridWidget::orderUpdated);
    QSignalSpy legacyOrderSpy(&grid, &DragGridWidget::orderChanged);

    QTest::keyClick(&grid, Qt::Key_Space);
    QTest::keyClick(&grid, Qt::Key_Right);
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();

    QCOMPARE(movedSpy.count(), 1);
    const QList<QVariant> movedArguments = movedSpy.takeFirst();
    QCOMPARE(movedArguments.at(0).toInt(), 0);
    QCOMPARE(movedArguments.at(1).toInt(), 1);

    QCOMPARE(detailedOrderSpy.count(), 1);
    const QList<QWidget *> orderedWidgets = qvariant_cast<QList<QWidget *>>(detailedOrderSpy.takeFirst().at(0));
    QCOMPARE(objectNames(orderedWidgets), QStringList({QStringLiteral("second"), QStringLiteral("first")}));
    QCOMPARE(legacyOrderSpy.count(), 1);
}

void TestDragGridWidget::escapeDuringDrag_restoresOriginalOrder()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    // 目标点需越过 cell 中心，避免 offscreen 取整导致占位符判断落在原 cell。
    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::dragTakesKeyboardGrab_soEscapeReachesGrid()
{
    // 特征测试：拖拽期间网格必须持有键盘抓取。
    // 拖拽开始时被拖卡片会被隐藏，而 clearFocus() 之后没有任何控件持有焦点，
    // 按键会投递给窗口而不是网格；eventFilter 也覆盖不到——过滤器只对受管控件
    // 子树生效，此刻子树里没有焦点控件。
    // 因此这里把 Esc 投给窗口，而不是 QTest::keyClick(&grid, ...)：后者直接把事件
    // 塞给网格，会掩盖路由问题。移除 grabKeyboard() 后本用例失败。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    QVERIFY(!QWidget::keyboardGrabber());

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));
    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&grid));

    // 走真实路由：把按键投给窗口而不是网格。QWidgetWindow 会把按键交给键盘抓取者；
    // 没有抓取时（焦点为空）这条事件根本到不了网格——这正是 QTest::keyClick(&grid)
    // 掩盖掉的差别。
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QCoreApplication::sendEvent(grid.windowHandle(), &escape);
    QCoreApplication::processEvents();

    // 取消拖拽后抓取必须归还，否则键盘会一直锁在网格上。
    QVERIFY(!QWidget::keyboardGrabber());
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::keyboardDrag_ghostFollowsPlaceholder()
{
    // 特征测试：键盘拖拽没有鼠标移动事件驱动镜像，镜像必须跟随占位符；
    // 修复前镜像停在原格不动，看起来像卡片根本没被拾取。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();

    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&grid));

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(ghost);
    QVERIFY(placeholder);
    QVERIFY(ghost->isVisible());
    QVERIFY(placeholder->isVisible());

    const QPoint ghostBefore = ghost->geometry().center();
    QTest::keyClick(&grid, Qt::Key_Right);
    QCoreApplication::processEvents();

    QVERIFY(ghost->geometry().center() != ghostBefore);
    // 镜像比单元格大 ghostScale 倍但以占位符为中心，两者中心必须重合。
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!QWidget::keyboardGrabber());
}

void TestDragGridWidget::keyboardDrag_layoutChange_keepsGhostOnPlaceholder()
{
    // 回归测试：键盘拖拽中修改列数或容器尺寸后，镜像必须与占位符一起刷新。
    // 修复前镜像停在旧坐标，要等下一次方向键才跟上。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(ghost);
    QVERIFY(placeholder);

    const QRect ghostBefore = ghost->geometry();
    grid.resize(720, 140);
    QCoreApplication::processEvents();

    // 单元格变宽，占位符中心随之移动：镜像必须同步，而不是停在旧坐标。
    QVERIFY(ghost->geometry() != ghostBefore);
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    grid.setColumnCount(2);
    QCoreApplication::processEvents();
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::keyboardDrag_externalDeleteRecentersGhost()
{
    // 回归测试：键盘拖拽中其他卡片被外部直接销毁时，镜像必须与占位符一起
    // 移到新槽位中心。此前外部销毁路径只重画占位符，镜像停在删除前的坐标，
    // 直到下一次方向键才跟上；通过 removeWidget()/takeWidget() 移除则正常。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(ghost);
    QVERIFY(placeholder);

    // 先把占位符移离起点，再销毁第二张卡片：占位槽回缩，镜像必须跟随。
    QTest::keyClick(&grid, Qt::Key_Right);
    QCoreApplication::processEvents();
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    delete second;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QVERIFY(grid.isDragging());
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::deleteWidget_duringDrag_removesDraggedWidget()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    // 目标点需越过 cell 中心，避免 offscreen 取整导致占位符判断落在原 cell。
    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center() + QPoint(60, 0));
    grid.deleteWidget(first);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second")}));
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(second->isVisible());
}

void TestDragGridWidget::setDragEnabled_falseDuringDrag_cancelsDrag()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    // 目标点需越过 cell 中心，避免 offscreen 取整导致占位符判断落在原 cell。
    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));
    grid.setDragEnabled(false);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(!grid.dragEnabled());
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::zeroAnimationDuration_reordersDirectly()
{
    // 使用键盘拖拽验证 zero-animation 下的落位：鼠标拖拽在 Qt 5.15.2 offscreen
    // 上坐标不稳定，键盘拖拽只依赖占位符逻辑，不受鼠标取整影响。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.setAnimationDuration(0);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(&grid, Qt::Key_Space);
    QTest::keyClick(&grid, Qt::Key_Right);
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("first")}));
    QCOMPARE(first->geometry().top(), second->geometry().top());
    QVERIFY(first->geometry().left() > second->geometry().left());
}

void TestDragGridWidget::mouseDrag_smallMoveKeepsGhostAnchored()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    const QPoint pressPos = second->geometry().topLeft() + QPoint(24, 24);
    const QPoint movePos = pressPos + QPoint(-16, 0);
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, movePos, Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    QVERIFY(ghost);

    const QPoint centerOffset((ghost->width() - second->width()) / 2,
                              (ghost->height() - second->height()) / 2);
    QCOMPARE(ghost->pos(), movePos - QPoint(24, 24) - centerOffset);

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
}

void TestDragGridWidget::mouseDrag_releaseAtOriginalIndexRestoresGeometry()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setAnimationDuration(200);
    grid.setDragEnabled(true);

    const QRect originalGeometry = second->geometry();
    const QPoint pressPos = second->geometry().topLeft() + QPoint(24, 24);
    const QPoint releasePos = pressPos + QPoint(-16, 0);
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, releasePos, Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, releasePos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QCOMPARE(second->geometry(), originalGeometry);
    QVERIFY(second->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::mouseDrag_releasePositionWinsOverLastMove()
{
    // 回归测试：释放坐标与最后一次 MouseMove 不同（事件压缩丢掉末次移动）时，
    // 落点必须按释放坐标提交。修复前直接使用上一次移动留下的占位索引，
    // 在 third 单元格释放仍会落在 second 之后。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    const QPoint pressPos = first->geometry().center();
    const QPoint movePos = second->geometry().center();
    // 落在 third 单元格右半区（插入到其后）；不能取 center()：整数尺寸下
    // center() 可能压在中线上被判为左半区。
    const QPoint releasePos(third->geometry().right() - 2, third->geometry().center().y());

    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, movePos, Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    // 不再发送 MouseMove，直接在 third 单元格右半区释放。
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, releasePos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("first")}));
    QVERIFY(first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::mouseDrag_reordersWithStretchedLastRow()
{
    DragGridWidget grid;
    grid.setColumnCount(4);
    grid.setMinimumCellSize(QSize(100, 100));
    grid.setAnimationDuration(0);
    grid.setFillIncompleteRowEnabled(true);
    grid.resize(400, 240);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));

    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    auto *fourth = createItem(QStringLiteral("fourth"));
    auto *fifth = createItem(QStringLiteral("fifth"));
    auto *sixth = createItem(QStringLiteral("sixth"));
    grid.addWidget(first);
    grid.addWidget(second);
    grid.addWidget(third);
    grid.addWidget(fourth);
    grid.addWidget(fifth);
    grid.addWidget(sixth);
    grid.layout()->activate();
    QCoreApplication::processEvents();

    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    // 落点取第六项单元格右半区（center + width/4），明确表达"插到 sixth 之后"。
    // 修复落点补偿前用 center 也能通过：奇数宽度的拉伸单元格中点恰好落在
    // 左半区（(width/2)*2 < width），旧实现靠末位 clamp 碰巧判成追加。
    const QRect sixthCell = sixth->geometry();
    dragFromTo(&grid, first->geometry().center(),
               sixthCell.center() + QPoint(sixthCell.width() / 4, 0));

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("fourth"),
                                                       QStringLiteral("fifth"),
                                                       QStringLiteral("sixth"),
                                                       QStringLiteral("first")}));
    QCOMPARE(orderSpy.count(), 1);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::keyboardDrag_doesNotAutoScroll()
{
    // 特征测试：键盘拖拽不得依据过期鼠标坐标触发边缘自动滚动。
    // 修复前 m_lastMousePos 为零值，网格左上角贴近视口顶边时会持续向上滚动。
    QScrollArea scrollArea;
    auto *grid = new DragGridWidget;
    scrollArea.setWidget(grid);
    // 布局最小高度（4 行 × 100）大于视口，保证出现垂直滚动条范围。
    scrollArea.setWidgetResizable(true);
    scrollArea.resize(300, 280);
    scrollArea.show();
    QVERIFY(QTest::qWaitForWindowExposed(&scrollArea));

    grid->setColumnCount(3);
    grid->setMinimumCellSize(QSize(100, 100));
    grid->setAnimationDuration(0);
    grid->setDragEnabled(true);

    for (int index = 0; index < 12; ++index) {
        auto *item = createItem(QStringLiteral("item%1").arg(index));
        grid->addWidget(item);
    }
    grid->layout()->activate();
    QCoreApplication::processEvents();

    auto *vBar = scrollArea.verticalScrollBar();

    // 先处理焦点变化（QScrollArea 会自动滚到焦点控件），再设定滚动基准值。
    auto *target = grid->widgets().first();
    grid->activateWindow();
    target->setFocus();
    QCoreApplication::processEvents();

    QVERIFY(vBar->maximum() > 0);
    vBar->setValue(vBar->maximum() / 2);

    QTest::keyClick(grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    // 拾取会隐藏焦点控件，Qt 焦点转移可能引发一次性滚动；
    // 以拾取完成后的值为基准，只隔离定时器驱动的边缘自动滚动。
    const int valueAfterStart = vBar->value();

    QTest::qWait(80); // 足够自动滚动定时器（16ms）运行若干拍
    QCoreApplication::processEvents();

    QCOMPARE(vBar->value(), valueAfterStart);

    QTest::keyClick(grid, Qt::Key_Return);
    QCoreApplication::processEvents();
}

void TestDragGridWidget::externalDelete_duringDrag_cleansUp()
{
    // 特征测试：外部直接 delete 拖拽中的控件时，网格须自动摘除并清理拖拽状态。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(), Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, second->geometry().center() + QPoint(60, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    delete first; // 外部直接销毁，不经过 deleteWidget()/removeWidget()
    // cleanupDragUi() 通过 deleteLater() 清理镜像，需 flush 后才能断言。
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second")}));
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(!placeholder->isVisible());

    // 清理后网格仍可继续拖拽，不得崩溃或残留悬垂状态。
    grid.activateWindow();
    second->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second")}));
    QVERIFY(second->isVisible());
}

void TestDragGridWidget::placeholderOpacity_updatesPulseKeyframes()
{
    // 特征测试：修改 placeholderOpacity 必须同步脉冲动画关键帧。
    DragGridWidget grid;
    auto *pulse = grid.findChild<QPropertyAnimation *>();
    QVERIFY(pulse);
    QCOMPARE(pulse->propertyName(), QByteArrayLiteral("opacity"));

    grid.setPlaceholderOpacity(0.5);
    QCOMPARE(pulse->keyValueAt(0.0).toDouble(), 0.3); // 0.5 * 0.6
    QCOMPARE(pulse->keyValueAt(0.5).toDouble(), 0.7); // min(1.0, 0.5 * 1.4)
    QCOMPARE(pulse->keyValueAt(1.0).toDouble(), 0.3);
}

void TestDragGridWidget::zeroPlaceholderPulseDuration_skipsPulseAnimation()
{
    // 特征测试：duration=0 配合 loopCount=-1 的 QPropertyAnimation 会立即
    // 完成并无限重启，占满事件循环 tick。0 时长表示"不要脉冲"：
    // 拖拽启动时跳过，拖拽中改 0 时立即停止。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.setPlaceholderPulseDuration(0);

    auto pulseRunning = [&grid]() {
        for (QPropertyAnimation *animation : grid.findChildren<QPropertyAnimation *>()) {
            if (animation->propertyName() == QByteArrayLiteral("opacity")
                && animation->state() == QAbstractAnimation::Running) {
                return true;
            }
        }
        return false;
    };

    auto startDrag = [&grid, first]() {
        const QPoint from = first->geometry().center();
        QMouseEvent press(QEvent::MouseButtonPress, from, grid.mapToGlobal(from),
                          Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&grid, &press);
        QMouseEvent move(QEvent::MouseMove, from + QPoint(30, 0),
                         grid.mapToGlobal(from + QPoint(30, 0)),
                         Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&grid, &move);
        QCoreApplication::processEvents();
    };

    startDrag();
    QVERIFY(!pulseRunning());

    // 反向验证：改回非 0 时长后脉冲确实会启动，避免上面断言空过。
    grid.setDragEnabled(false);
    grid.setPlaceholderPulseDuration(150);
    grid.setDragEnabled(true);
    startDrag();
    QVERIFY(pulseRunning());

    // 拖拽进行中把时长改成 0 也必须立即停止。
    grid.setPlaceholderPulseDuration(0);
    QVERIFY(!pulseRunning());

    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    auto *opacityEffect = qobject_cast<QGraphicsOpacityEffect *>(placeholder->graphicsEffect());
    QVERIFY(opacityEffect);
    QCOMPARE(opacityEffect->opacity(), grid.placeholderOpacity());

    // 仍在拖拽中从 0 改回正值应立即恢复脉冲，而不是等下一次拖拽。
    grid.setPlaceholderPulseDuration(150);
    QVERIFY(pulseRunning());

    grid.setDragEnabled(false);
}

void TestDragGridWidget::keyboardDrag_startDoesNotScrollViewport()
{
    // 特征测试：启动拖拽时隐藏获得焦点的卡片，不得因焦点转移引发视口跳转。
    // Qt 6.9 起 QScrollArea 会滚动到焦点转移后的新控件；修复前滚动条从中间跳到 0。
    QScrollArea scrollArea;
    auto *grid = new DragGridWidget;
    scrollArea.setWidget(grid);
    scrollArea.setWidgetResizable(false);
    scrollArea.resize(300, 300);
    scrollArea.show();
    QVERIFY(QTest::qWaitForWindowExposed(&scrollArea));

    grid->setColumnCount(3);
    grid->setMinimumCellSize(QSize(100, 100));
    grid->setAnimationDuration(0);
    grid->setDragEnabled(true);
    for (int index = 0; index < 12; ++index) {
        auto *item = createItem(QStringLiteral("item%1").arg(index));
        grid->addWidget(item);
    }
    grid->layout()->activate();
    // widgetResizable(false) 下滚动区域不主动撑高内容控件，显式给出高于视口的高度。
    grid->resize(300, 600);
    QCoreApplication::processEvents();

    auto *vBar = scrollArea.verticalScrollBar();
    QVERIFY(vBar->maximum() > 0);
    vBar->setValue(vBar->maximum() / 2);
    const int valueBefore = vBar->value();

    auto *target = grid->widgets().first();
    grid->activateWindow();
    target->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(grid, Qt::Key_Space);
    QCoreApplication::processEvents();

    QVERIFY(grid->findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QCOMPARE(vBar->value(), valueBefore);

    QTest::keyClick(grid, Qt::Key_Return);
    QCoreApplication::processEvents();
}

void TestDragGridWidget::externalDelete_whenIdle_showsEmptyState()
{
    // 特征测试：非拖拽中的外部销毁必须立即刷新空状态，不能等到下一次交互。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);

    auto *label = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(label);
    QVERIFY(!label->isVisible());

    delete first; // 外部直接销毁，不经过 removeWidget()/deleteWidget()
    QCOMPARE(grid.count(), 1);
    QVERIFY(!label->isVisible());

    delete second;
    QCOMPARE(grid.count(), 0);
    QVERIFY(label->isVisible());
}

void TestDragGridWidget::removeWidget_betweenPressAndMove_doesNotEnterDrag()
{
    // 特征测试：按下后、越过阈值前控件被程序移除（不销毁），不得进入拖拽状态；
    // 修复前状态卡在 Dragging：Esc 无效，且后续移动会让无主的占位符可见。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(), Qt::LeftButton, Qt::LeftButton);
    grid.removeWidget(first); // 程序移除按住的控件，所有权回到调用者
    QCoreApplication::processEvents();

    sendMouseToGrid(&grid, QEvent::MouseMove, second->geometry().center() + QPoint(80, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(!placeholder->isVisible());

    // 状态机必须仍可正常拖拽其余控件
    dragFromTo(&grid, second->geometry().center(), third->geometry().center() + QPoint(60, 0));
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("third"),
                                                       QStringLiteral("second")}));
    QCOMPARE(orderSpy.count(), 1);

    delete first;
}

void TestDragGridWidget::destroyPressedCard_spaceStartsKeyboardDrag()
{
    // 契约测试：按下目标被直接销毁后，状态机必须回到空闲——否则后续鼠标事件
    // 虽然会顺带复位，但此刻按 Space 无法开始键盘拖拽（Space 只在 Idle 生效）。
    // 现状：Qt 6.9 的 ~QWidget 自行发出 destroyed()，此时 QPointer 仍有效，
    // 旧实现按指针比较恰好能收尾；但普通 QObject 是在弱引用清空之后才发出，
    // 说明这条路径依赖 Qt 内部时序。本用例锁的是对外可观察的行为，不锁实现。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    QCoreApplication::processEvents();

    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(),
                    Qt::LeftButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    delete first; // 不经过 removeWidget()/deleteWidget() 的直接销毁
    QCoreApplication::processEvents();
    QCOMPARE(grid.widgets().size(), 1);

    second->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(second));

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(second->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::destroyDuringDrag_doesNotCrash()
{
    // 特征测试：拖拽未结束时直接销毁容器，析构路径不得解引用已销毁的内部对象。
    // 危险来自 ~QWidget 先于 ~QObject 删除子控件：卡片的 destroyed 会投递到本对象，
    // 而本类成员（含 m_destructing）此时已结束生命周期。防护必须断在接收者一侧；
    // disconnect(this) 断的是发送者一侧，等于没有防护。
    // 这条路径是否真的不再进入无法在正常构建里观测，ASan/UBSan 才是判据。
    QScrollArea scrollArea;
    auto *grid = new DragGridWidget;
    scrollArea.setWidget(grid);
    scrollArea.setWidgetResizable(false);
    scrollArea.resize(300, 300);
    scrollArea.show();
    QVERIFY(QTest::qWaitForWindowExposed(&scrollArea));

    grid->setColumnCount(3);
    grid->setMinimumCellSize(QSize(100, 100));
    grid->setAnimationDuration(0);
    grid->setDragEnabled(true);
    for (int index = 0; index < 6; ++index) {
        auto *item = createItem(QStringLiteral("item%1").arg(index));
        grid->addWidget(item);
    }
    grid->layout()->activate();
    QCoreApplication::processEvents();

    auto *target = grid->widgets().first();
    grid->activateWindow();
    target->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid->findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 不调用 cancelDrag()/finishDrag()，直接离开作用域销毁容器。
}

void TestDragGridWidget::destructor_afterDirectLayoutTakeAt_doesNotCrash()
{
    // 特征测试：绕过网格 API 直接经 QLayout 摘走的控件已不受管控，
    // 但仍是网格的子对象，析构时同样会触发它连到网格的 destroyed 回调。
    // 析构必须从所有子控件上断开，而不是只断开 widgets() 里的受管控件。
    // 正常构建观察不到差异，ASan/UBSan 构建才是判据。
    auto *grid = new DragGridWidget;
    auto *card = createItem(QStringLiteral("card"));
    grid->addWidget(card);

    QLayoutItem *item = grid->layout()->takeAt(0);
    QVERIFY(item);
    delete item;
    QCOMPARE(grid->widgetCount(), 0);

    delete grid;
}

void TestDragGridWidget::mouseDrag_ghostSizeHonorsScale()
{
    // 特征测试：镜像的逻辑尺寸必须等于源控件尺寸 * ghostScale，与设备像素比无关。
    // 修复前 scaled() 把逻辑尺寸当作设备像素，DPR=2 时镜像只剩一半、锚点同时偏移。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setGhostScale(1.5);
    grid.setDragEnabled(true);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(30, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    QVERIFY(ghost);

    const int expectedWidth = qRound(first->width() * 1.5);
    const int expectedHeight = qRound(first->height() * 1.5);
    QVERIFY2(qAbs(ghost->width() - expectedWidth) <= 1,
             qPrintable(QStringLiteral("ghost width %1, expected %2")
                            .arg(ghost->width()).arg(expectedWidth)));
    QVERIFY(qAbs(ghost->height() - expectedHeight) <= 1);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPixmap ghostPixmap = ghost->pixmap(Qt::ReturnByValue);
#else
    const QPixmap ghostPixmap = *ghost->pixmap();
#endif
    QCOMPARE(ghostPixmap.devicePixelRatio(), ghost->devicePixelRatioF());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
}

void TestDragGridWidget::mouseDrag_reorderUsesSingleGeometryAnimation()
{
    // 特征测试：落位过程中只允许一条动画驱动被拖控件的 geometry。
    // 修复前 finishDrag 自建 settleAnimation，随后的 activate() 又建布局动画，
    // 两条动画写同一属性，落位过程会互相覆盖。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setAnimationDuration(200);
    grid.setDragEnabled(true);

    dragFromTo(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));

    int runningGeometryAnimations = 0;
    const QList<QPropertyAnimation *> animations = grid.findChildren<QPropertyAnimation *>();
    for (QPropertyAnimation *animation : animations) {
        if (animation->targetObject() == first
            && animation->propertyName() == QByteArrayLiteral("geometry")
            && animation->state() == QAbstractAnimation::Running) {
            ++runningGeometryAnimations;
        }
    }
    QCOMPARE(runningGeometryAnimations, 1);

    // 等落位动画结束，避免遗留动画影响后续用例与析构顺序。
    QTest::qWait(300);
}

void TestDragGridWidget::spaceOnCardButton_startsDragInsteadOfClick()
{
    // 特征测试：焦点落在卡片内按钮上时，Space 属于网格的拾取键。
    // 修复前 QPushButton 会吞掉 Space，示例中焦点停在关闭按钮上会直接删除卡片。
    DragGridWidget grid;
    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("card"));
    card->setMinimumSize(100, 100);
    card->resize(100, 100);
    auto *cardLayout = new QVBoxLayout(card);
    auto *button = new QPushButton(QStringLiteral("close"), card);
    cardLayout->addWidget(button);

    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, card, second);
    grid.setDragEnabled(true);
    grid.activateWindow();

    button->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(button));

    QSignalSpy clickedSpy(button, &QPushButton::clicked);
    QTest::keyClick(button, Qt::Key_Space);
    QCoreApplication::processEvents();

    QCOMPARE(clickedSpy.count(), 0);
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QTest::keyClick(button, Qt::Key_Return);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(card->isVisible());
}

void TestDragGridWidget::placeholder_isVisibleWithoutStyleSheet()
{
    // 特征测试：未提供 QSS 时占位符也必须可见，否则使用方看不到拖拽落点。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(30, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(placeholder->isVisible());

    const QImage image = placeholder->grab().toImage();
    QVERIFY(!image.isNull());
    const QColor centerColor = image.pixelColor(image.width() / 2, image.height() / 2);
    QVERIFY2(centerColor.alpha() > 0,
             qPrintable(QStringLiteral("placeholder center alpha=%1").arg(centerColor.alpha())));

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
}

void TestDragGridWidget::clear_withSpacerItemCompletes()
{
    // 特征测试：布局中存在非 widget 项时 clear() 也必须结束。
    // 修复前 count() 永远大于 0、takeWidget(0) 恒为 nullptr，循环会卡死。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    grid.addWidget(first);
    grid.addWidget(second);
    grid.layout()->addItem(new QSpacerItem(20, 20));

    QCOMPARE(grid.count(), 3);
    grid.clear();
    QCOMPARE(grid.count(), 0);
    QVERIFY(grid.widgets().isEmpty());
}

void TestDragGridWidget::clear_widgetRemovedSlotDeletesCard_doesNotCrash()
{
    // 回归测试：clear() 的 takeAt 会同步发出 widgetRemoved，槽函数若就地
    // 销毁卡片，收尾不得再用悬垂指针调用 detachWidget()。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    grid.addWidget(first);
    grid.addWidget(second);

    QPointer<QWidget> firstGuard(first);
    QPointer<QWidget> secondGuard(second);
    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    connect(layout, &YJDragGrid::DragGridLayout::widgetRemoved, this,
            [](QWidget *widget) { delete widget; });

    grid.clear();

    QVERIFY(!firstGuard);
    QVERIFY(!secondGuard);
    QCOMPARE(grid.widgetCount(), 0);
}

void TestDragGridWidget::layout_isQObjectCastable()
{
    // 特征测试：布局类必须有 Q_OBJECT，qobject_cast 才能识别派生类型。
    DragGridWidget grid;
    QVERIFY(qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout()) != nullptr);
}

void TestDragGridWidget::widgetCount_ignoresNonWidgetItems()
{
    // 特征测试：count() 数布局项，widgetCount() 只数控件。用 count() 当卡片总数
    // 拼标签（示例里就是这么写的）在布局含 spacer 时会显示成错的张数。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    grid.addWidget(first);
    grid.addWidget(second);

    QCOMPARE(grid.count(), 2);
    QCOMPARE(grid.widgetCount(), 2);

    grid.layout()->addItem(new QSpacerItem(10, 10));
    QCOMPARE(grid.count(), 3);
    QCOMPARE(grid.widgetCount(), 2);
    QCOMPARE(grid.widgets().size(), 2);

    grid.clear();
    QCOMPARE(grid.count(), 0);
    QCOMPARE(grid.widgetCount(), 0);
}

void TestDragGridWidget::takeWidget_skipsNonWidgetItems()
{
    // 特征测试：布局中存在非 widget 项时，takeWidget(index) 的索引按 widgets() 计算，
    // 不能直接当作布局索引使用（修复前会摘错对象或直接返回空）。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    grid.addWidget(first);
    grid.addWidget(second);
    grid.layout()->addItem(new QSpacerItem(10, 10));

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QVERIFY(layout->moveItem(2, 0)); // spacer 前置，制造索引错位

    QWidget *taken = grid.takeWidget(0);
    QCOMPARE(taken, static_cast<QWidget *>(first));

    const QList<QWidget *> remaining = grid.widgets();
    QCOMPARE(remaining.size(), 1);
    QCOMPARE(remaining.first(), static_cast<QWidget *>(second));
    QCOMPARE(grid.count(), 2); // second + spacer

    taken->deleteLater();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void TestDragGridWidget::insertWidget_usesWidgetOrderWhenSpacersPresent()
{
    // 特征测试：insertWidget() 与 takeWidget() 一样按 widgets() 顺序解释索引，
    // 存在 spacer 时不能把公共索引直接当布局索引使用。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    grid.addWidget(first);
    grid.addWidget(second);
    grid.layout()->addItem(new QSpacerItem(10, 10));

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QVERIFY(layout->moveItem(2, 0)); // spacer 前置，制造索引错位
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second")}));

    auto *inserted = createItem(QStringLiteral("inserted"));
    grid.insertWidget(1, inserted);

    // 索引 1 按 widgets() 顺序指向 second；不能按布局索引插到 first 之前。
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("inserted"),
                                                       QStringLiteral("second")}));
    QCOMPARE(grid.count(), 4);
    QCOMPARE(layout->indexOf(inserted), 2);

    auto *appended = createItem(QStringLiteral("appended"));
    grid.addWidget(appended);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("inserted"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("appended")}));
}

void TestDragGridWidget::removeWidget_usesWidgetOrderWhenSpacersPresent()
{
    // 特征测试：removeWidget()/deleteWidget() 接受控件指针，内部换算必须按
    // widgets() 顺序，存在 spacer 时不能把布局项索引当作公共索引。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    grid.addWidget(first);
    grid.addWidget(second);
    grid.layout()->addItem(new QSpacerItem(10, 10));

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QVERIFY(layout->moveItem(2, 0)); // spacer 前置，制造索引错位

    grid.removeWidget(second);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first")}));
    QVERIFY(!second->parentWidget());
    delete second;

    auto *third = createItem(QStringLiteral("third"));
    grid.addWidget(third);

    grid.deleteWidget(first);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("third")}));
}

void TestDragGridWidget::externalDelete_otherCardDuringDrag_keepsPlaceholderInRange()
{
    // 特征测试：拖拽期间删除其他卡片后，占位索引必须收回有效槽位。
    // 修复前索引保持旧值，占位槽不再被预留，卡片会挤进同一格。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(), Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, third->geometry().center() + QPoint(60, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QCOMPARE(layout->placeholderIndex(), 2);

    delete third; // 删除非拖拽目标
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QVERIFY(layout->placeholderIndex() <= grid.widgets().size() - 1);

    // 特征断言：删除后占位符几何必须立即跟随布局重排。
    // 修复前占位符仍画在删除前的旧矩形，直到下一次鼠标移动才纠正。
    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(placeholder->isVisible());
    QCOMPARE(placeholder->geometry(),
             layout->placeholderRectAt(layout->placeholderIndex()));

    sendMouseToGrid(&grid, QEvent::MouseMove, second->geometry().center(), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, second->geometry().center(),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();

    QCOMPARE(grid.widgets().size(), 2);
    QVERIFY(first->isVisible());
    QVERIFY(!first->geometry().intersects(second->geometry()));
}

void TestDragGridWidget::resizeDuringDrag_refreshesPlaceholderGeometry()
{
    // 特征测试：拖拽中容器尺寸/列数变化后，占位符必须立即按新布局重算。
    // 修复前占位符停在旧矩形，落点提示与实际插入槽不一致。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(),
                    Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, third->geometry().center() + QPoint(60, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(layout);
    QVERIFY(placeholder);
    QCOMPARE(layout->placeholderIndex(), 2);
    const int initialWidth = placeholder->width();
    QCOMPARE(placeholder->geometry(), layout->placeholderRectAt(layout->placeholderIndex()));

    grid.resize(720, 140);
    QCoreApplication::processEvents();

    QCOMPARE(placeholder->geometry(), layout->placeholderRectAt(layout->placeholderIndex()));
    QVERIFY(placeholder->width() > initialWidth);

    grid.setColumnCount(2);
    QCoreApplication::processEvents();

    QCOMPARE(placeholder->geometry(), layout->placeholderRectAt(layout->placeholderIndex()));
    QVERIFY(placeholder->width() > initialWidth);

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, third->geometry().center(),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
}

void TestDragGridWidget::externalDeleteBeforePlaceholder_keepsDropSlot()
{
    // 特征测试：拖拽中删除占位槽之前的卡片，占位索引与落点槽必须一起左移。
    // 修复前索引停留在旧值，释放后卡片会落到更靠后的位置。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    auto *fourth = createItem(QStringLiteral("fourth"));
    prepareGrid(&grid, first, second, third);
    grid.addWidget(fourth);
    grid.layout()->activate();
    QCoreApplication::processEvents();
    grid.setDragEnabled(true);

    const QPoint releasePos = third->geometry().center() + QPoint(60, 0);
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(),
                    Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, releasePos, Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(layout);
    QVERIFY(placeholder);
    QCOMPARE(layout->placeholderIndex(), 2);

    delete second;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("fourth")}));
    QCOMPARE(layout->placeholderIndex(), 1);
    QVERIFY(placeholder->isVisible());
    QCOMPARE(placeholder->geometry(), layout->placeholderRectAt(1));

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, releasePos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("third"),
                                                       QStringLiteral("first"),
                                                       QStringLiteral("fourth")}));
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::escapeAfterExternalDelete_preservesOrder()
{
    // 特征测试：取消拖拽时不得按拖拽起始索引回移卡片。
    // 期间外部删除卡片会让起始索引失效，回移会把顺序打乱。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    // 起点为 second 本格中心，落点须越过 third 的 cell 中心进入其右侧。
    beginMouseDrag(&grid, second->geometry().center(), third->geometry().center() + QPoint(60, 0));

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QCOMPARE(layout->placeholderIndex(), 2);

    delete first;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third")}));

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(second->isVisible());
    QCOMPARE(layout->ignoredWidget(), nullptr);
    QCOMPARE(layout->placeholderIndex(), -1);
}

void TestDragGridWidget::spaceInCardLineEdit_typesSpaceInsteadOfDragging()
{
    // 特征测试：卡片内的文本输入控件保留 Space 语义。
    // 按键过滤器若无条件抢占 Space，输入框将无法输入空格。
    DragGridWidget grid;
    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("card"));
    card->setMinimumSize(100, 100);
    card->resize(100, 100);
    auto *cardLayout = new QVBoxLayout(card);
    auto *edit = new QLineEdit(card);
    cardLayout->addWidget(edit);

    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, card, second);
    grid.setDragEnabled(true);
    grid.activateWindow();

    edit->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(edit));

    QTest::keyClicks(edit, QStringLiteral("a b"));
    QCoreApplication::processEvents();

    QCOMPARE(edit->text(), QStringLiteral("a b"));
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::nestedGrid_keepsKeyHandlingOnInnerGrid()
{
    // 特征测试：卡片内嵌套另一个网格时，外层不得抢占内层的 Space 拾取。
    // 修复前外层过滤器会装到内层子树上（后安装先调用），内层无法键盘拖拽。
    DragGridWidget outer;
    outer.setColumnCount(1);
    outer.setMinimumCellSize(QSize(200, 200));
    outer.setAnimationDuration(0);
    outer.resize(260, 260);
    outer.show();
    QVERIFY(QTest::qWaitForWindowExposed(&outer));

    auto *inner = new DragGridWidget; // 作为外层的一张卡片存在
    inner->setColumnCount(2);
    inner->setMinimumCellSize(QSize(80, 80));
    inner->setAnimationDuration(0);
    inner->setDragEnabled(true);

    auto *innerFirst = createItem(QStringLiteral("innerFirst"));
    auto *innerSecond = createItem(QStringLiteral("innerSecond"));
    innerFirst->setMinimumSize(80, 80);
    innerSecond->setMinimumSize(80, 80);
    inner->addWidget(innerFirst);
    inner->addWidget(innerSecond);

    outer.addWidget(inner);
    outer.setDragEnabled(true);
    outer.layout()->activate();
    inner->layout()->activate();
    QCoreApplication::processEvents();

    outer.activateWindow();
    innerFirst->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(innerFirst, Qt::Key_Space);
    QCoreApplication::processEvents();

    auto *ghost = inner->findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    QVERIFY(ghost);
    QCOMPARE(ghost->parentWidget(), static_cast<QWidget *>(inner));

    QTest::keyClick(innerFirst, Qt::Key_Return);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void TestDragGridWidget::keyFilters_removedWhenChildReparentedOutOfCard()
{
    // 回归测试：卡片内的子控件被重父化移出后，网格不得继续截获它的按键。
    // 修复前过滤器一直留在控件上，拖拽进行中它的方向键仍会移动占位符。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    // 卡片加入后再创建的子控件会经 ChildAdded 装上过滤器。
    auto *child = new QWidget(second);
    child->setGeometry(0, 0, 40, 40);
    child->setFocusPolicy(Qt::StrongFocus);

    QWidget externalParent;
    child->setParent(&externalParent);

    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    const int placeholderBefore = layout->placeholderIndex();
    QCOMPARE(placeholderBefore, 0);

    // 直接投递给已移出卡片的控件：过滤器还在时，按键会被转交给网格。
    QTest::keyClick(child, Qt::Key_Right);
    QCoreApplication::processEvents();
    QCOMPARE(layout->placeholderIndex(), placeholderBefore);

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::mousePressDuringKeyboardDrag_doesNotHideCard()
{
    // 特征测试：键盘拖拽进行中按下鼠标左键，不得覆盖拖拽状态机。
    // 修复前 mousePressEvent 会把状态改成 Pressed，m_draggedWidget 成为孤儿，
    // 卡片永久隐藏、镜像残留，Escape/Enter 都失效。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    const QPoint clickPos = second->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, clickPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, clickPos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    QVERIFY(first->isVisible());
    QCOMPARE(orderSpy.count(), 0);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    auto *placeholder = grid.findChild<QWidget *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(!placeholder->isVisible());

    // 取消后仍可继续键盘拖拽。
    first->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QTest::keyClick(&grid, Qt::Key_Right);
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("first")}));
}

void TestDragGridWidget::geometryAnimations_areReleasedAfterReorder()
{
    // 特征测试：几何动画结束后必须释放动画对象，不能只摘除表项。
    // 修复前动画对象以卡片为父对象留存，每次重排都会新增一批，长期运行持续增长。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    grid.setColumnCount(3);
    grid.setMinimumCellSize(QSize(100, 100));
    grid.setAnimationDuration(120);
    grid.resize(360, 140);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));
    grid.addWidget(first);
    grid.addWidget(second);
    grid.addWidget(third);
    grid.setDragEnabled(true);
    grid.layout()->activate();
    QCoreApplication::processEvents();

    auto geometryAnimations = [](QWidget *widget) {
        int count = 0;
        const QList<QPropertyAnimation *> animations = widget->findChildren<QPropertyAnimation *>();
        for (QPropertyAnimation *animation : animations) {
            if (animation->propertyName() == QByteArrayLiteral("geometry")) {
                ++count;
            }
        }
        return count;
    };

    for (int round = 0; round < 3; ++round) {
        QWidget *mover = grid.widgets().first();
        QWidget *target = grid.widgets().last();
        dragFromTo(&grid, mover->geometry().center(), target->geometry().center() + QPoint(60, 0));
        QTest::qWait(300);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCoreApplication::processEvents();

        QVERIFY2(geometryAnimations(mover) <= 1,
                 qPrintable(QStringLiteral("round %1: %2 leaked animations")
                                .arg(round).arg(geometryAnimations(mover))));
    }
}

void TestDragGridWidget::spaceOnLateAddedCardButton_startsDrag()
{
    // 特征测试：卡片加入网格之后才创建的子控件，也必须被按键过滤器覆盖。
    // 修复前过滤器只在 addWidget() 时安装，运行期新增的按钮会吞掉 Space 拾取。
    DragGridWidget grid;
    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("card"));
    card->setMinimumSize(100, 100);
    card->resize(100, 100);
    auto *cardLayout = new QVBoxLayout(card);

    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, card, second);

    // 先加入网格，再补齐子控件（模拟运行期构建界面的卡片）。
    auto *button = new QPushButton(QStringLiteral("close"), card);
    cardLayout->addWidget(button);
    grid.setDragEnabled(true);
    grid.activateWindow();

    button->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(button));

    QSignalSpy clickedSpy(button, &QPushButton::clicked);
    QTest::keyClick(button, Qt::Key_Space);
    QCoreApplication::processEvents();

    QCOMPARE(clickedSpy.count(), 0);
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QTest::keyClick(button, Qt::Key_Return);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(card->isVisible());
}

void TestDragGridWidget::dragHandle_restrictsDragToHandleSubtree()
{
    // 回归测试：设置 dragHandle 后，只有手柄子树内的按下才能启动拖拽。
    // 该行为此前只有 setter/getter 测试，真正的手柄过滤逻辑没有任何覆盖。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *handle = new QLabel(QStringLiteral("handle"), first);
    handle->setObjectName(QStringLiteral("handle"));
    handle->setGeometry(0, 0, 100, 24);
    prepareGrid(&grid, first, second);
    grid.setDragHandle(handle);
    grid.setDragEnabled(true);

    // 手柄之外按下并越过阈值：不得启动拖拽。
    const QPoint outsidePress = second->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, outsidePress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, outsidePress + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(second->isVisible());
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, outsidePress + QPoint(40, 0),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();

    // 手柄内按下：正常拾取卡片并生成拖拽镜像。
    const QPoint handlePress = handle->mapTo(&grid, handle->rect().center());
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, handlePress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, handlePress + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::clear_duringDrag_endsDragState()
{
    // 回归测试：拖拽中调用 clear() 必须先取消拖拽再清空，不能把临时占位顺序
    // 当成业务顺序，也不能留下镜像、鼠标抓取或隐藏的卡片。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    grid.clear();
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(grid.widgets().isEmpty());
    QCOMPARE(grid.count(), 0);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(QWidget::mouseGrabber() == nullptr);

    auto *emptyLabel = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(emptyLabel);
    QVERIFY(!emptyLabel->isHidden());

    // 清空后状态机必须回到空闲：禁用/启用与再次拾取都不能崩。
    grid.setDragEnabled(false);
    QCOMPARE(grid.dragEnabled(), false);
}

void TestDragGridWidget::mouseDrag_edgeAutoScrollMovesViewport()
{
    // 回归测试：鼠标停在视口底边内时，定时器驱动的边缘自动滚动必须推进滚动条。
    // 这是唯一依赖真实光标位置的分支（autoScroll() 读 QCursor::pos()），
    // 此前没有任何测试覆盖，只有"键盘拖拽不滚动"的反向断言。
    QScrollArea scrollArea;
    auto *grid = new DragGridWidget;
    scrollArea.setWidget(grid);
    scrollArea.setWidgetResizable(true);
    scrollArea.resize(300, 280);
    scrollArea.show();
    QVERIFY(QTest::qWaitForWindowExposed(&scrollArea));

    grid->setColumnCount(3);
    grid->setMinimumCellSize(QSize(100, 100));
    grid->setAnimationDuration(0);
    grid->setDragEnabled(true);
    // 布局最小高度（4 行 × 100）大于视口，保证出现垂直滚动范围。
    for (int index = 0; index < 12; ++index) {
        grid->addWidget(createItem(QStringLiteral("item%1").arg(index)));
    }
    grid->layout()->activate();
    QCoreApplication::processEvents();

    auto *vBar = scrollArea.verticalScrollBar();
    QVERIFY(vBar->maximum() > 0);
    vBar->setValue(0);

    const QPoint pressPos = grid->widgets().first()->geometry().center();
    beginMouseDrag(grid, pressPos, pressPos + QPoint(20, 0));
    QVERIFY(grid->findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 光标落在视口底边以内 4px：处于默认 autoScrollMargin(40) 区域内，
    // 且远离上/左边缘，只会产生向下的滚动。
    QWidget *viewport = scrollArea.viewport();
    QCursor::setPos(viewport->mapToGlobal(QPoint(viewport->width() / 2,
                                                 viewport->height() - 4)));
    const int valueBeforeWait = vBar->value();

    QTest::qWait(120); // 自动滚动定时器间隔 16ms，足够跑若干拍
    QCoreApplication::processEvents();
    const int valueAfterWait = vBar->value();

    // 先收尾再断言：避免失败时把鼠标抓取与定时器留给后续用例。
    grid->setDragEnabled(false);
    QCursor::setPos(QPoint(0, 0));
    QCoreApplication::processEvents();

    QVERIFY(valueAfterWait > valueBeforeWait);
}

void TestDragGridWidget::emptyGrid_keepsHeightForEmptyState()
{
    // 回归测试：空网格在普通布局里必须拿到建议高度，否则空状态提示不可见。
    QWidget window;
    auto *layout = new QVBoxLayout(&window);
    auto *grid = new DragGridWidget;
    layout->addWidget(grid);
    window.resize(400, 300);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QCoreApplication::processEvents();

    auto *label = grid->findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(label);
    QVERIFY(grid->height() > 0);
    QVERIFY(label->geometry().isValid());
    QVERIFY(label->height() > 0);
}

void TestDragGridWidget::widgetAtAndIndexOf_trackWidgetOrder()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);

    QCOMPARE(grid.widgetAt(0), first);
    QCOMPARE(grid.widgetAt(1), second);
    QVERIFY(!grid.widgetAt(-1));
    QVERIFY(!grid.widgetAt(2));

    QCOMPARE(grid.indexOf(first), 0);
    QCOMPARE(grid.indexOf(second), 1);
    QCOMPARE(grid.indexOf(nullptr), -1);

    QWidget stranger;
    QCOMPARE(grid.indexOf(&stranger), -1);

    QVERIFY(grid.moveWidget(0, 1));
    QCOMPARE(grid.widgetAt(0), second);
    QCOMPARE(grid.indexOf(first), 1);
}

void TestDragGridWidget::moveWidget_reordersAndEmits()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);

    QSignalSpy movedSpy(&grid, &DragGridWidget::itemMoved);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    QVERIFY(grid.moveWidget(0, 2));
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("first")}));
    QCOMPARE(movedSpy.count(), 1);
    QCOMPARE(orderSpy.count(), 1);
    QCOMPARE(movedSpy.first().at(0).toInt(), 0);
    QCOMPARE(movedSpy.first().at(1).toInt(), 2);

    // 位置未变与索引越界都不移动，也不发信号：越界不做静默收敛，
    // 否则调用方的索引 bug 会退化成"移动到末尾"。
    QVERIFY(!grid.moveWidget(0, 0));
    QVERIFY(!grid.moveWidget(-1, 1));
    QVERIFY(!grid.moveWidget(0, 3));
    QVERIFY(!grid.moveWidget(3, 0));
    QCOMPARE(movedSpy.count(), 1);
    QCOMPARE(orderSpy.count(), 1);
}

void TestDragGridWidget::moveWidget_skipsNonWidgetItems()
{
    // 回归测试：moveWidget() 的参数是 widgets() 顺序，内部必须换算成布局索引，
    // 否则存在 spacer 时会移动错对象。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);

    grid.layout()->addItem(new QSpacerItem(10, 10));
    QCOMPARE(grid.count(), 4);
    QCOMPARE(grid.widgets().size(), 3);

    QVERIFY(grid.moveWidget(0, 2));
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("first")}));
}

void TestDragGridWidget::moveWidget_duringDrag_cancelsDrag()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&canceledCount]() { ++canceledCount; });

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QVERIFY(grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QVERIFY(grid.moveWidget(0, 2));
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(QWidget::mouseGrabber() == nullptr);
    QVERIFY(first->isVisible());
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("first")}));
}

void TestDragGridWidget::moveWidget_canceledSlotReorders_movesOriginalCards()
{
    // 回归测试：cancelDrag() 同步发出 dragCanceled()，槽函数重排卡片后，
    // moveWidget() 必须按原卡片身份重新定位，不能沿用取消前缓存的布局索引。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    QSignalSpy movedSpy(&grid, &DragGridWidget::itemMoved);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        ++canceledCount;
        // 把 third 提到最前：second/third 的索引整体后移，取消前的索引全部过期。
        QVERIFY(grid.moveWidget(2, 0));
    });

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QVERIFY(grid.isDragging());

    // 期望：first 仍移动到 third（目标卡片）当前的槽位。
    QVERIFY(grid.moveWidget(0, 2));
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("third"),
                                                       QStringLiteral("second")}));
    // 槽函数内一次、本次调用一次；本次的索引按取消后的控件序报告：first 从 1 到 0。
    QCOMPARE(movedSpy.count(), 2);
    QCOMPARE(movedSpy.last().at(0).toInt(), 1);
    QCOMPARE(movedSpy.last().at(1).toInt(), 0);
    QCOMPARE(orderSpy.count(), 2);
}

void TestDragGridWidget::moveWidget_canceledSlotRemovesAnchor_returnsFalse()
{
    // 目标卡片在 dragCanceled() 槽里被移除：moveWidget() 必须放弃，
    // 不能用过期索引改写剩下的卡片顺序，也不能发出重排信号。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    QSignalSpy movedSpy(&grid, &DragGridWidget::itemMoved);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        grid.removeWidget(third);
        delete third;
    });

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QVERIFY(grid.isDragging());

    QVERIFY(!grid.moveWidget(0, 2));

    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second")}));
    QCOMPARE(movedSpy.count(), 0);
    QCOMPARE(orderSpy.count(), 0);
}

void TestDragGridWidget::dragSignals_reportFinishedDrag()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    int startedCount = 0;
    QWidget *startedCard = nullptr;
    int placeholderChanges = 0;
    int lastPlaceholderIndex = -1;
    int canceledCount = 0;
    int finishedCount = 0;
    QWidget *finishedCard = nullptr;
    int finishedFrom = -1;
    int finishedTo = -1;

    connect(&grid, &DragGridWidget::dragStarted, this, [&](QWidget *widget) {
        ++startedCount;
        startedCard = widget;
    });
    connect(&grid, &DragGridWidget::dragPlaceholderChanged, this, [&](int index) {
        ++placeholderChanges;
        lastPlaceholderIndex = index;
    });
    connect(&grid, &DragGridWidget::dragCanceled, this, [&canceledCount]() { ++canceledCount; });
    connect(&grid, &DragGridWidget::dragFinished, this,
            [&](QWidget *widget, int from, int to) {
                ++finishedCount;
                finishedCard = widget;
                finishedFrom = from;
                finishedTo = to;
            });

    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);

    // 原地释放（落在自己单元格左半区）：顺序不变，但 dragFinished 仍须发出。
    const QRect ownedCell = first->geometry();
    dragFromTo(&grid, ownedCell.center(),
               QPoint(ownedCell.left() + ownedCell.width() / 4, ownedCell.center().y()));

    QCOMPARE(startedCount, 1);
    QCOMPARE(startedCard, first);
    QCOMPARE(canceledCount, 0);
    QCOMPARE(finishedCount, 1);
    QCOMPARE(finishedCard, first);
    QCOMPARE(finishedFrom, finishedTo);
    QCOMPARE(orderSpy.count(), 0);
    // 悬停在自己的占位格内落点不变，因此没有 dragPlaceholderChanged：
    // 拖拽开始时的初始占位索引不算一次"变化"。
    QCOMPARE(placeholderChanges, 0);

    // 跨格释放：顺序信号与 dragFinished 都发，dragFinished 排在顺序信号之后。
    dragFromTo(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));

    QCOMPARE(startedCount, 2);
    QCOMPARE(finishedCount, 2);
    QCOMPARE(finishedCard, first);
    QCOMPARE(finishedFrom, 0);
    QCOMPARE(finishedTo, 2);
    QCOMPARE(orderSpy.count(), 1);
    QVERIFY(placeholderChanges >= 1);
    QVERIFY(lastPlaceholderIndex >= 0);
}

void TestDragGridWidget::dragSignals_reportCanceledDrag()
{
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    int startedCount = 0;
    int canceledCount = 0;
    int finishedCount = 0;
    connect(&grid, &DragGridWidget::dragStarted, this, [&startedCount](QWidget *) { ++startedCount; });
    connect(&grid, &DragGridWidget::dragCanceled, this, [&canceledCount]() { ++canceledCount; });
    connect(&grid, &DragGridWidget::dragFinished, this,
            [&finishedCount](QWidget *, int, int) { ++finishedCount; });

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(startedCount, 1);
    QCOMPARE(canceledCount, 1);
    QCOMPARE(finishedCount, 0);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::dragFinished_reportsNullWhenReorderSlotDeletesCard()
{
    // 回归测试：顺序信号的槽函数销毁被拖卡片后，dragFinished 不得再交出
    // 此前缓存的悬垂指针；应按 nullptr 通知，调用方据此跳过收尾 UI。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    int finishedCount = 0;
    QWidget *finishedCard = second;
    connect(&grid, &DragGridWidget::itemMoved, this, [&](int, int) {
        delete first; // 外部销毁，网格自动摘除布局项
    });
    connect(&grid, &DragGridWidget::dragFinished, this,
            [&](QWidget *widget, int, int) {
                ++finishedCount;
                finishedCard = widget;
            });

    dragFromTo(&grid, first->geometry().center(),
               third->geometry().center() + QPoint(60, 0));

    QCOMPARE(finishedCount, 1);
    QVERIFY(!finishedCard);
    QCOMPARE(grid.widgets().size(), 2);
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::dragHandleProvider_resolvesPerCard()
{
    // 回归测试：每卡片手柄解析器优先于全局手柄，返回 nullptr 表示整张可拖拽，
    // 且不回落到 setDragHandle()；清空解析器后回落到全局手柄。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *handle = new QLabel(QStringLiteral("handle"), first);
    handle->setObjectName(QStringLiteral("handle"));
    handle->setGeometry(0, 0, 100, 24);
    auto *globalHandle = new QLabel(QStringLiteral("globalHandle"), second);
    globalHandle->setGeometry(0, 0, 20, 20);
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.setDragHandle(globalHandle);
    globalHandle->show();

    grid.setDragHandleProvider([handle](QWidget *card) -> QWidget * {
        return card->objectName() == QStringLiteral("first") ? handle : nullptr;
    });
    QVERIFY(grid.dragHandleProvider());

    // first 的卡片主体（解析器给的手柄之外）按下：不启动拖拽。
    const QPoint bodyPress = first->mapTo(&grid, QPoint(first->width() / 2, first->height() - 10));
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, bodyPress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, bodyPress + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, bodyPress + QPoint(40, 0),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();

    // first 按解析器给出的 handle：起拖（证明没有改用全局 globalHandle）。
    const QPoint handlePress = handle->mapTo(&grid, handle->rect().center());
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, handlePress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, handlePress + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QVERIFY(first->isHidden());
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // second 解析器返回 nullptr：整张卡片可拖，不回落到全局手柄（若错误回落会被 globalHandle 拦住）。
    const QPoint secondPress = second->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, secondPress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, secondPress + QPoint(40, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 清空解析器后回落到全局手柄 globalHandle：second 主体被拒、globalHandle 可拖。
    grid.setDragHandleProvider(DragGridWidget::DragHandleProvider());
    QVERIFY(!grid.dragHandleProvider());
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, secondPress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, secondPress + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, secondPress + QPoint(40, 0), Qt::LeftButton, Qt::NoButton);

    const QPoint globalPress = globalHandle->mapTo(&grid, globalHandle->rect().center());
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, globalPress, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, globalPress + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::scrollArea_defaultsToNull()
{
    // 没有 QScrollArea 祖先时不解析出任何目标：拖拽照常工作，只是不自动滚动。
    DragGridWidget grid;
    QVERIFY(grid.scrollArea() == nullptr);
}

void TestDragGridWidget::scrollArea_resolvesFromParentChain()
{
    // 特征测试：Designer 提升控件只能传 parent，自动滚动必须能自己找到滚动区域，
    // 且解析发生在使用时而不是构造时——调用方通常是先构造网格、再交给滚动区布局。
    QScrollArea scrollArea;
    auto *content = new QWidget;
    scrollArea.setWidget(content);
    auto *contentLayout = new QVBoxLayout(content);

    auto *grid = new DragGridWidget;
    // 构造时还没有 QScrollArea 祖先。
    QVERIFY(grid->scrollArea() == nullptr);

    contentLayout->addWidget(grid);
    QCOMPARE(grid->scrollArea(), &scrollArea);
}

void TestDragGridWidget::setScrollArea_overridesParentChain()
{
    QScrollArea enclosing;
    auto *grid = new DragGridWidget;
    enclosing.setWidget(grid);
    QCOMPARE(grid->scrollArea(), &enclosing);

    // 显式设置的滚动区域优先于父级链。
    QScrollArea explicitTarget;
    grid->setScrollArea(&explicitTarget);
    QCOMPARE(grid->scrollArea(), &explicitTarget);

    // 传 nullptr 是"主动关闭"，不是"恢复自动解析"：两者在接入语义上必须能区分，
    // 否则想关掉自动滚动的项目只能靠给滚动区改名来规避。
    grid->setScrollArea(nullptr);
    QVERIFY(grid->scrollArea() == nullptr);
}

void TestDragGridWidget::spaceOnCardSlider_doesNotStartDrag()
{
    // 特征测试：焦点在卡片内滑块上时，Space 不得拾取卡片。
    // 滑块不消费 Space，按键会沿父链传播；豁免若只写在事件过滤器里，
    // 传播到卡片/网格时 watched 已不是滑块，仍会误触发键盘拖拽。
    DragGridWidget grid;
    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("card"));
    card->setMinimumSize(100, 100);
    card->resize(100, 100);
    auto *cardLayout = new QVBoxLayout(card);
    auto *slider = new QSlider(Qt::Horizontal, card);
    cardLayout->addWidget(slider);

    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, card, second);
    grid.setDragEnabled(true);
    grid.activateWindow();

    slider->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(slider));

    int startedCount = 0;
    connect(&grid, &DragGridWidget::dragStarted, this, [&startedCount](QWidget *) {
        ++startedCount;
    });

    // 模拟从滑块沿父链传播出来的 Space：过滤器在卡片上执行，焦点仍停在滑块。
    QKeyEvent spacePress(QEvent::KeyPress, Qt::Key_Space, Qt::NoModifier);
    QCoreApplication::sendEvent(card, &spacePress);
    QCoreApplication::processEvents();

    QCOMPARE(startedCount, 0);
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::layoutAddedWidget_usesManagedWiring()
{
    // 回归测试：直接经 QLayout::addWidget() 入队的卡片也必须接上容器层接线，
    // 否则卡片内按钮会吞掉 Space、外部销毁后空状态也不会刷新。
    DragGridWidget grid;
    grid.setColumnCount(1);
    grid.setMinimumCellSize(QSize(120, 120));
    grid.setAnimationDuration(0);
    grid.resize(180, 180);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));

    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("layoutCard"));
    auto *cardLayout = new QVBoxLayout(card);
    auto *button = new QPushButton(QStringLiteral("close"), card);
    cardLayout->addWidget(button);

    grid.layout()->addWidget(card);
    grid.layout()->activate();
    QCoreApplication::processEvents();
    QCOMPARE(grid.widgets().size(), 1);
    QVERIFY(card->isVisible());

    grid.setDragEnabled(true);
    grid.activateWindow();
    button->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(button));

    int startedCount = 0;
    connect(&grid, &DragGridWidget::dragStarted, this, [&startedCount](QWidget *) {
        ++startedCount;
    });
    QTest::keyClick(button, Qt::Key_Space);
    QCoreApplication::processEvents();
    QCOMPARE(startedCount, 1);
    QVERIFY(grid.isDragging());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());

    // destroyed 回调同样生效：外部销毁最后一张卡片后空状态立即出现。
    delete card;
    QCoreApplication::processEvents();
    auto *emptyLabel = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(emptyLabel);
    QVERIFY(emptyLabel->isVisible());
}

void TestDragGridWidget::layoutAddedWidget_viaDirectAddItem_reparentsAndWires()
{
    // 回归测试：直接 QLayout::addItem(new QWidgetItem(w)) 入队的卡片必须成为
    // 网格子控件并接上容器层接线。修复前只接管生命周期、不给父对象：
    // parentWidget() 为空，show() 会把它显示成独立窗口，销毁后空状态不刷新。
    DragGridWidget grid;
    grid.setColumnCount(1);
    grid.setMinimumCellSize(QSize(120, 120));
    grid.setAnimationDuration(0);
    grid.resize(180, 180);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));

    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("directCard"));
    grid.layout()->addItem(new QWidgetItem(card));
    grid.layout()->activate();
    QCoreApplication::processEvents();

    QCOMPARE(card->parentWidget(), static_cast<QWidget *>(&grid));
    QCOMPARE(grid.widgets().size(), 1);
    QCOMPARE(grid.indexOf(card), 0);
    QVERIFY(card->isVisible());

    // 生命周期接线不变：外部销毁后布局项摘除，空状态立即出现。
    delete card;
    QCoreApplication::processEvents();
    QCOMPARE(grid.widgetCount(), 0);
    auto *emptyLabel = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(emptyLabel);
    QVERIFY(!emptyLabel->isHidden());
}

void TestDragGridWidget::layoutAddedWidget_destroyedDuringDrag_cleansUp()
{
    // 回归测试：拖拽中直接销毁经 layout()->addWidget() 加入的卡片，
    // 必须静默结束拖拽；此前没有 destroyed 接线，松手会解引用悬垂指针。
    DragGridWidget grid;
    grid.setColumnCount(2);
    grid.setMinimumCellSize(QSize(100, 100));
    grid.setAnimationDuration(0);
    grid.resize(260, 140);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));

    auto *managed = createItem(QStringLiteral("managed"));
    grid.addWidget(managed);

    auto *direct = createItem(QStringLiteral("direct"));
    grid.layout()->addWidget(direct);
    grid.layout()->activate();
    QCoreApplication::processEvents();
    QVERIFY(direct->isVisible());
    grid.setDragEnabled(true);

    const QPoint pressPos = direct->geometry().center();
    beginMouseDrag(&grid, pressPos, pressPos + QPoint(20, 0));
    QVERIFY(grid.isDragging());

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&canceledCount]() {
        ++canceledCount;
    });

    delete direct;
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(!grid.isDragging());
    QCOMPARE(canceledCount, 0); // 外部销毁按公开契约静默清理
    QCOMPARE(grid.widgets().size(), 1);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 松手不得再触碰已销毁对象。
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, pressPos, Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QCOMPARE(grid.widgets().size(), 1);
}

void TestDragGridWidget::layoutDirectTakeAt_cleansWiringAndEmptyState()
{
    // 回归测试：宿主直接经 layout()->takeAt() 摘走卡片时，容器层必须同步
    // 卸载接线并刷新空状态。修复前摘除后的卡片仍是网格子控件且保留按键
    // 过滤器，空状态也不会出现。
    DragGridWidget grid;
    grid.setColumnCount(1);
    grid.setMinimumCellSize(QSize(120, 120));
    grid.setAnimationDuration(0);
    grid.resize(180, 180);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));

    auto *card = createItem(QStringLiteral("card"));
    grid.addWidget(card);
    grid.layout()->activate();
    QCoreApplication::processEvents();

    QLayoutItem *item = grid.layout()->takeAt(0);
    QVERIFY(item);
    delete item;
    QCoreApplication::processEvents();

    QCOMPARE(grid.widgetCount(), 0);
    auto *emptyLabel = grid.findChild<QLabel *>(QStringLiteral("GridEmptyState"));
    QVERIFY(emptyLabel);
    QVERIFY(!emptyLabel->isHidden());

    // 摘除后的卡片仍是网格子控件，但已不受管控：销毁它不得再回调网格状态。
    delete card;
    QCoreApplication::processEvents();
    QCOMPARE(grid.widgetCount(), 0);
}

void TestDragGridWidget::layoutDirectTakeAt_otherCardDuringDrag_ignoresKeys()
{
    // 回归测试：拖拽中宿主直接 takeAt() 摘走另一张卡片时，摘除后的卡片子树
    // 必须立即失去按键过滤器。用自带方向键语义的滑块验证：过滤器若残留，
    // 网格会先截获 Key_Right 去移动占位符；清理后按键由滑块自己消费。
    DragGridWidget grid;
    grid.setColumnCount(4);
    grid.setMinimumCellSize(QSize(100, 100));
    grid.setAnimationDuration(0);
    grid.resize(460, 140);
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));

    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *fourth = createItem(QStringLiteral("fourth"));

    auto *third = new QWidget;
    third->setObjectName(QStringLiteral("third"));
    third->setMinimumSize(100, 100);
    third->resize(100, 100);
    auto *thirdLayout = new QVBoxLayout(third);
    auto *slider = new QSlider(Qt::Horizontal, third);
    slider->setRange(0, 10);
    thirdLayout->addWidget(slider);

    grid.addWidget(first);
    grid.addWidget(second);
    grid.addWidget(third);
    grid.addWidget(fourth);
    grid.layout()->activate();
    QCoreApplication::processEvents();
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.isDragging());

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QLayoutItem *item = layout->takeAt(layout->indexOf(third));
    QVERIFY(item);
    delete item;
    QCoreApplication::processEvents();
    QCOMPARE(grid.widgetCount(), 3);

    // 固定占位符在 0，保证右移是有效移动：过滤器若残留，按键会真的移动它。
    layout->setPlaceholderIndex(0);
    layout->activate();
    const int placeholderBefore = layout->placeholderIndex();
    const int sliderValueBefore = slider->value();
    QSignalSpy placeholderSpy(&grid, &DragGridWidget::dragPlaceholderChanged);

    QKeyEvent rightPress(QEvent::KeyPress, Qt::Key_Right, Qt::NoModifier);
    QCoreApplication::sendEvent(slider, &rightPress);
    QCoreApplication::processEvents();

    QCOMPARE(placeholderSpy.count(), 0);
    QCOMPARE(layout->placeholderIndex(), placeholderBefore);
    QCOMPARE(slider->value(), sliderValueBefore + 1);

    // 网格自身的拖拽不受摘除影响，仍可正常取消收尾。
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::layoutDirectTakeAt_draggedCard_cancelsDrag()
{
    // 回归测试：宿主直接 takeAt() 摘走正在拖拽的卡片时，必须按取消收尾：
    // 临时占位顺序不提交、卡片恢复显示、镜像与抓取全部清理。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.isDragging());

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&canceledCount]() {
        ++canceledCount;
    });

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QLayoutItem *item = layout->takeAt(layout->indexOf(first));
    QVERIFY(item);
    delete item;
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QCOMPARE(grid.widgetCount(), 1);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(QWidget::mouseGrabber() == nullptr);

    // 状态已复位：剩余卡片仍可正常拾取与取消。
    grid.activateWindow();
    second->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(second->isVisible());
}

void TestDragGridWidget::crossGridTransfer_cancelsSourceDragAndWiresTarget()
{
    // 回归测试：拖拽中把卡片加入另一个网格（跨网格转移）会经
    // QLayout::addChildWidget() 把卡片从源布局自动摘除。源网格必须按取消
    // 收尾，目标网格必须完成接线（归属、可见性、键盘拾取）。
    DragGridWidget source;
    auto *mover = createItem(QStringLiteral("mover"));
    auto *stayer = createItem(QStringLiteral("stayer"));
    prepareGrid(&source, mover, stayer);
    source.setDragEnabled(true);

    DragGridWidget target;
    target.setColumnCount(1);
    target.setMinimumCellSize(QSize(120, 120));
    target.setAnimationDuration(0);
    target.setDragEnabled(true);
    target.resize(180, 180);
    target.show();
    QVERIFY(QTest::qWaitForWindowExposed(&target));

    beginMouseDrag(&source, mover->geometry().center(), stayer->geometry().center());
    QVERIFY(source.isDragging());

    int canceledCount = 0;
    connect(&source, &DragGridWidget::dragCanceled, this, [&canceledCount]() {
        ++canceledCount;
    });

    target.addWidget(mover);

    // 内部状态同步收尾，但对外的 dragCanceled 离开 Qt 转移调用栈后才发出：
    // 槽函数若销毁卡片，Qt 的 addChildWidget() 返回后不得再访问该对象。
    QVERIFY(!source.isDragging());
    QCOMPARE(canceledCount, 0);
    QCOMPARE(mover->parentWidget(), static_cast<QWidget *>(&target));
    QCOMPARE(target.indexOf(mover), 0);

    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QCOMPARE(source.indexOf(mover), -1);
    QCOMPARE(source.widgetCount(), 1);
    QVERIFY(!source.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QVERIFY(mover->isVisible());

    target.activateWindow();
    mover->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(mover));
    QTest::keyClick(&target, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(target.isDragging());
    QTest::keyClick(&target, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!target.isDragging());
    QVERIFY(mover->isVisible());
}

void TestDragGridWidget::crossGridTransfer_cancelSlotDeletesCard_doesNotCrash()
{
    // 回归测试：跨网格转移期间的 dragCanceled 必须离开 Qt 的转移调用栈。
    // 修复前它在 QLayout::addChildWidget() 内部同步发出，槽函数销毁卡片后
    // Qt 返回仍继续访问已释放对象，独立复现即 SIGSEGV。
    DragGridWidget source;
    auto *mover = createItem(QStringLiteral("mover"));
    auto *stayer = createItem(QStringLiteral("stayer"));
    prepareGrid(&source, mover, stayer);
    source.setDragEnabled(true);

    DragGridWidget target;
    target.setColumnCount(1);
    target.setMinimumCellSize(QSize(120, 120));
    target.setAnimationDuration(0);
    target.resize(180, 180);
    target.show();
    QVERIFY(QTest::qWaitForWindowExposed(&target));

    beginMouseDrag(&source, mover->geometry().center(), stayer->geometry().center());
    QVERIFY(source.isDragging());

    QPointer<QWidget> card(mover);
    int canceledCount = 0;
    connect(&source, &DragGridWidget::dragCanceled, this, [&]() {
        ++canceledCount;
        delete card.data(); // 业务槽：取消即清理旧控件
    });

    target.addWidget(mover);

    // 转移已完成且未崩溃：卡片归目标网格所有，取消通知仍在队列里。
    QCOMPARE(canceledCount, 0);
    QVERIFY(!source.isDragging());
    QCOMPARE(target.indexOf(mover), 0);

    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QVERIFY(!card);
    QCOMPARE(target.widgetCount(), 0);
    QCOMPARE(source.widgetCount(), 1);
}

void TestDragGridWidget::cancelDrag_placeholderHideSlotDeletesCard_doesNotCrash()
{
    // 回归测试：cleanupDragUi() 同步隐藏占位符并派发 Hide 事件，处理器可能在
    // 此时销毁被拖卡片；取消收尾不得再对已释放卡片 show()/setFocus()。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.isDragging());

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(placeholder->isVisible());

    QPointer<QWidget> card(first);
    OneShotEventHook hideHook(QEvent::Hide);
    hideHook.callback = [&card]() { delete card.data(); };
    placeholder->installEventFilter(&hideHook);

    // 关闭拖拽走公开路径同步取消。
    grid.setDragEnabled(false);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(!grid.isDragging());
    QVERIFY(!card);
    QCOMPARE(grid.widgetCount(), 1);
}

void TestDragGridWidget::crossGridTransfer_thenReAddSameCard_keepsWiring()
{
    // 回归测试：跨网格转移后把同一张卡片再加回源网格，双方接线必须干净：
    // 源网格重新接管按键过滤器，目标网格彻底放手，键盘拾取仍然可用。
    DragGridWidget source;
    auto *mover = createItem(QStringLiteral("mover"));
    auto *stayer = createItem(QStringLiteral("stayer"));
    prepareGrid(&source, mover, stayer);
    source.setDragEnabled(true);

    DragGridWidget target;
    target.setColumnCount(1);
    target.setMinimumCellSize(QSize(120, 120));
    target.setAnimationDuration(0);
    target.resize(180, 180);
    target.show();
    QVERIFY(QTest::qWaitForWindowExposed(&target));

    beginMouseDrag(&source, mover->geometry().center(), stayer->geometry().center());
    QVERIFY(source.isDragging());

    target.addWidget(mover);
    QCoreApplication::processEvents(); // 递延取消送达
    QCOMPARE(target.indexOf(mover), 0);

    source.addWidget(mover);
    QCoreApplication::processEvents();

    QCOMPARE(source.widgetCount(), 2);
    QCOMPARE(source.indexOf(mover), 1); // stayer 在前，mover 追加到末尾
    QCOMPARE(target.widgetCount(), 0);
    QCOMPARE(mover->parentWidget(), static_cast<QWidget *>(&source));
    QVERIFY(mover->isVisible());

    source.activateWindow();
    mover->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(mover));
    QTest::keyClick(&source, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(source.isDragging());
    QTest::keyClick(&source, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!source.isDragging());
    QVERIFY(mover->isVisible());
}

void TestDragGridWidget::hideDuringDrag_cancelsDrag()
{
    // 回归测试：拖拽中容器被隐藏后收不到鼠标释放，必须按取消收尾，
    // 否则卡片会一直保持隐藏、占位符残留。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.isDragging());

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&canceledCount]() {
        ++canceledCount;
    });

    grid.hide();
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QVERIFY(!grid.isDragging());
    QVERIFY(!first->isHidden());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::hideAfterPress_doesNotStartDragOnMove()
{
    // 回归测试：只按下、未越过阈值时隐藏网格，重新显示后不得凭过期按下态
    // 启动拖拽。修复前 Hide 只清理 Dragging，Pressed 滞留：开启鼠标跟踪后
    // 一个无按键的移动事件就会把卡片拖起来并隐藏。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.setMouseTracking(true);

    int startedCount = 0;
    connect(&grid, &DragGridWidget::dragStarted, this, [&startedCount](QWidget *) {
        ++startedCount;
    });

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);

    grid.hide();
    QCoreApplication::processEvents();
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));
    QCoreApplication::processEvents();

    // 无按键的移动事件：Hide 已清掉按下态，这里不得启动拖拽。
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QCOMPARE(startedCount, 0);
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 释放事件丢失但未经 Hide 的场景：移动事件自身的按键状态是唯一真值，
    // 同样不得按过期按下态启动拖拽。
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QCOMPARE(startedCount, 0);
    QVERIFY(!grid.isDragging());

    // 状态已复位：真实的左键拖拽仍要正常工作。
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QCOMPARE(startedCount, 1);
    QVERIFY(grid.isDragging());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::dragStart_focusOutRemovesCard_abortsWithoutDragging()
{
    // 回归测试：clearFocus() 在拖拽启动途中同步派发 FocusOut，业务槽函数
    // 移出（延迟删除）卡片。修复前启动流程继续执行：卡片被隐藏、拖拽态指向
    // 已摘除对象，destroyed 回调又已断开，deleteLater 之后即成为悬垂指针。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    OneShotEventHook focusOutHook(QEvent::FocusOut);
    QPointer<QWidget> firstGuard(first);
    focusOutHook.callback = [&grid, first]() { grid.deleteWidget(first); };
    first->installEventFilter(&focusOutHook);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!grid.isDragging());
    QCOMPARE(grid.widgetCount(), 1);
    QVERIFY(firstGuard.isNull());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::dragStart_focusOutDisablesDrag_keepsCardVisible()
{
    // clearFocus() 槽函数禁用拖拽：启动必须中止，且卡片不得停留在隐藏状态。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    OneShotEventHook focusOutHook(QEvent::FocusOut);
    focusOutHook.callback = [&grid]() { grid.setDragEnabled(false); };
    first->installEventFilter(&focusOutHook);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.dragEnabled());
    QCOMPARE(grid.widgetCount(), 2);
    QVERIFY(first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::dragStart_hideEventRemovesCard_abortsSafely()
{
    // hide() 同样同步派发事件：卡片在自己的 Hide 事件里被移出网格，启动
    // 必须在 hide() 之后重新核对，不能带着已摘除的卡片进入 Dragging。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    OneShotEventHook hideHook(QEvent::Hide);
    hideHook.callback = [&grid, first]() { grid.removeWidget(first); };
    first->installEventFilter(&hideHook);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!grid.isDragging());
    QCOMPARE(grid.widgetCount(), 1);
    QVERIFY(!first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // removeWidget() 已把所有权交回调用方。
    delete first;
}

void TestDragGridWidget::windowMousePress_onCardChild_startsDrag()
{
    // 回归测试：鼠标事件按真实窗口系统路径派发——命中卡片子控件后沿父链
    // 传播，网格在自己的坐标系里收到按下。此前的鼠标用例全部直接 sendEvent
    // 给网格，子控件命中与坐标映射没有覆盖。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    auto *child = new QWidget(first);
    child->setObjectName(QStringLiteral("cardChild"));
    child->setGeometry(20, 20, 60, 60);
    child->show();
    QCoreApplication::processEvents();

    QWindow *window = grid.windowHandle();
    QVERIFY(window);

    const QPoint pressGlobal = child->mapToGlobal(child->rect().center());
    const QPoint pressInWindow = window->mapFromGlobal(pressGlobal);
    const QPoint pressInGrid = grid.mapFromGlobal(pressGlobal);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);

    // QWindow 重载走 QPA 派发：普通 QWidget 子控件默认忽略鼠标按下，事件沿
    // 父链传播到网格；网格用 childAt() 反查并按卡片坐标建立按下态。
    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, pressInWindow);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 越阈值移动（QTest::mouseMove 只挪光标不发事件，直接给网格发 move）。
    sendMouseToGrid(&grid, QEvent::MouseMove, pressInGrid + QPoint(40, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    QCOMPARE(startedSpy.count(), 1);
    QVERIFY(grid.isDragging());
    // 鼠标拖拽必须持有抓取，释放事件才不会丢失。
    QCOMPARE(QWidget::mouseGrabber(), static_cast<QWidget *>(&grid));

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, pressInGrid + QPoint(40, 0),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::windowMousePress_onCardButton_doesNotStartDrag()
{
    // 真实窗口路径上，按钮会接受并消费按下事件：它既不传播到网格，也不
    // 允许随后的移动启动拖拽——卡片内可点击控件的行为必须保持原样。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    auto *button = new QPushButton(QStringLiteral("action"), first);
    button->setGeometry(10, 10, 80, 30);
    button->show();
    QCoreApplication::processEvents();

    QWindow *window = grid.windowHandle();
    QVERIFY(window);

    const QPoint buttonGlobal = button->mapToGlobal(button->rect().center());
    const QPoint buttonInWindow = window->mapFromGlobal(buttonGlobal);
    const QPoint buttonInGrid = grid.mapFromGlobal(buttonGlobal);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    QSignalSpy clickedSpy(button, &QPushButton::clicked);

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, buttonInWindow);
    QCoreApplication::processEvents();

    // 按下被按钮消费；即使越过阈值也不得启动拖拽。
    sendMouseToGrid(&grid, QEvent::MouseMove, buttonInGrid + QPoint(40, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, buttonInWindow);
    QCoreApplication::processEvents();
    QCOMPARE(clickedSpy.count(), 1);
}

void TestDragGridWidget::dragStart_focusOutHidesGrid_abortsWithoutGrabbing()
{
    // 回归测试：clearFocus() 同步派发 FocusOut，业务槽函数把整个网格隐藏。
    // 修复前启动流程继续执行：卡片被隐藏、占位符与镜像留在已隐藏的网格里，
    // 键盘抓取还锁在这个不可见的控件上，用户既看不到提示也拿不到收尾入口。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    OneShotEventHook focusOutHook(QEvent::FocusOut);
    focusOutHook.callback = [&grid]() { grid.hide(); };
    first->installEventFilter(&focusOutHook);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QCoreApplication::processEvents();

    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!grid.isDragging());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!QWidget::mouseGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // 容器重新显示后卡片不得停留在隐藏状态。
    grid.show();
    QVERIFY(QTest::qWaitForWindowExposed(&grid));
    QCoreApplication::processEvents();
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::setDragEnabled_falseDuringDrag_cancelSlotRetriesPickup_keepsStateClean()
{
    // 回归测试：禁用拖拽必须先落标记再取消。取消会同步发 dragCanceled，
    // 而取消收尾已把焦点交回被拖卡片，槽函数里再触发一次拾取即可启动新一轮。
    // 旧实现要到函数尾部才写 m_dragEnable，这一轮启动因此被放行，随后又被
    // 尾部的无条件复位打回 Idle：卡片停在被隐藏状态、占位符与镜像残留、
    // 键盘抓取没有人再归还。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center() + QPoint(60, 0));
    QVERIFY(grid.isDragging());

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        ++canceledCount;
        QTest::keyClick(&grid, Qt::Key_Space); // 槽函数里再次尝试拾取
    });

    grid.setDragEnabled(false);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(canceledCount, 1);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.dragEnabled());
    QVERIFY(first->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(!QWidget::keyboardGrabber());

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(!placeholder->isVisible());
}

void TestDragGridWidget::layoutDirectTakeAt_draggedCard_defersVisibilityRestore()
{
    // 回归测试：摘除被拖拽卡片时可能正处于 Qt 的 QLayout::addChildWidget()
    // 内部（跨网格转移）。源网格不得在这条调用栈里 show()/setFocus() 一张
    // 正在改父的卡片：可见性与焦点归新宿主决定。重显必须排到调用栈之外。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.isDragging());

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QLayoutItem *item = layout->takeAt(layout->indexOf(first));
    QVERIFY(item);
    delete item;

    // 摘除栈内保持拖拽时的隐藏状态。
    QVERIFY(first->isHidden());
    QVERIFY(!grid.isDragging());

    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    // 卡片仍归本网格：排队动作把它恢复显示。
    QCOMPARE(first->parentWidget(), static_cast<QWidget *>(&grid));
    QVERIFY(first->isVisible());
    QCOMPARE(grid.widgetCount(), 1);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::keyboardDrag_placeholderSlotInsertsCard_keepsGhostAligned()
{
    // 回归测试：dragPlaceholderChanged 的槽函数插入卡片后，布局会重新换算
    // 占位索引。镜像必须按布局当前的占位索引定位；修复前按本次按键算出的
    // 旧索引定位，镜像与占位符会错开一格。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(ghost);
    QVERIFY(placeholder);

    int placeholderChanges = 0;
    connect(&grid, &DragGridWidget::dragPlaceholderChanged, this, [&](int) {
        if (placeholderChanges++ > 0) {
            return;
        }
        // 插在占位槽之前：布局把占位索引整体右移一格。
        grid.insertWidget(0, createItem(QStringLiteral("inserted")));
    });

    QTest::keyClick(&grid, Qt::Key_Right);
    QCoreApplication::processEvents();

    QVERIFY(grid.isDragging());
    QVERIFY(placeholder->isVisible());
    QCOMPARE(grid.indexOf(first), 1);
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::keyboardDrag_spacerRemoval_refreshesPlaceholder()
{
    // 回归测试：spacer 等非控件项的摘除不经过容器层任何 setter，只让
    // QLayout::invalidate() 给宿主投递 LayoutRequest。拖拽中必须在这个统一
    // 入口重算占位符与镜像，否则落点提示会停在旧槽位，直到下一次方向键。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    layout->addItem(new QSpacerItem(20, 20)); // 先追加到末尾
    QVERIFY(layout->moveItem(layout->count() - 1, 0)); // 再挪到最前
    layout->activate();
    QCoreApplication::processEvents();

    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());

    auto *ghost = grid.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(ghost);
    QVERIFY(placeholder);
    QVERIFY(placeholder->isVisible());
    const QRect rectBefore = placeholder->geometry();

    // 摘掉占位槽之前的 spacer：占位槽左移一格，占位符与镜像都必须跟着刷新。
    QLayoutItem *item = layout->takeAt(0);
    QVERIFY(item);
    delete item;
    QCoreApplication::processEvents();

    QVERIFY(grid.isDragging());
    QVERIFY(placeholder->isVisible());
    QVERIFY(placeholder->geometry() != rectBefore);
    QCOMPARE(ghost->geometry().center(), placeholder->geometry().center());

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::removeWidget_keepsBusinessDestroyedConnection()
{
    // 回归测试：摘除路径只应断开本组件自己建立的 destroyed 回调。按接收者
    // 全断会顺手删掉业务层以本网格为 receiver 的连接，卡片销毁后业务收不到通知。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);

    int businessCalls = 0;
    QObject::connect(first, &QObject::destroyed, &grid, [&businessCalls]() {
        ++businessCalls;
    });

    grid.removeWidget(first);
    delete first;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QCOMPARE(businessCalls, 1);
    QCOMPARE(grid.widgetCount(), 1);
}

void TestDragGridWidget::moveWidget_canceledSlotRetriesPickup_preservesNewDrag()
{
    // 回归测试：moveWidget() 取消拖拽后不能无条件复位状态。dragCanceled() 槽函数
    // 再次拾取（取消收尾已把焦点交回卡片）会真实开始新一轮拖拽；旧实现随后
    // resetToIdle() 把它打回空闲，卡片停在被隐藏状态、占位符可见、键盘抓取
    // 无人归还。现在保留新拖拽并返回 false，不改动顺序。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);
    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        ++canceledCount;
        if (canceledCount == 1) {
            QTest::keyClick(&grid, Qt::Key_Space); // 第一次取消时再次拾取
        }
    });

    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QVERIFY(grid.isDragging());
    QCOMPARE(startedSpy.count(), 1);

    QVERIFY(!grid.moveWidget(0, 2));
    QCoreApplication::processEvents();

    QCOMPARE(canceledCount, 1);
    QCOMPARE(startedSpy.count(), 2); // 槽里的再次拾取成功
    QCOMPARE(orderSpy.count(), 0);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("first"),
                                                       QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    // 新拖拽保持完整：卡片仍被拾起，键盘抓取仍由网格持有。
    QVERIFY(grid.isDragging());
    QVERIFY(first->isHidden());
    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&grid));

    // 新拖拽仍可正常收尾。
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCOMPARE(canceledCount, 2);
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(!placeholder->isVisible());
}

void TestDragGridWidget::clear_canceledSlotRetriesPickup_cleansNewDrag()
{
    // 回归测试：clear() 同样不能把 dragCanceled() 槽里开始的新拖拽复位成空闲。
    // 旧实现随后清空布局项时状态已是 Idle，widgetRemoved 路径不再取消新拖拽，
    // 镜像留在界面上、键盘抓取无人释放。现在新拖拽保留到摘除路径经
    // widgetRemoved 正常收尾。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    QPointer<QWidget> firstGuard(first);
    QPointer<QWidget> secondGuard(second);

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        ++canceledCount;
        if (canceledCount == 1) {
            QTest::keyClick(&grid, Qt::Key_Space);
        }
    });

    beginMouseDrag(&grid, first->geometry().center(), second->geometry().center());
    QVERIFY(grid.isDragging());

    grid.clear();
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();

    // 第一次来自 clear() 的取消，第二次来自摘除被重新拾起卡片时的排队通知。
    QCOMPARE(canceledCount, 2);
    QVERIFY(!grid.isDragging());
    QCOMPARE(grid.widgetCount(), 0);
    QVERIFY(!firstGuard);
    QVERIFY(!secondGuard);
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(!placeholder->isVisible());
}

void TestDragGridWidget::mousePress_onEmptyAreaAfterStalePress_clearsPressedState()
{
    // 回归测试：释放事件丢失后状态停在 Pressed。再次按在空白区域（childAt 为空）
    // 时旧实现不清按下态就返回，过期目标与坐标保留；随后带左键的移动会把旧卡片
    // 拖起来。现在非拖拽的按下态在鼠标按下入口先清回空闲。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    const QPoint emptyPoint(180, 130);
    QVERIFY(!grid.childAt(emptyPoint));

    grid.activateWindow();
    QCoreApplication::processEvents();

    // 卡片上按下但不释放：状态进入 Pressed。
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, first->geometry().center(),
                    Qt::LeftButton, Qt::LeftButton);
    // 再次按到空白区域，随后带左键移动到远处。
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, emptyPoint,
                    Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, emptyPoint + QPoint(20, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::dragStart_hideEventRemovesEarlierCard_keepsPlaceholderSlot()
{
    // 回归测试：hide() 同步派发 Hide 事件，卡片的 Hide 处理器移除排在被拖卡片
    // 之前的卡片后，被拖卡片的布局索引已经前移。旧实现仍按 hide() 之前的索引
    // 设置占位符，占位符落到被拖卡片原槽位的后一格，直接 Enter 落位会把顺序
    // 错误地交换成 [third, second]。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    grid.activateWindow();
    second->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(second));

    OneShotEventHook hideHook(QEvent::Hide);
    hideHook.callback = [&grid, first]() { grid.removeWidget(first); };
    second->installEventFilter(&hideHook);

    QSignalSpy orderSpy(&grid, &DragGridWidget::orderChanged);
    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third")}));

    // 被拖卡片此时位于 widgets() 首位，占位符必须跟着它停在第 0 槽。
    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QCOMPARE(layout->placeholderIndex(), 0);

    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(!grid.isDragging());
    QCOMPARE(orderSpy.count(), 0);
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"),
                                                       QStringLiteral("third")}));
    QVERIFY(second->isVisible());

    // removeWidget() 已把所有权交回调用方。
    delete first;
}

void TestDragGridWidget::dragStart_hideEventStartsAnotherDrag_mouseMovePreservesIt()
{
    // 回归测试：拖拽启动的 Hide 处理器重入发起另一张卡片的鼠标拖拽后，
    // 外层 startDragOperation() 回滚返回 false；mouseMoveEvent 不能无条件
    // resetToIdle()，否则会把内层新拖拽打回空闲，留下隐藏卡片、占位符、镜像
    // 与无人归还的键盘抓取。键盘启动路径不重置状态，只有鼠标启动有这条缺口。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    QCoreApplication::processEvents();

    OneShotEventHook hideHook(QEvent::Hide);
    hideHook.callback = [&grid, second]() {
        const QPoint pressPos = second->geometry().center();
        sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos,
                        Qt::LeftButton, Qt::LeftButton);
        sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0),
                        Qt::NoButton, Qt::LeftButton);
    };
    first->installEventFilter(&hideHook);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos,
                    Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    // 内层拖拽（second）必须完整保留：外层卡片已恢复可见，内层卡片仍被拾起。
    QVERIFY(grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(second->isHidden());
    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&grid));
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(placeholder->isVisible());

    // 新拖拽仍可正常取消收尾。
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(second->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!placeholder->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::keyboardDrag_pendingCancelSlotStartsNewDrag_preservesIt()
{
    // 回归测试：跨网格转移会排队一条 dragCanceled。下一次拖拽启动前先补发它，
    // 而该信号的槽函数可能再次拾取并真正开启新一轮拖拽。旧实现补发后继续
    // 启动，覆盖新拖拽的 m_draggedWidget、镜像与占位符，原被拾起卡片留在隐藏
    // 状态且永远收不到收尾。现在补发后若已处于拖拽中，本次启动直接放弃。
    DragGridWidget source;
    auto *mover = createItem(QStringLiteral("mover"));
    auto *stayer = createItem(QStringLiteral("stayer"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&source, mover, stayer, third);
    source.setDragEnabled(true);

    DragGridWidget target;
    target.setColumnCount(1);
    target.setMinimumCellSize(QSize(120, 120));
    target.setAnimationDuration(0);
    target.resize(180, 180);
    target.show();
    QVERIFY(QTest::qWaitForWindowExposed(&target));

    beginMouseDrag(&source, mover->geometry().center(), stayer->geometry().center());
    QVERIFY(source.isDragging());

    QSignalSpy startedSpy(&source, &DragGridWidget::dragStarted);
    int canceledCount = 0;
    connect(&source, &DragGridWidget::dragCanceled, this, [&]() {
        ++canceledCount;
        if (canceledCount == 1) {
            third->setFocus();
            QTest::keyClick(&source, Qt::Key_Space); // 补发取消时再次拾取
        }
    });

    target.addWidget(mover); // 排队 dragCanceled，源网格回到空闲
    QVERIFY(!source.isDragging());
    QCOMPARE(canceledCount, 0);

    // 不处理事件循环：让随后拾取 stayer 时由 startDragOperation() 补发取消。
    stayer->setFocus();
    QTest::keyClick(&source, Qt::Key_Space);
    QCoreApplication::processEvents();

    QCOMPARE(canceledCount, 1);
    QCOMPARE(startedSpy.count(), 1); // 只有槽里拾起的 third 发出 dragStarted
    QVERIFY(source.isDragging());
    QVERIFY(third->isHidden());
    QVERIFY(stayer->isVisible());
    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&source));
    auto *placeholder = source.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QVERIFY(placeholder->isVisible());

    QTest::keyClick(&source, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!source.isDragging());
    QVERIFY(third->isVisible());
    QVERIFY(stayer->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!placeholder->isVisible());
    QVERIFY(!source.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::mousePress_cancelSlotDisablesDrag_doesNotArmPress()
{
    // 回归测试：取消旧拖拽的 dragCanceled() 槽函数可能禁用拖拽。旧实现继续
    // 用这次按下去设置 Pressed 目标，随后的左键移动会进入启动流程（创建镜像、
    // 清焦点）后才因禁用回滚。禁用期间的按下不得再武装按下态。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());

    connect(&grid, &DragGridWidget::dragCanceled, this, [&grid]() {
        grid.setDragEnabled(false);
    });

    const QPoint pressPos = second->geometry().center();
    QMouseEvent pressEvent(QEvent::MouseButtonPress, pressPos, grid.mapToGlobal(pressPos),
                           Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&grid, &pressEvent);
    // 进入 Pressed 会 accept；禁用早退交回基类不接受本次按下，直接锁定未武装按下态。
    QVERIFY(!pressEvent.isAccepted());
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.dragEnabled());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(second->isVisible());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!QWidget::mouseGrabber());
}

void TestDragGridWidget::setDragEnabled_reentrantRestoreInCancelSlot_emitsNotifyOnce()
{
    // setDragEnabled(false) 的 dragCanceled 槽内重入 setDragEnabled(true)：内层把值
    // 从 false 改回 true 已发过一次通知，外层不能再按入口请求补发一次同值信号。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));
    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());

    bool reentered = false;
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        if (!reentered) {
            reentered = true;
            grid.setDragEnabled(true);
        }
    });
    QSignalSpy enabledSpy(&grid, &DragGridWidget::dragEnabledChanged);

    grid.setDragEnabled(false);

    QVERIFY(reentered);
    QVERIFY(grid.dragEnabled());
    QVERIFY(!grid.isDragging());
    QCOMPARE(enabledSpy.count(), 1);
    QCOMPARE(enabledSpy.at(0).at(0).toBool(), true);
    QVERIFY(first->isVisible());
}

void TestDragGridWidget::setColumnCount_reentrantRestoreInResizeSlot_emitsOnceWithRestoredValue()
{
    // setColumnCount 在 emit 前调用 refreshPlaceholderAfterLayoutChange()，拖拽中会同步
    // activate() 并派发子卡片 resizeEvent：槽内重入恢复原列数并通知后，外层不得再发
    // 入口缓存的旧列数（监听方最后收到的值会与真实列数相反）。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());
    QCOMPARE(grid.columnCount(), 3);

    QSignalSpy columnSpy(&grid, &DragGridWidget::columnCountChanged);
    bool hookFired = false;
    OneShotEventHook resizeHook(QEvent::Resize);
    resizeHook.callback = [&]() {
        hookFired = true;
        grid.setColumnCount(3);
    };
    second->installEventFilter(&resizeHook);

    grid.setColumnCount(2);

    QVERIFY(hookFired);
    QCOMPARE(grid.columnCount(), 3);
    QCOMPARE(columnSpy.count(), 1);
    QCOMPARE(columnSpy.at(0).at(0).toInt(), 3);

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::setMinimumCellSize_reentrantRestoreInResizeSlot_emitsOnceWithRestoredValue()
{
    // setMinimumCellSize 与 setColumnCount 同样先同步刷新布局再 emit：重入恢复单元格
    // 尺寸时外层也只能按当前实时值判断，不得补发入口缓存的旧尺寸。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());

    QSignalSpy sizeSpy(&grid, &DragGridWidget::minimumCellSizeChanged);
    bool hookFired = false;
    OneShotEventHook resizeHook(QEvent::Resize);
    resizeHook.callback = [&]() {
        hookFired = true;
        grid.setMinimumCellSize(QSize(100, 100));
    };
    second->installEventFilter(&resizeHook);

    grid.setMinimumCellSize(QSize(130, 130));

    QVERIFY(hookFired);
    QCOMPARE(grid.minimumCellSize(), QSize(100, 100));
    QCOMPARE(sizeSpy.count(), 1);
    QCOMPARE(sizeSpy.at(0).at(0).toSize(), QSize(100, 100));

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::mousePress_emptyAreaDuringReentrantNewDrag_keepsNewDrag()
{
    // mousePressEvent 在 cancelDrag() 后若发现重入开启了新拖拽必须直接返回：
    // 按空白处不得把新拖拽 resetToIdle() 成孤儿（隐藏卡片+镜像+占位符+抓取无人归还）。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QVERIFY(grid.isDragging());
    QCOMPARE(startedSpy.count(), 1);

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [this, &grid, second, &canceledCount]() {
        ++canceledCount;
        if (canceledCount == 1) {
            second->setFocus();
            QTest::keyClick(&grid, Qt::Key_Space);
        }
    });

    const QPoint emptyPos(grid.width() / 2, grid.height() - 4);
    QVERIFY(!grid.childAt(emptyPos));
    QMouseEvent pressEvent(QEvent::MouseButtonPress, emptyPos, grid.mapToGlobal(emptyPos),
                           Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&grid, &pressEvent);

    QVERIFY(!pressEvent.isAccepted());
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QVERIFY(!first->isHidden());
    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&grid));

    // 继续带左键移动也不会因残留 Pressed 重开一轮拖拽。
    sendMouseToGrid(&grid, QEvent::MouseMove, emptyPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QCOMPARE(startedSpy.count(), 2);

    // 旧物理按下未被接受，随后的松开不得把槽内新拾取的键盘拖拽误落位。
    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, emptyPos + QPoint(40, 0),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QCOMPARE(startedSpy.count(), 2);

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(second->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QCOMPARE(canceledCount, 2);
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::mousePress_otherCardDuringReentrantNewDrag_keepsNewDrag()
{
    // 同上，但按下落在另一张可见卡片上：不得把状态覆盖成 Pressed/m_pressWidget。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    auto *third = createItem(QStringLiteral("third"));
    prepareGrid(&grid, first, second, third);
    grid.setDragEnabled(true);

    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    beginMouseDrag(&grid, first->geometry().center(), third->geometry().center());
    QVERIFY(grid.isDragging());
    QCOMPARE(startedSpy.count(), 1);

    int canceledCount = 0;
    connect(&grid, &DragGridWidget::dragCanceled, this, [this, &grid, second, &canceledCount]() {
        ++canceledCount;
        if (canceledCount == 1) {
            second->setFocus();
            QTest::keyClick(&grid, Qt::Key_Space);
        }
    });

    const QPoint pressPos = third->geometry().center();
    QMouseEvent pressEvent(QEvent::MouseButtonPress, pressPos, grid.mapToGlobal(pressPos),
                           Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&grid, &pressEvent);

    QVERIFY(!pressEvent.isAccepted());
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QVERIFY(third->isVisible());
    QCOMPARE(QWidget::keyboardGrabber(), static_cast<QWidget *>(&grid));

    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QVERIFY(third->isVisible());
    QCOMPARE(startedSpy.count(), 2);

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, pressPos + QPoint(40, 0),
                    Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QCOMPARE(startedSpy.count(), 2);

    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!grid.isDragging());
    QVERIFY(second->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QCOMPARE(canceledCount, 2);
}

void TestDragGridWidget::mouseDragStart_tailDisablesDrag_rollsBackWithoutDragging()
{
    // startDragOperation 最后一次 hide() 复查之后还有 updatePlaceholder()（show 占位符）
    // 等同步事件源。占位符 Show 处理器里禁用拖拽时不得再进入 Dragging，卡片恢复可见。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    QSignalSpy canceledSpy(&grid, &DragGridWidget::dragCanceled);

    bool hookFired = false;
    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        grid.setDragEnabled(false);
    };
    placeholder->installEventFilter(&showHook);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.dragEnabled());
    QCOMPARE(startedSpy.count(), 0);
    QCOMPARE(canceledSpy.count(), 0);
    QVERIFY(first->isVisible());
    QVERIFY(!placeholder->isVisible());
    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QCOMPARE(layout->ignoredWidget(), nullptr);
    QCOMPARE(layout->placeholderIndex(), -1);
    QVERIFY(!QWidget::mouseGrabber());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::keyboardDragStart_tailDisablesDrag_rollsBackWithoutDragging()
{
    // 键盘启动路径同样在尾部占位符 show 阶段复查禁用：不进入 Dragging、不抓鼠标键盘。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);

    bool hookFired = false;
    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        grid.setDragEnabled(false);
    };
    placeholder->installEventFilter(&showHook);

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QVERIFY(!grid.isDragging());
    QVERIFY(!grid.dragEnabled());
    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(first->isVisible());
    QVERIFY(!placeholder->isVisible());
    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    QCOMPARE(layout->ignoredWidget(), nullptr);
    QCOMPARE(layout->placeholderIndex(), -1);
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!QWidget::mouseGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::mouseDragStart_tailDeletesDraggedCard_abortsWithoutDanglingTarget()
{
    // 启动尾段（hide 复查之后）被拖卡片被外部直接 delete：清理路径必须走
    // 拖拽目标分支而不是只复位 Pressed，不得带着空 m_draggedWidget 进入 Dragging。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QPointer<QWidget> firstGuard(first);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);

    bool hookFired = false;
    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        delete first;
    };
    placeholder->installEventFilter(&showHook);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QVERIFY(!firstGuard);
    QVERIFY(!grid.isDragging());
    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!placeholder->isVisible());
    QVERIFY(!QWidget::mouseGrabber());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, pressPos + QPoint(40, 0), Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::keyboardDragStart_tailDeletesDraggedCard_abortsAndEscapeSafe()
{
    // 键盘启动时 m_dragState 尚为 Idle：被拖卡片在尾段被 delete 后旧实现把悬垂指针留在
    // m_draggedWidget 里还进入 Dragging，随后按 Escape 在 QPointer 构造处段错误。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QPointer<QWidget> firstGuard(first);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);

    bool hookFired = false;
    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        delete first;
    };
    placeholder->installEventFilter(&showHook);

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QVERIFY(!firstGuard);
    QVERIFY(!grid.isDragging());
    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!placeholder->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));

    // Escape / 禁用拖拽 / 隐藏容器都必须在干净空闲态下安全无动作。
    QTest::keyClick(&grid, Qt::Key_Escape);
    grid.setDragEnabled(false);
    grid.hide();
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::mouseDragStart_tailRemovesDraggedCard_doesNotEnterDraggingOrReshow()
{
    // 启动尾段 removeWidget(被拖卡片)：卡片已交还调用方（隐藏且无父对象），本次启动
    // 必须失败回滚；随后的鼠标释放不得再把无父卡片 show() 成顶层窗口。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);

    bool hookFired = false;
    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        grid.removeWidget(first);
    };
    placeholder->installEventFilter(&showHook);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QVERIFY(!grid.isDragging());
    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(first->isHidden());
    QVERIFY(first->parentWidget() == nullptr);
    QCOMPARE(grid.indexOf(first), -1);

    sendMouseToGrid(&grid, QEvent::MouseButtonRelease, pressPos + QPoint(40, 0), Qt::LeftButton, Qt::NoButton);
    QCoreApplication::processEvents();
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isHidden());
    QVERIFY(first->parentWidget() == nullptr);

    delete first;
}

void TestDragGridWidget::mouseDragStart_tailLayoutTakeAtDraggedCard_doesNotEnterDragging()
{
    // 启动尾段宿主直接 layout()->takeAt() 摘走被拖卡片：dragStarted 尚未发出，
    // 静默清理启动现场（不发 dragCanceled、不排队重显），状态不进入 Dragging。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);

    auto *layout = qobject_cast<YJDragGrid::DragGridLayout *>(grid.layout());
    QVERIFY(layout);
    auto *placeholder = grid.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(placeholder);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    QSignalSpy canceledSpy(&grid, &DragGridWidget::dragCanceled);

    bool hookFired = false;
    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        QLayoutItem *item = layout->takeAt(layout->indexOf(first));
        delete item;
    };
    placeholder->installEventFilter(&showHook);

    const QPoint pressPos = first->geometry().center();
    sendMouseToGrid(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
    sendMouseToGrid(&grid, QEvent::MouseMove, pressPos + QPoint(40, 0), Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    QVERIFY(hookFired);
    QVERIFY(!grid.isDragging());
    QCOMPARE(startedSpy.count(), 0);
    QCOMPARE(canceledSpy.count(), 0);
    QCOMPARE(grid.indexOf(first), -1);
    QCOMPARE(first->parentWidget(), static_cast<QWidget *>(&grid));
    QVERIFY(first->isHidden());

    // 未开始的拖拽不走摘除取消的延迟重显，卡片保持隐藏不压在补位卡片上。
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(first->isHidden());
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::dragStart_ghostCreationDeletesCard_abortsCleanly()
{
    // createDragGhost() 内 new QLabel(this) 会同步发 ChildAdded：若此时源卡片被销毁，
    // 后续定位镜像不得再解引用 source，startDragOperation 也必须复查中止。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(first));

    QPointer<QWidget> firstGuard(first);
    QSignalSpy startedSpy(&grid, &DragGridWidget::dragStarted);
    bool hookFired = false;
    OneShotEventHook childHook(QEvent::ChildAdded);
    childHook.callback = [&]() {
        hookFired = true;
        delete first;
    };
    grid.installEventFilter(&childHook);

    QTest::keyClick(&grid, Qt::Key_Space);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QVERIFY(!firstGuard);
    QVERIFY(!grid.isDragging());
    QCOMPARE(startedSpy.count(), 0);
    QVERIFY(!QWidget::keyboardGrabber());
    QVERIFY(!grid.findChild<QLabel *>(QStringLiteral("GridDragGhost")));
}

void TestDragGridWidget::cancelDrag_internalRestoreStartsPickup_cancelsBeforeNextStart()
{
    // Escape 取消时内部清理（draggedWidget->show() 等）先于 dragCanceled 执行。
    // Show 处理器里拾取 B 不得抢在 dragCanceled 之前发出 dragStarted，且 dragCanceled
    // 槽入口 isDragging() 必须为 false；收尾结束后新拾取仍正常可用。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());

    QStringList events;
    bool draggingInCanceled = true;
    bool hookFired = false;
    connect(&grid, &DragGridWidget::dragStarted, this, [&](QWidget *w) {
        events << QStringLiteral("started:") + (w ? w->objectName() : QStringLiteral("null"));
    });
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() {
        draggingInCanceled = grid.isDragging();
        events << QStringLiteral("canceled");
    });

    OneShotEventHook showHook(QEvent::Show);
    showHook.callback = [&]() {
        hookFired = true;
        second->setFocus();
        QTest::keyClick(&grid, Qt::Key_Space);
    };
    first->installEventFilter(&showHook);

    events.clear();
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(hookFired);
    QCOMPARE(events, QStringList({QStringLiteral("canceled")}));
    QVERIFY(!draggingInCanceled);
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(second->isVisible());
    QVERIFY(!QWidget::keyboardGrabber());

    // 收尾信号已发完后可正常再次拾取 second。
    second->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());
    QVERIFY(second->isHidden());
    QTest::keyClick(&grid, Qt::Key_Escape);
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::finishDrag_orderSlotStartsPickup_finishesBeforeNextStart()
{
    // 顺序信号先于 dragFinished 发出是契约，但顺序信号槽内不能插入新一轮 dragStarted：
    // dragFinished 必须先完整发出（且槽入口 isDragging()==false），之后业务才可再拾取。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();
    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());
    QTest::keyClick(&grid, Qt::Key_Right);
    QCoreApplication::processEvents();

    QStringList events;
    bool draggingInFinished = true;
    bool orderHookFired = false;
    connect(&grid, &DragGridWidget::dragStarted, this, [&](QWidget *w) {
        events << QStringLiteral("started:") + (w ? w->objectName() : QStringLiteral("null"));
    });
    connect(&grid, &DragGridWidget::itemMoved, this, [&](int, int) { events << QStringLiteral("itemMoved"); });
    connect(&grid, &DragGridWidget::orderUpdated, this, [&](const QList<QWidget *> &) {
        events << QStringLiteral("orderUpdated");
    });
    connect(&grid, &DragGridWidget::orderChanged, this, [&]() { events << QStringLiteral("orderChanged"); });
    connect(&grid, &DragGridWidget::dragFinished, this, [&](QWidget *, int, int) {
        draggingInFinished = grid.isDragging();
        events << QStringLiteral("finished");
    });
    connect(&grid, &DragGridWidget::orderChanged, this, [&]() {
        if (!orderHookFired) {
            orderHookFired = true;
            second->setFocus();
            QTest::keyClick(&grid, Qt::Key_Space);
        }
    });

    events.clear();
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    QVERIFY(orderHookFired);
    QVERIFY(!draggingInFinished);
    QCOMPARE(events, QStringList({QStringLiteral("itemMoved"), QStringLiteral("orderUpdated"),
                                  QStringLiteral("orderChanged"), QStringLiteral("finished")}));
    QVERIFY(!grid.isDragging());
    QVERIFY(first->isVisible());
    QVERIFY(second->isVisible());
    QCOMPARE(objectNames(grid.widgets()), QStringList({QStringLiteral("second"), QStringLiteral("first")}));
}

void TestDragGridWidget::isDragging_insideLifecycleSlots_matchesContract()
{
    // 头文件契约：dragStarted 槽内为 true，进入 dragFinished / dragCanceled 槽时为 false。
    DragGridWidget grid;
    auto *first = createItem(QStringLiteral("first"));
    auto *second = createItem(QStringLiteral("second"));
    prepareGrid(&grid, first, second);
    grid.setDragEnabled(true);
    grid.activateWindow();
    first->setFocus();
    QCoreApplication::processEvents();

    bool startedDragging = false;
    bool finishedDragging = true;
    bool canceledDragging = true;
    connect(&grid, &DragGridWidget::dragStarted, this, [&]() { startedDragging = grid.isDragging(); });
    connect(&grid, &DragGridWidget::dragFinished, this, [&](QWidget *, int, int) {
        finishedDragging = grid.isDragging();
    });
    connect(&grid, &DragGridWidget::dragCanceled, this, [&]() { canceledDragging = grid.isDragging(); });

    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(startedDragging);
    QVERIFY(grid.isDragging());
    QTest::keyClick(&grid, Qt::Key_Return);
    QCoreApplication::processEvents();
    QVERIFY(!finishedDragging);
    QVERIFY(!grid.isDragging());

    QTest::keyClick(&grid, Qt::Key_Space);
    QVERIFY(grid.isDragging());
    QTest::keyClick(&grid, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QVERIFY(!canceledDragging);
    QVERIFY(!grid.isDragging());
}

void TestDragGridWidget::nestedGrid_innerDragEnabled_realMouseStartsInnerOnly()
{
    // 内层 dragEnabled=true 时，真实窗口鼠标投递命中内层卡片后由内层接管：
    // 内层起拖、外层不起拖。外层不得因内层是子控件而抢占或重复启动。
    DragGridWidget outer;
    outer.setColumnCount(1);
    outer.setMinimumCellSize(QSize(200, 200));
    outer.setAnimationDuration(0);
    outer.setPlaceholderPulseDuration(0);
    outer.resize(260, 260);
    outer.show();
    QVERIFY(QTest::qWaitForWindowExposed(&outer));

    auto *inner = new DragGridWidget;
    inner->setColumnCount(1);
    inner->setMinimumCellSize(QSize(80, 80));
    inner->setAnimationDuration(0);
    inner->setPlaceholderPulseDuration(0);
    inner->setDragEnabled(true);
    auto *innerFirst = createItem(QStringLiteral("innerFirst"));
    innerFirst->setMinimumSize(80, 80);
    inner->addWidget(innerFirst);
    outer.addWidget(inner);
    outer.setDragEnabled(true);
    outer.layout()->activate();
    inner->layout()->activate();
    QCoreApplication::processEvents();
    outer.activateWindow();
    QCoreApplication::processEvents();

    QWindow *window = outer.windowHandle();
    QVERIFY(window);
    const QPoint pressGlobal = innerFirst->mapToGlobal(innerFirst->rect().center());
    const QPoint pressInWindow = window->mapFromGlobal(pressGlobal);

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, pressInWindow);
    QCoreApplication::processEvents();
    sendMouseToGrid(inner, QEvent::MouseMove, inner->mapFromGlobal(pressGlobal + QPoint(40, 0)),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    QVERIFY(inner->isDragging());
    QVERIFY(!outer.isDragging());
    auto *innerGhost = inner->findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    QVERIFY(innerGhost);
    QCOMPARE(innerGhost->parentWidget(), static_cast<QWidget *>(inner));
    auto *outerPlaceholder = outer.findChild<QFrame *>(QStringLiteral("GridPlaceholder"));
    QVERIFY(outerPlaceholder);
    QVERIFY(!outerPlaceholder->isVisible());

    QTest::keyClick(inner, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!inner->isDragging());
    QVERIFY(innerFirst->isVisible());
}

void TestDragGridWidget::nestedGrid_innerDragDisabled_realMouseStartsOuterCard()
{
    // 内层 dragEnabled=false（默认）时内层忽略鼠标按下，事件沿父链冒泡到外层：
    // 外层把内层网格当作一张卡片拖拽。文档与行为需明确区分这两种情况。
    DragGridWidget outer;
    outer.setColumnCount(1);
    outer.setMinimumCellSize(QSize(200, 200));
    outer.setAnimationDuration(0);
    outer.setPlaceholderPulseDuration(0);
    outer.resize(260, 260);
    outer.show();
    QVERIFY(QTest::qWaitForWindowExposed(&outer));

    auto *inner = new DragGridWidget;
    inner->setColumnCount(1);
    inner->setMinimumCellSize(QSize(80, 80));
    inner->setAnimationDuration(0);
    inner->setPlaceholderPulseDuration(0);
    inner->setDragEnabled(false);
    auto *innerFirst = createItem(QStringLiteral("innerFirst"));
    innerFirst->setMinimumSize(80, 80);
    inner->addWidget(innerFirst);
    outer.addWidget(inner);
    outer.setDragEnabled(true);
    outer.layout()->activate();
    inner->layout()->activate();
    QCoreApplication::processEvents();
    outer.activateWindow();
    QCoreApplication::processEvents();

    QWindow *window = outer.windowHandle();
    QVERIFY(window);
    const QPoint pressGlobal = innerFirst->mapToGlobal(innerFirst->rect().center());
    const QPoint pressInWindow = window->mapFromGlobal(pressGlobal);

    QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, pressInWindow);
    QCoreApplication::processEvents();
    sendMouseToGrid(&outer, QEvent::MouseMove, outer.mapFromGlobal(pressGlobal + QPoint(40, 0)),
                    Qt::NoButton, Qt::LeftButton);
    QCoreApplication::processEvents();

    QVERIFY(outer.isDragging());
    QVERIFY(!inner->isDragging());
    QVERIFY(inner->isHidden());
    auto *outerGhost = outer.findChild<QLabel *>(QStringLiteral("GridDragGhost"));
    QVERIFY(outerGhost);
    QCOMPARE(outerGhost->parentWidget(), static_cast<QWidget *>(&outer));

    QTest::keyClick(&outer, Qt::Key_Escape);
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!outer.isDragging());
    QVERIFY(inner->isVisible());
}

QTEST_MAIN(TestDragGridWidget)

#include "TestDragGridWidget.moc"
