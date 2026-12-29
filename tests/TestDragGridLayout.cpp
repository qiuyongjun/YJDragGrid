#include <QHBoxLayout>
#include <QPointer>
#include <QPropertyAnimation>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QSpacerItem>
#include <QTest>
#include <QWidget>
#include <QWidgetItem>

#include <YJDragGrid/DragGridLayout.h>

using YJDragGrid::DragGridLayout;

class TestDragGridLayout : public QObject
{
    Q_OBJECT

private:
    // 在测试函数返回前手动清空布局，避免容器析构时 layout item 引用已删除的 widget。
    static void clearLayout(DragGridLayout *layout);

private slots:
    void initTestCase();

    void fillIncompleteRowEnabled_roundTrip();
    void fillIncompleteRowEnabled_stretchesSparseFirstRow();
    void fillIncompleteRowEnabled_stretchesLastRow();
    void fillIncompleteRowEnabled_keepsFullRowsUnchanged();
    void targetIndexAt_usesStretchedLastRowGeometry();
    void moveItem_reordersWidgets();
    void moveItem_invalidFrom_returnsFalse();
    void moveItem_invalidTo_returnsFalse();
    void targetIndexAt_mapsPositionsReasonably();
    void targetIndexAt_compensatesIgnoredSlotWhenDraggingRightward();
    void targetIndexAt_ignoresPlaceholderWithoutIgnoredItem();
    void targetIndexAt_allowsAppendAfterLastCell();
    void targetIndexAt_belowLastRow_appendsToEnd();
    void placeholderIndex_boundsAreRespected();
    void ignoredWidget_isSkippedInLayoutGeometry();
    void ignoredWidget_withoutPlaceholderKeepsGeometry();
    void placeholderIndex_withoutIgnoredWidgetDoesNotReserveSlot();
    void spacerItem_occupiesSameSlotInIdleAndDragStates();
    void placeholderRect_usesStretchedIncompleteRow();
    void externalDelete_removesItemAndKeepsLayoutUsable();
    void addItem_managesWidgetLifecycle();
    void addItem_reparentsWidgetIntoHost();
    void addItem_rejectsNestedLayout();
    void addWidget_cardWithInternalLayout_keepsItsLayout();
    void nonWidgetItem_receivesCellGeometry();
    void takeAt_emitsWidgetRemoved();
    void takeWidget_widgetRemovedSlotDeletesWidget_returnsNull();
    void addWidgetAcrossHosts_emitsWidgetRemovedFromSource();
    void widgetAdded_coversAllInsertionPaths();
    void targetIndexAt_compensatesByCurrentPlaceholderIndex();
    void placeholderIndex_shiftsWhenItemBeforeSlotRemoved();
    void placeholderIndex_shiftsWhenItemRightAfterSlotRemoved();
    void placeholderIndex_shiftsWhenExternalDeleteBeforeSlot();
    void placeholderIndex_shiftsWhenItemBeforeSlotInserted();
    void minimumCellSize_reflectsRuntimeWidgetMinimumSize();
    void ignoredHiddenWidget_keepsMinimumCellSize();
    void setAlignment_affectsItemGeometry();
    void setAlignment_singleAxis_keepsOtherAxisFilled();
    void hiddenWidget_geometryNotOverwrittenByStaleAnimation();
    void minimumSize_widthCoversOccupiedColumns();
    void equalCellSize_disabledKeepsMinimumCellWidth();
    void repeatedLayoutWithSameTarget_keepsAnimationProgress();
    void emptyLayout_prefersEmptyStateHeight();
    void takeAt_keepsBusinessDestroyedConnection();
    void widgetRemoved_notEmittedOnWidgetOrLayoutDestruction();
};

void TestDragGridLayout::clearLayout(DragGridLayout *layout)
{
    if (!layout) {
        return;
    }

    while (layout->count() > 0) {
        QLayoutItem *item = layout->takeAt(0);
        if (item) {
            QWidget *w = item->widget();
            delete item;
            delete w;
        }
    }
}

void TestDragGridLayout::initTestCase()
{
    // Qt Test 通过 QTEST_MAIN 已创建 QApplication，此处无需额外初始化。
}

namespace {

QWidget *createLayoutItem()
{
    auto *widget = new QWidget;
    widget->setMinimumSize(100, 100);
    return widget;
}

void addItems(DragGridLayout *layout, int count)
{
    for (int index = 0; index < count; ++index) {
        layout->addWidget(createLayoutItem());
    }
}

// 记录 setGeometry() 的最小布局项。QSpacerItem 不保存矩形（geometry() 恒为空），
// 无法用来观察"布局是否为非控件项分配几何"这条契约，因此自建一个可观测项。
class RecordingLayoutItem : public QLayoutItem
{
public:
    explicit RecordingLayoutItem(const QSize &hint) : m_hint(hint) {}

    QSize sizeHint() const override { return m_hint; }
    QSize minimumSize() const override { return m_hint; }
    QSize maximumSize() const override { return QSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX); }
    Qt::Orientations expandingDirections() const override { return {}; }
    bool isEmpty() const override { return false; }
    QRect geometry() const override { return m_geometry; }
    void setGeometry(const QRect &rect) override { m_geometry = rect; }

private:
    QSize m_hint;
    QRect m_geometry;
};

} // namespace

void TestDragGridLayout::fillIncompleteRowEnabled_roundTrip()
{
    DragGridLayout layout;

    QVERIFY(!layout.fillIncompleteRowEnabled());

    layout.setFillIncompleteRowEnabled(true);
    QVERIFY(layout.fillIncompleteRowEnabled());

    layout.setFillIncompleteRowEnabled(false);
    QVERIFY(!layout.fillIncompleteRowEnabled());
}

void TestDragGridLayout::fillIncompleteRowEnabled_stretchesSparseFirstRow()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 100);

    addItems(layout, 2);
    layout->activate();

    QCOMPARE(layout->itemAt(0)->widget()->geometry(), QRect(0, 0, 200, 100));
    QCOMPARE(layout->itemAt(1)->widget()->geometry(), QRect(200, 0, 200, 100));

    clearLayout(layout);
}

void TestDragGridLayout::fillIncompleteRowEnabled_stretchesLastRow()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 200);

    addItems(layout, 6);
    layout->activate();

    QCOMPARE(layout->itemAt(4)->widget()->geometry(), QRect(0, 100, 200, 100));
    QCOMPARE(layout->itemAt(5)->widget()->geometry(), QRect(200, 100, 200, 100));

    clearLayout(layout);
}

void TestDragGridLayout::fillIncompleteRowEnabled_keepsFullRowsUnchanged()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 200);

    addItems(layout, 8);
    layout->activate();

    QCOMPARE(layout->itemAt(4)->widget()->geometry(), QRect(0, 100, 100, 100));
    QCOMPARE(layout->itemAt(7)->widget()->geometry(), QRect(300, 100, 100, 100));

    clearLayout(layout);
}

void TestDragGridLayout::targetIndexAt_usesStretchedLastRowGeometry()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 200);

    addItems(layout, 6);
    layout->activate();

    QCOMPARE(layout->targetIndexAt(QPoint(40, 150)), 4);
    QCOMPARE(layout->targetIndexAt(QPoint(160, 150)), 5);
    QCOMPARE(layout->targetIndexAt(QPoint(240, 150)), 5);
    QCOMPARE(layout->targetIndexAt(QPoint(399, 150)), 5);

    clearLayout(layout);
}

void TestDragGridLayout::moveItem_reordersWidgets()
{
    DragGridLayout layout;
    layout.setColumnCount(4);

    auto *w1 = new QWidget;
    auto *w2 = new QWidget;
    auto *w3 = new QWidget;
    layout.addWidget(w1);
    layout.addWidget(w2);
    layout.addWidget(w3);

    QCOMPARE(layout.indexOf(w1), 0);
    QCOMPARE(layout.indexOf(w2), 1);
    QCOMPARE(layout.indexOf(w3), 2);

    QVERIFY(layout.moveItem(0, 2)); // w1 移动到 w3 之后
    QCOMPARE(layout.indexOf(w2), 0);
    QCOMPARE(layout.indexOf(w3), 1);
    QCOMPARE(layout.indexOf(w1), 2);

    clearLayout(&layout);
}

void TestDragGridLayout::moveItem_invalidFrom_returnsFalse()
{
    DragGridLayout layout;
    auto *w1 = new QWidget;
    layout.addWidget(w1);

    QVERIFY(!layout.moveItem(-1, 0));
    QVERIFY(!layout.moveItem(5, 0));
    QVERIFY(!layout.moveItem(0, 0)); // 相同位置

    clearLayout(&layout);
}

void TestDragGridLayout::moveItem_invalidTo_returnsFalse()
{
    // 回归测试：越界的 to 曾被 qBound 收敛到首位/末位并照常执行移动，调用方的
    // 越界索引被静默解释成"移到末尾"。接口约定是索引无效即返回 false，且不改动
    // 任何顺序（与 DragGridWidget::moveWidget() 同一口径）。
    DragGridLayout layout;
    auto *w1 = new QWidget;
    auto *w2 = new QWidget;
    auto *w3 = new QWidget;
    layout.addWidget(w1);
    layout.addWidget(w2);
    layout.addWidget(w3);

    QVERIFY(!layout.moveItem(0, 3));   // 末尾之后
    QVERIFY(!layout.moveItem(0, -1));  // 首位之前
    QVERIFY(!layout.moveItem(2, 99));  // 远离有效范围的越界
    QCOMPARE(layout.indexOf(w1), 0);
    QCOMPARE(layout.indexOf(w2), 1);
    QCOMPARE(layout.indexOf(w3), 2);

    // 边界内的索引仍然有效：收紧校验不得把合法移动一起拒掉。
    QVERIFY(layout.moveItem(0, 2));
    QCOMPARE(layout.indexOf(w1), 2);
    QVERIFY(layout.moveItem(2, 0));
    QCOMPARE(layout.indexOf(w1), 0);

    clearLayout(&layout);
}

void TestDragGridLayout::targetIndexAt_mapsPositionsReasonably()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 200);
    container.setMinimumSize(200, 200);

    auto *w1 = new QWidget;
    auto *w2 = new QWidget;
    auto *w3 = new QWidget;
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);

    layout->activate();

    // (50, 50) 位于第一个单元格
    QCOMPARE(layout->targetIndexAt(QPoint(50, 50)), 0);

    // (150, 50) 位于第二个单元格
    QCOMPARE(layout->targetIndexAt(QPoint(150, 50)), 1);

    // (50, 150) 位于第二行第一个
    QCOMPARE(layout->targetIndexAt(QPoint(50, 150)), 2);

    // 超出边界应被 clamp 到末项索引（3 项布局末项为 2）
    QCOMPARE(layout->targetIndexAt(QPoint(999, 999)), 2);

    clearLayout(layout);
}

void TestDragGridLayout::targetIndexAt_compensatesIgnoredSlotWhenDraggingRightward()
{
    // 特征测试：向右拖拽时被拖项的占位槽被保留，占位槽右侧项目已左移一格，
    // 光标下的静态单元格索引与插入位错位 +1。
    // 复现修复前故障：拖 w1 悬停 w2 单元格左半区快速释放，落点过冲成 [w2,w1,w3]。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(3);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 300, 100);
    container.setMinimumSize(300, 100);

    auto *w1 = new QWidget;
    auto *w2 = new QWidget;
    auto *w3 = new QWidget;
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);
    layout->activate();

    // 向右拖：w1 被忽略，静态槽位 1/2 上的项目实际是 w2/w3。
    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(0);
    layout->activate();
    // w2 左半区 → 插在 w2 之前 → 顺序不变
    QCOMPARE(layout->targetIndexAt(QPoint(140, 50)), 0);
    // w2 右半区 → 插在 w2 之后
    QCOMPARE(layout->targetIndexAt(QPoint(160, 50)), 1);
    // w3 左半区 → 插在 w3 之前
    QCOMPARE(layout->targetIndexAt(QPoint(240, 50)), 1);
    // w3 右半区与越界 → 追加
    QCOMPARE(layout->targetIndexAt(QPoint(260, 50)), 2);
    QCOMPARE(layout->targetIndexAt(QPoint(350, 50)), 2);

    // 向左拖：被拖项右侧无保留槽，无需补偿。
    layout->setIgnoredWidget(w3);
    layout->setPlaceholderIndex(2);
    layout->activate();
    // w1 左半区 → 插在 w1 之前
    QCOMPARE(layout->targetIndexAt(QPoint(40, 50)), 0);
    // w2 左半区 → 插在 w2 之前
    QCOMPARE(layout->targetIndexAt(QPoint(140, 50)), 1);
    // w2 右半区 → 追加（w3 是被拖项，插在 w2 之后即末尾）
    QCOMPARE(layout->targetIndexAt(QPoint(160, 50)), 2);

    layout->setIgnoredWidget(nullptr);
    clearLayout(layout);
}

void TestDragGridLayout::targetIndexAt_allowsAppendAfterLastCell()
{
    // 特征测试：悬停最后一个单元格的右半区应表示"追加"，即使无拖拽进行。
    // 复现修复前故障：返回值被 clamp 到 itemCount-1，末位右半区与左半区语义相同。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 100);
    container.setMinimumSize(200, 100);

    auto *w1 = new QWidget;
    auto *w2 = new QWidget;
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->activate();

    // 末位单元格左半区 → 插在 w2 之前；右半区 → 插在 w2 之后（追加）
    QCOMPARE(layout->targetIndexAt(QPoint(40, 50)), 0);
    QCOMPARE(layout->targetIndexAt(QPoint(160, 50)), 1);

    clearLayout(layout);
}

void TestDragGridLayout::targetIndexAt_belowLastRow_appendsToEnd()
{
    // 回归测试：拖到最后一行的下方空白应表示"追加到末尾"。修复前 y 被
    // clamp 进末行后仍按 x 计算落点，4 项 2 列时丢到末行下方左侧返回索引 1。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 300);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    auto *w3 = createLayoutItem();
    auto *w4 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);
    layout->addWidget(w4);
    layout->activate();

    // 单元格高 100：两行结束后 y >= 200 即为末行下方空白。
    QCOMPARE(layout->targetIndexAt(QPoint(30, 250)), 3);

    // 拖拽中（首项被忽略且占位槽在 0）追加落点仍为末位。
    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(0);
    layout->activate();
    QCOMPARE(layout->targetIndexAt(QPoint(30, 250)), 3);

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderIndex_boundsAreRespected()
{
    DragGridLayout layout;
    auto *w1 = new QWidget;
    layout.addWidget(w1);

    layout.setPlaceholderIndex(0);
    QCOMPARE(layout.placeholderIndex(), 0);

    layout.setPlaceholderIndex(100);
    QCOMPARE(layout.placeholderIndex(), 0); // 被限制在 size-1

    layout.setPlaceholderIndex(-1);
    QCOMPARE(layout.placeholderIndex(), -1);

    clearLayout(&layout);
}

void TestDragGridLayout::ignoredWidget_isSkippedInLayoutGeometry()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 200);
    container.setMinimumSize(200, 200);

    auto *w1 = new QWidget;
    auto *w2 = new QWidget;
    auto *w3 = new QWidget;
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);

    layout->activate();

    // 默认情况下 w1 在第一个单元格，w2 在第二个单元格
    const QPoint w1Pos = w1->geometry().topLeft();
    QCOMPARE(w2->geometry().topLeft(), w1Pos + QPoint(100, 0));

    // 忽略项要与占位索引配对才生效：槽位被占位符顶替，w2 才顶上第一个位置。
    // 只设 ignoredWidget 而不设占位索引不跳过该项（见
    // ignoredWidget_withoutPlaceholderKeepsGeometry）。
    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(2);
    layout->activate();

    QCOMPARE(w2->geometry().topLeft(), w1Pos);
    QCOMPARE(w3->geometry().topLeft(), w1Pos + QPoint(100, 0));
    QCOMPARE(layout->placeholderRectAt(2), QRect(w1Pos + QPoint(0, 100), QSize(100, 100)));

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::ignoredWidget_withoutPlaceholderKeepsGeometry()
{
    // 特征测试：只设 ignoredWidget、没有占位索引时布局不得跳过该项。
    // 缺一项的"忽略"状态没有占位槽顶替，视觉槽位会比实际项数少一个，
    // 行数与不完整行拉伸都按多一项计算——卡片会挤进前一格并被压窄。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 100);

    addItems(layout, 4);
    layout->activate();
    const QRect firstRect = layout->itemAt(0)->widget()->geometry();
    QCOMPARE(firstRect, QRect(0, 0, 100, 100));
    QCOMPARE(layout->itemAt(3)->widget()->geometry(), QRect(300, 0, 100, 100));

    layout->setIgnoredWidget(layout->itemAt(0)->widget());
    layout->activate();

    // 没有占位索引：所有项仍在原位，不得出现整体左移。
    QCOMPARE(layout->itemAt(0)->widget()->geometry(), firstRect);
    QCOMPARE(layout->itemAt(3)->widget()->geometry(), QRect(300, 0, 100, 100));

    layout->setIgnoredWidget(nullptr);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderIndex_withoutIgnoredWidgetDoesNotReserveSlot()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 200);

    addItems(layout, 6);
    layout->setPlaceholderIndex(5);
    layout->activate();

    QCOMPARE(layout->itemAt(4)->widget()->geometry(), QRect(0, 100, 200, 100));
    QCOMPARE(layout->itemAt(5)->widget()->geometry(), QRect(200, 100, 200, 100));

    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::spacerItem_occupiesSameSlotInIdleAndDragStates()
{
    // 特征测试：spacer 等非 widget 项与控件共用同一槽位序列。
    // 修复前空闲布局会因 nullptr == m_ignoredWidget 跳过 spacer，拖拽时才占格，
    // 拖拽开始/结束会让后续卡片整体跳一格。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(3);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 300, 200);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    auto *w3 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);
    layout->addItem(new QSpacerItem(10, 10));
    QVERIFY(layout->moveItem(3, 1)); // 布局序列：[w1, spacer, w2, w3]
    QVERIFY(!layout->itemAt(1)->widget());

    layout->activate();
    QCOMPARE(w1->geometry(), QRect(0, 0, 100, 100));
    QCOMPARE(w2->geometry(), QRect(200, 0, 100, 100));
    QCOMPARE(w3->geometry(), QRect(0, 100, 100, 100));

    // 拖 w1 时占位槽取代 w1 的槽位，spacer 仍占同一格，其余卡片不得跳动。
    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(0);
    layout->activate();
    QCOMPARE(w2->geometry(), QRect(200, 0, 100, 100));
    QCOMPARE(w3->geometry(), QRect(0, 100, 100, 100));

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderRect_usesStretchedIncompleteRow()
{
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setFillIncompleteRowEnabled(true);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 200);

    addItems(layout, 6);
    layout->setIgnoredWidget(layout->itemAt(0)->widget());
    layout->setPlaceholderIndex(4);
    layout->activate();

    QCOMPARE(layout->placeholderRectAt(4), QRect(0, 100, 200, 100));

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::externalDelete_removesItemAndKeepsLayoutUsable()
{
    // 特征测试：外部直接 delete 受管控件时，布局须自动摘除布局项，
    // 后续布局计算不得再解引用已销毁的控件。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 100);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->activate();
    QCOMPARE(layout->count(), 2);

    delete w1; // 不经过 takeWidget()/takeAt() 的外部销毁

    QCOMPARE(layout->count(), 1);
    QCOMPARE(layout->indexOf(w2), 0);

    layout->activate();
    QCOMPARE(w2->geometry().topLeft(), QPoint(0, 0));

    clearLayout(layout);
}

void TestDragGridLayout::addItem_managesWidgetLifecycle()
{
    // 特征测试：经基类 QLayout::addWidget()（非虚函数，走 addItem）加入的
    // 控件必须与 insertWidget 路径一样受生命周期管理。
    // 复现修复前故障：外部销毁后布局项残留，count() 虚高、indexOf 命中悬垂项。
    DragGridLayout layout;
    auto *managed = new QWidget;
    layout.addWidget(managed); // 本类 addWidget → insertWidget，已受管

    auto *viaBase = new QWidget;
    static_cast<QLayout *>(&layout)->addWidget(viaBase); // 非虚调用 → addItem
    QCOMPARE(layout.count(), 2);
    QCOMPARE(layout.indexOf(viaBase), 1);
    QCOMPARE(layout.widgets().size(), 2);

    delete viaBase; // 不经过 takeWidget()/takeAt() 的外部销毁

    QCOMPARE(layout.count(), 1);
    QCOMPARE(layout.indexOf(viaBase), -1);
    QCOMPARE(layout.widgets().size(), 1);
    QCOMPARE(layout.indexOf(managed), 0);

    clearLayout(&layout);
}

void TestDragGridLayout::addItem_reparentsWidgetIntoHost()
{
    // 回归测试：手工构造 QWidgetItem 直接 addItem() 的控件也必须归到布局
    // 宿主名下。修复前只接管生命周期、不给父对象：parentWidget() 为空，
    // show() 会把它显示成独立窗口，销毁也不随宿主回收。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    container.setLayout(layout);

    auto *card = new QWidget;
    QVERIFY(!card->parentWidget());
    layout->addItem(new QWidgetItem(card));

    QCOMPARE(card->parentWidget(), &container);
    QCOMPARE(layout->count(), 1);
    QCOMPARE(layout->indexOf(card), 0);

    // 重复入队仍按去重处理，不得二次计数。
    layout->addItem(new QWidgetItem(card));
    QCOMPARE(layout->count(), 1);

    // 生命周期接线不变：外部销毁后布局项自动摘除。
    delete card;
    QCOMPARE(layout->count(), 0);
    QCOMPARE(layout->indexOf(card), -1);

    clearLayout(layout);
}

void TestDragGridLayout::addItem_rejectsNestedLayout()
{
    // 契约测试：槽位只承载控件与 spacer 类非控件项，嵌套布局必须被明确拒绝。
    // 修复前 addItem() 静默接受 QHBoxLayout：子布局从不收到 setGeometry()，
    // 里面的控件停在默认位置；它们也进不了 widgets()，空状态、按键过滤、
    // 摘除与 clear() 全都管不到，等于半托管。拒绝时连同项一起释放：所有权
    // 按约定已转移，不能留一个调用方无从得知的泄漏。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 100);

    auto *nested = new QHBoxLayout;
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("nested layouts")));
    layout->addItem(nested);

    QCOMPARE(layout->count(), 0);
    QVERIFY(!layout->itemAt(0));

    // 拒绝之后布局仍可正常工作。
    auto *card = createLayoutItem();
    layout->addWidget(card);
    layout->activate();
    QCOMPARE(layout->count(), 1);
    QCOMPARE(card->geometry(), QRect(0, 0, 100, 100));

    clearLayout(layout);
}

void TestDragGridLayout::addWidget_cardWithInternalLayout_keepsItsLayout()
{
    // 契约：被拒绝的是"作为布局项传入的嵌套布局"，不是卡片自带的内部布局。
    // addWidget() 包装的是卡片本身（QWidgetItem），卡片内部的布局照常工作。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 100);

    auto *card = new QWidget;
    auto *inner = new QVBoxLayout(card);
    inner->setContentsMargins(0, 0, 0, 0);
    auto *content = new QWidget;
    content->setMinimumSize(10, 10);
    inner->addWidget(content);

    layout->addWidget(card);
    layout->activate();

    QCOMPARE(layout->count(), 1);
    QCOMPARE(card->geometry(), QRect(0, 0, 100, 100));
    // 卡片内部布局仍归属卡片：布局层拒绝的是"作为布局项传入"的嵌套布局。
    // 内部布局的几何由卡片自己驱动（未显示的控件不会激活内部布局），这里不越界断言。
    QCOMPARE(card->layout(), static_cast<QLayout *>(inner));
    QCOMPARE(content->parentWidget(), card);

    clearLayout(layout);
}

void TestDragGridLayout::nonWidgetItem_receivesCellGeometry()
{
    // 回归测试：布局只给 QWidget 设置几何，spacer 等非控件项的矩形永远为空。
    // QSpacerItem 恰好不画任何东西，掩盖了缺陷；依赖 setGeometry() 回调定位
    // 内容的宿主自定义项则会一直停在无效矩形上。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 100);

    auto *card = createLayoutItem();
    auto *recorder = new RecordingLayoutItem(QSize(10, 10));
    layout->addWidget(card);
    layout->addItem(recorder);
    layout->activate();

    QCOMPARE(recorder->geometry(), QRect(100, 0, 100, 100));
    QCOMPARE(card->geometry(), QRect(0, 0, 100, 100));

    // 拖拽时槽位序列含非控件项，几何随之重排：非控件项仍要收到矩形。
    layout->setIgnoredWidget(card);
    layout->setPlaceholderIndex(0);
    layout->activate();
    QCOMPARE(recorder->geometry(), QRect(100, 0, 100, 100));

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::takeAt_emitsWidgetRemoved()
{
    // 回归测试：经 takeAt() 摘除的控件项必须发出 widgetRemoved，容器层才能
    // 卸载该卡片上的按键过滤器与回调；spacer 等非控件项没有此语义。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    container.setLayout(layout);

    QList<QWidget *> removedWidgets;
    QObject::connect(layout, &DragGridLayout::widgetRemoved, layout,
                     [&removedWidgets](QWidget *widget) { removedWidgets.append(widget); });
    auto *card = createLayoutItem();
    layout->addWidget(card);
    QCOMPARE(removedWidgets.size(), 0); // 入队不产生移除通知

    QLayoutItem *item = layout->takeAt(0);
    QVERIFY(item);
    QCOMPARE(removedWidgets.size(), 1);
    QCOMPARE(removedWidgets.first(), card);
    QCOMPARE(layout->count(), 0);
    // takeAt 只释放布局项：控件本身仍存活并保持原有父子关系，由调用方接管。
    QCOMPARE(card->parentWidget(), &container);
    delete item;

    layout->addItem(new QSpacerItem(10, 10));
    QLayoutItem *spacerItem = layout->takeAt(0);
    QVERIFY(spacerItem);
    QCOMPARE(removedWidgets.size(), 1);
    delete spacerItem;

    clearLayout(layout);
}

void TestDragGridLayout::takeWidget_widgetRemovedSlotDeletesWidget_returnsNull()
{
    // 回归测试：widgetRemoved 槽函数就地销毁控件后，takeWidget 不得把布局项里
    // 的悬垂控件指针交回调用方——调用方随后 hide()/setParent() 会访问已释放对象。
    DragGridLayout layout;
    auto *card = createLayoutItem();
    layout.addWidget(card);

    QObject::connect(&layout, &DragGridLayout::widgetRemoved, &layout,
                     [card](QWidget *) { delete card; });

    QCOMPARE(layout.takeWidget(0), nullptr);
    QCOMPARE(layout.count(), 0);
}

void TestDragGridLayout::addWidgetAcrossHosts_emitsWidgetRemovedFromSource()
{
    // 回归测试：跨网格转移由 QLayout::addChildWidget() 自动把卡片从源布局摘除，
    // 这条路径也必须经过 takeAt() 发出 widgetRemoved，源网格才能完成收尾。
    QWidget sourceHost;
    auto *sourceLayout = new DragGridLayout(&sourceHost);
    sourceHost.setLayout(sourceLayout);
    QWidget targetHost;
    auto *targetLayout = new DragGridLayout(&targetHost);
    targetHost.setLayout(targetLayout);

    QList<QWidget *> removedWidgets;
    QObject::connect(sourceLayout, &DragGridLayout::widgetRemoved, sourceLayout,
                     [&removedWidgets](QWidget *widget) { removedWidgets.append(widget); });
    auto *card = createLayoutItem();
    sourceLayout->addWidget(card);
    QCOMPARE(card->parentWidget(), &sourceHost);

    targetLayout->addWidget(card);

    QCOMPARE(removedWidgets.size(), 1);
    QCOMPARE(removedWidgets.first(), card);
    QCOMPARE(sourceLayout->count(), 0);
    QCOMPARE(targetLayout->count(), 1);
    QCOMPARE(card->parentWidget(), &targetHost);

    clearLayout(sourceLayout);
    clearLayout(targetLayout);
}

void TestDragGridLayout::targetIndexAt_compensatesByCurrentPlaceholderIndex()
{
    // 特征测试：拖拽稳态（占位索引 ≠ 被拖项原始索引）下，落点必须等于
    // "光标左侧已渲染项数"，补偿基准是被保留的占位槽（当前占位索引），
    // 而不是被拖项的原始索引。
    // 复现修复前故障：按原始索引补偿——占位符右移后，悬停占位格左半区
    // 会把占位符从光标下向左挤走一格（悬停左半区/右半区行为不对称）；
    // 占位符左移后悬停项目左半区落点过冲一位。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(3);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.resize(360, 140);

    auto *first = createLayoutItem();
    auto *second = createLayoutItem();
    auto *third = createLayoutItem();
    first->setParent(&container);
    second->setParent(&container);
    third->setParent(&container);
    layout->addWidget(first);
    layout->addWidget(second);
    layout->addWidget(third);
    const int y = 70; // 单行内任意 y

    // 拖拽起始态（占位 0 = 被拖项原始索引）：快速释放路径的回归保障。
    layout->setIgnoredWidget(first);
    layout->setPlaceholderIndex(0);
    layout->activate();
    QCOMPARE(layout->targetIndexAt(QPoint(150, y)), 0); // second 格左半区：插在 second 前
    QCOMPARE(layout->targetIndexAt(QPoint(400, y)), 2); // 越过右边界：追加到末尾

    // 稳态（向右拖）：first 越过 second，占位 1，second 已移入 0 号格，
    // 占位格即 second 的原槽位 [120, 240)。
    layout->setPlaceholderIndex(1);
    layout->activate();
    QCOMPARE(layout->targetIndexAt(QPoint(150, y)), 1); // 占位格左半区：原地不动
    QCOMPARE(layout->targetIndexAt(QPoint(30, y)), 0);  // second 新位置左半区：插其前

    // 稳态（向左拖）：third 越过 first、second，占位 0，first/second 右移一格。
    layout->setIgnoredWidget(third);
    layout->setPlaceholderIndex(0);
    layout->activate();
    QCOMPARE(layout->targetIndexAt(QPoint(150, y)), 0); // first 新位置左半区：插其前
    QCOMPARE(layout->targetIndexAt(QPoint(270, y)), 1); // second 新位置左半区：插其前
}

void TestDragGridLayout::targetIndexAt_ignoresPlaceholderWithoutIgnoredItem()
{
    // 回归测试：忽略项不在布局中时没有保留任何占位槽，命中换算不得做减一
    // 补偿，否则落点会前移一格；占位索引是否有效都不能改变这一点。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(3);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.resize(360, 140);

    auto *first = createLayoutItem();
    auto *second = createLayoutItem();
    auto *third = createLayoutItem();
    layout->addWidget(first);
    layout->addWidget(second);
    layout->addWidget(third);
    const int y = 70;
    const QPoint rightHalfOfSecond(200, y); // 等宽单元格 120px：右半区静态槽序号为 2

    // 忽略对象是布局之外的控件：静态槽序号里没有被跳过的格子。
    QWidget outsider;
    layout->setIgnoredWidget(&outsider);
    layout->setPlaceholderIndex(0);
    layout->activate();
    QCOMPARE(layout->targetIndexAt(rightHalfOfSecond), 2);

    layout->setPlaceholderIndex(1);
    layout->activate();
    QCOMPARE(layout->targetIndexAt(rightHalfOfSecond), 2);

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderIndex_shiftsWhenItemBeforeSlotRemoved()
{
    // 特征测试：拖拽中删除占位槽之前的项目，占位索引必须左移。
    // 修复前只做越界收回，占位槽会指向删除后的错误位置，落点偏后一格。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(3);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    auto *w3 = createLayoutItem();
    auto *w4 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);
    layout->addWidget(w4);

    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(2);
    layout->activate();

    QWidget *removed = layout->takeWidget(layout->indexOf(w2));
    QVERIFY(removed);
    QCOMPARE(layout->placeholderIndex(), 1);

    // 占位槽之后的删除不应移动索引。
    delete w4;
    QCOMPARE(layout->placeholderIndex(), 1);

    delete removed;
    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderIndex_shiftsWhenItemRightAfterSlotRemoved()
{
    // 特征测试：被忽略项位于占位槽之前时，占位槽在布局序列中的锚点会后移一项；
    // 删除紧邻占位槽之后的那一项（布局索引等于占位索引）同样必须左移。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    auto *w3 = createLayoutItem();
    auto *w4 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);
    layout->addWidget(w4);

    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(2); // 视觉顺序：[w2, w3, 占位, w4]
    layout->activate();

    QWidget *removed = layout->takeWidget(layout->indexOf(w3));
    QVERIFY(removed);
    QCOMPARE(layout->placeholderIndex(), 1);

    delete removed;
    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderIndex_shiftsWhenExternalDeleteBeforeSlot()
{
    // 特征测试：外部直接 delete 占位槽之前的项目（走 removeDestroyedWidget），
    // 占位索引同样要左移。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(3);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    auto *w3 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->addWidget(w3);

    layout->setIgnoredWidget(w1);
    layout->setPlaceholderIndex(2);
    layout->activate();

    delete w2;
    QCOMPARE(layout->count(), 2);
    QCOMPARE(layout->placeholderIndex(), 1);

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::placeholderIndex_shiftsWhenItemBeforeSlotInserted()
{
    // 特征测试：在占位槽之前插入项目时，占位索引必须右移，保持落点相对不变。
    DragGridLayout layout;
    layout.setColumnCount(3);
    layout.setMinimumCellSize(QSize(100, 100));

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    auto *w3 = createLayoutItem();
    layout.addWidget(w1);
    layout.addWidget(w2);
    layout.addWidget(w3);

    layout.setIgnoredWidget(w1);
    layout.setPlaceholderIndex(2);

    layout.insertWidget(1, createLayoutItem());
    QCOMPARE(layout.placeholderIndex(), 3);

    // 插在占位索引处同样视为"占位槽之前"，占位槽顺延。
    layout.insertWidget(3, createLayoutItem());
    QCOMPARE(layout.placeholderIndex(), 4);

    layout.setIgnoredWidget(nullptr);
    layout.setPlaceholderIndex(-1);
    clearLayout(&layout);
}

void TestDragGridLayout::minimumCellSize_reflectsRuntimeWidgetMinimumSize()
{
    // 特征测试：运行期修改卡片 minimumSize 后，布局必须重新计算最小单元格。
    // 修复前该值来自缓存，而失效通知（LayoutRequest）发送给父控件而非控件自身，
    // 卡片自身尺寸变化不会让缓存失效，布局会继续按旧尺寸压缩卡片。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(50, 50));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.resize(400, 400);

    auto *card = new QWidget;
    card->setMinimumSize(100, 100);
    layout->addWidget(card);
    layout->activate();

    QCOMPARE(layout->minimumSize(), QSize(100, 100)); // 单项按单列计算

    card->setMinimumSize(250, 250);
    QCoreApplication::processEvents();
    layout->activate();

    QCOMPARE(layout->minimumSize(), QSize(250, 250));
    QVERIFY(card->width() >= 250);
    QVERIFY(card->height() >= 250);

    clearLayout(layout);
}

void TestDragGridLayout::ignoredHiddenWidget_keepsMinimumCellSize()
{
    // 回归测试：拖拽中被拖卡片被隐藏，其尺寸约束不得随隐藏一起消失。
    // 修复前 QWidgetItem 对隐藏控件返回零最小尺寸，独占最大约束的卡片一被
    // 拾起，单元格、行高、占位符与滚动范围就整体收缩。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(50, 50));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 360, 200);

    auto *card = new QWidget;
    card->setMinimumSize(180, 140);
    layout->addWidget(card);
    layout->activate();
    QCOMPARE(layout->minimumSize(), QSize(180, 140));

    layout->setIgnoredWidget(card);
    layout->setPlaceholderIndex(0);
    card->hide();
    layout->activate();

    // 隐藏后仍按卡片的可见约束计算，占位符不塌缩。
    QCOMPARE(layout->minimumSize(), QSize(180, 140));
    QCOMPARE(layout->placeholderRectAt(0), QRect(0, 0, 180, 140));

    layout->setIgnoredWidget(nullptr);
    layout->setPlaceholderIndex(-1);
    clearLayout(layout);
}

void TestDragGridLayout::setAlignment_affectsItemGeometry()
{
    // 回归测试：QLayout::setAlignment() 修改布局项自身的 alignment；
    // 布局若另存一份对齐状态，加卡后再设置对齐不会生效。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(1);
    layout->setMinimumCellSize(QSize(200, 120));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 240);

    auto *bySetter = new QWidget;
    bySetter->setMinimumSize(50, 40);
    bySetter->setMaximumSize(50, 40);
    layout->addWidget(bySetter);
    bySetter->show();
    layout->activate();

    // 无对齐时贴左上（尺寸受最大尺寸钳制）。
    QCOMPARE(bySetter->geometry(), QRect(0, 0, 50, 40));

    QVERIFY(layout->setAlignment(bySetter, Qt::AlignRight | Qt::AlignBottom));
    layout->activate();
    QCOMPARE(bySetter->geometry(), QRect(150, 80, 50, 40));

    // addWidget() 的 alignment 参数与 setAlignment() 共用同一来源。
    auto *byAdd = new QWidget;
    byAdd->setMinimumSize(50, 40);
    byAdd->setMaximumSize(50, 40);
    layout->addWidget(byAdd, Qt::AlignRight | Qt::AlignTop);
    byAdd->show();
    layout->activate();
    QCOMPARE(byAdd->geometry(), QRect(150, 120, 50, 40));

    clearLayout(layout);
}

void TestDragGridLayout::setAlignment_singleAxis_keepsOtherAxisFilled()
{
    // 回归测试：只设置单轴对齐时，未约束的轴必须填满单元格（与 QGridLayout
    // 一致）。修复前任意对齐标记都会把宽高一起收缩到 sizeHint：只写
    // AlignTop 的卡片宽度从 200 变成 50。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(1);
    layout->setMinimumCellSize(QSize(200, 120));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 200, 240);

    auto *topAligned = new QWidget;
    topAligned->setMinimumSize(50, 40);
    layout->addWidget(topAligned, Qt::AlignTop);
    topAligned->show();
    layout->activate();

    QCOMPARE(topAligned->geometry(), QRect(0, 0, 200, 40));

    auto *leftAligned = new QWidget;
    leftAligned->setMinimumSize(50, 40);
    layout->addWidget(leftAligned, Qt::AlignLeft);
    leftAligned->show();
    layout->activate();

    QCOMPARE(leftAligned->geometry(), QRect(0, 120, 50, 120));

    clearLayout(layout);
}

void TestDragGridLayout::hiddenWidget_geometryNotOverwrittenByStaleAnimation()
{
    // 回归测试：隐藏控件的直接定位必须先停掉仍在运行的几何动画。
    // 修复前动画继续跑完并按旧目标写回几何（探针：宽度 600 被写回 400）。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(1);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAnimationDuration(200);
    container.setLayout(layout);
    container.setGeometry(0, 0, 400, 100);

    auto *card = createLayoutItem();
    layout->addWidget(card);
    layout->activate(); // 隐藏期的首次布局直接定位

    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));
    card->show();
    layout->activate();
    QCOMPARE(card->geometry(), QRect(0, 0, 400, 100));

    // 宽度 400 → 600 启动一次动画。
    container.resize(600, 100);
    layout->activate();

    // 动画进行中隐藏控件，再把布局目标改到 300。
    card->hide();
    container.resize(300, 100);
    layout->activate();
    QCOMPARE(card->geometry(), QRect(0, 0, 300, 100));

    // 旧动画若未被停止，会在约 200ms 后把宽度写回 600。
    QTest::qWait(300);
    QCOMPARE(card->geometry(), QRect(0, 0, 300, 100));

    clearLayout(layout);
}

void TestDragGridLayout::minimumSize_widthCoversOccupiedColumns()
{
    // 特征测试：最小宽度口径 min(列数, 项数) 等于项目实际占用的列数，
    // 最小宽度下所有槽位完整可见，与高度口径 ceil(项数/列数) 自洽。
    // 顺带钉住"允许压缩"语义：稀疏网格可以收缩到实际占用列数，
    // 均匀与拉伸（不完整行填满）两种模式都不得横向溢出。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);

    QCOMPARE(layout->minimumSize().width(), 200); // min(4, 2) 列

    container.resize(200, 100); // 压到最小宽度
    layout->activate();
    // 两项分别占槽位 0/1，都必须完整落在 200 宽内（无横向溢出）。
    QCOMPARE(w1->geometry(), QRect(0, 0, 100, 100));
    QCOMPARE(w2->geometry(), QRect(100, 0, 100, 100));

    // 拉伸模式同样不允许溢出：宽度不足时回退均匀单元格。
    layout->setFillIncompleteRowEnabled(true);
    layout->activate();
    QCOMPARE(w1->geometry(), QRect(0, 0, 100, 100));
    QCOMPARE(w2->geometry(), QRect(100, 0, 100, 100));

    clearLayout(layout);
}

void TestDragGridLayout::equalCellSize_disabledKeepsMinimumCellWidth()
{
    // 特征测试：关闭等宽后单元格必须停在最小宽度，剩余空间留空。
    // 该开关此前没有任何测试，不均等单元格路径完全靠人工验证。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(4);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    container.setLayout(layout);
    container.setGeometry(0, 0, 800, 200);

    addItems(layout, 2);
    layout->activate();

    // 默认等宽：4 列均分 800 宽，每格 200。
    QCOMPARE(layout->itemAt(0)->widget()->geometry(), QRect(0, 0, 200, 100));
    QCOMPARE(layout->itemAt(1)->widget()->geometry(), QRect(200, 0, 200, 100));

    layout->setEqualCellSizeEnabled(false);
    layout->activate();

    QCOMPARE(layout->itemAt(0)->widget()->geometry(), QRect(0, 0, 100, 100));
    QCOMPARE(layout->itemAt(1)->widget()->geometry(), QRect(100, 0, 100, 100));

    clearLayout(layout);
}

void TestDragGridLayout::repeatedLayoutWithSameTarget_keepsAnimationProgress()
{
    // 特征测试：同一目标的重复布局不得重启几何动画。
    // 修复前每次 setGeometry 都 stop()+start()，缓动进度被清零；拖拽中每个布局
    // pass（占位符移动、视口滚动）都会让卡片从当前位置重新开始挪，永远追不上目标槽位。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(100, 100));
    layout->setSpacing(0);
    layout->setContentsMargins(0, 0, 0, 0);
    // 时长取足够长：下面的等待必须严格短于动画时长，否则动画结束后
    // setWidgetGeometryAnimated() 会 deleteLater() 掉它，指针随即悬垂。
    layout->setAnimationDuration(2000);
    container.setLayout(layout);
    container.resize(300, 200);
    container.show();
    QVERIFY(QTest::qWaitForWindowExposed(&container));

    auto *card = createLayoutItem();
    layout->addWidget(card);
    // 重新设置父控件会让原本是顶层窗口的控件保持隐藏，而动画只对可见控件生效。
    card->show();
    layout->activate(); // 首次布局直接定位，不启动动画

    // 改变可用宽度，让目标几何真的变化，从而启动一次动画。
    container.resize(400, 200);
    layout->activate();

    QPointer<QPropertyAnimation> animation = card->findChild<QPropertyAnimation *>();
    QVERIFY(animation);
    QCOMPARE(animation->state(), QAbstractAnimation::Running);

    QTest::qWait(200);
    QVERIFY(animation);
    const int progressBefore = animation->currentTime();
    QVERIFY(progressBefore > 0);

    // 同一目标的重复布局：动画必须继续推进，而不是退回起点。
    layout->invalidate();
    layout->activate();
    QTest::qWait(60);
    QVERIFY(animation);
    QVERIFY(animation->currentTime() > progressBefore);

    clearLayout(layout);
}

void TestDragGridLayout::emptyLayout_prefersEmptyStateHeight()
{
    // 特征测试：空布局必须有非零建议高度，否则网格放进普通布局会被压成 0 高，
    // 空状态提示（在 rect() 内缩 20px 绘制）得到无效矩形而永远不可见。
    // 同时锁定"可压缩"语义：minimumSize() 不跟着抬高。
    DragGridLayout layout;

    QVERIFY(layout.sizeHint().height() > 0);
    QVERIFY(layout.heightForWidth(400) > 0);
    QVERIFY(layout.heightForWidth(400) >= layout.minimumSize().height());
    QVERIFY(layout.sizeHint().height() > layout.minimumSize().height());
}

void TestDragGridLayout::widgetAdded_coversAllInsertionPaths()
{
    // 回归测试：所有入队路径都要发出 widgetAdded，容器层才能统一接线。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    container.setLayout(layout);

    QList<QWidget *> added;
    QObject::connect(layout, &DragGridLayout::widgetAdded, &container,
                     [&added](QWidget *widget) { added.append(widget); });

    auto *viaInsert = new QWidget;
    layout->addWidget(viaInsert); // 本类 addWidget → insertWidget
    auto *viaBase = new QWidget;
    static_cast<QLayout *>(layout)->addWidget(viaBase); // 基类非虚路径 → addItem

    QCOMPARE(added.size(), 2);
    QCOMPARE(added.at(0), viaInsert);
    QCOMPARE(added.at(1), viaBase);

    clearLayout(layout);
}

void TestDragGridLayout::takeAt_keepsBusinessDestroyedConnection()
{
    // 回归测试：takeAt() 只应断开布局自己建立的 destroyed 回调。按接收者全断
    // 会顺手删掉业务层以布局为 receiver 的连接，卡片销毁后业务收不到通知。
    DragGridLayout layout;
    auto *card = createLayoutItem();
    layout.addWidget(card);

    int businessCalls = 0;
    QObject::connect(card, &QObject::destroyed, &layout, [&businessCalls]() {
        ++businessCalls;
    });

    QLayoutItem *item = layout.takeAt(0);
    QVERIFY(item);
    delete item;
    delete card;

    QCOMPARE(businessCalls, 1);
    QCOMPARE(layout.count(), 0);
}

void TestDragGridLayout::widgetRemoved_notEmittedOnWidgetOrLayoutDestruction()
{
    // 契约（DragGridLayout.h widgetRemoved 注释）：控件外部析构与布局自身析构
    // 都不发 widgetRemoved，只有 takeAt() 类显式摘除才发。
    QWidget container;
    auto *layout = new DragGridLayout(&container);
    container.setLayout(layout);
    layout->setColumnCount(2);
    layout->setMinimumCellSize(QSize(80, 80));
    layout->setAnimationDuration(0);

    auto *w1 = createLayoutItem();
    auto *w2 = createLayoutItem();
    layout->addWidget(w1);
    layout->addWidget(w2);
    layout->activate();

    QSignalSpy removedSpy(layout, &DragGridLayout::widgetRemoved);
    delete w1;
    QCOMPARE(layout->count(), 1);
    QCOMPARE(removedSpy.count(), 0);

    delete layout;
    QCOMPARE(removedSpy.count(), 0);
    // w2 仍挂在 container 下，由 container 析构回收。
}

QTEST_MAIN(TestDragGridLayout)

#include "TestDragGridLayout.moc"
