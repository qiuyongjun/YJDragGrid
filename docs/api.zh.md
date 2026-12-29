# YJDragGrid API 行为契约

本文说明 `YJDragGrid::DragGridWidget` 和 `YJDragGrid::DragGridLayout` 的公开行为。英文版见 [api.md](api.md)。

## 控件所有权

- `addWidget()` 将控件追加到布局末尾。`insertWidget(index)` 按 `widgets()` 顺序插入，越界索引会收敛到有效范围。控件仍由网格容器作为子控件管理。加入网格的控件会被显示：调用方此前即使显式隐藏过，入队后也会恢复可见；需要以隐藏状态存在的卡片请在加入之后再隐藏。
- `removeWidget()` 按控件指针从网格移除控件并解除父子关系。非控件布局项不影响查找。控件会被隐藏，之后由调用方负责管理。
- `takeWidget(index)` 按 `widgets()` 顺序移除并返回控件。返回的控件已隐藏且没有父对象，在网格外重新显示前需调用 `show()`；重新加入网格会自动显示。
- `deleteWidget()` 从网格移除控件，并通过 `deleteLater()` 安排销毁。
- `clear()` 移除所有布局项，并通过 `deleteLater()` 安排销毁所有受管控件。若拖拽正在进行，会先取消拖拽。spacer 等非控件项会随布局项一起销毁。
- `count()` 返回布局项总数，包含非控件项。`widgets()` 只返回受管控件，其顺序也是 `insertWidget()` 和 `takeWidget()` 使用的索引空间。因此存在 spacer 时，`count()` 可能大于 `widgets().size()`。空状态由 `widgets()` 决定，所以只有 spacer 的网格仍会显示空状态提示。
- 受管控件被外部直接销毁时，网格会立即从布局中移除它、清理状态并刷新空状态。若该控件正在被拖拽，拖拽也会安全结束。日常移除请使用上面的所有权接口。
- 拖拽期间销毁网格容器是安全的。析构过程会复位拖拽界面状态，不会访问已销毁的内部对象。

## 顺序变化

- `widgets()` 按当前视觉顺序返回控件。
- 只有最终顺序确实变化时，用户拖拽才会发出顺序变化信号。
- `itemMoved(int from, int to)` 给出移动控件在 `widgets()` 顺序中的原索引和最终索引。即使布局含有非控件项，索引也与 `orderUpdated()` 的列表一致。
- `orderUpdated(const QList<QWidget *> &widgets)` 携带移动后的完整顺序。
- `orderChanged()` 是为兼容旧代码保留的通知信号。

## 查询与程序化重排

- `widgetAt(index)` 按 `widgets()` 索引返回控件。索引越界时返回 `nullptr`。
- `widgetCount()` 返回受管控件数量，等于 `widgets().size()`。存在 spacer 时，`count()` 会更大，因此不要用它统计卡片数。
- `DragGridWidget::indexOf(widget)` 返回控件在 `widgets()` 中的索引，未找到时返回 `-1`。非控件项不影响这个索引。布局级 `DragGridLayout::indexOf()` 使用不同的索引空间，会统计非控件项，详见[布局](#布局)。
- 只有 `widgetAt()` 和 `DragGridWidget::indexOf()` 每次调用都会构造控件列表；`widgetCount()` 和 `DragGridLayout::indexOf()` 直接遍历布局项。遍历整个网格时建议先保存一次 `widgets()` 结果，避免在循环中重复按索引查询。
- `moveWidget(from, to)` 按 `widgets()` 顺序将控件移到最终位置。两个索引都必须指向现有控件。越界或位置未变化时返回 `false`，不修改顺序。越界值不会被收敛到首位或末位，避免索引错误变成意外重排。
- `moveWidget()` 的信号行为与用户重排一致。成功移动前会先取消当前拖拽并发出 `dragCanceled()`，之后发出 `itemMoved`、`orderUpdated` 和 `orderChanged`。取消信号的槽函数可能增删或重排控件，因此取消后会按原控件身份重新定位。原控件或目标控件已不在网格时返回 `false`，且不发重排信号；槽函数里开始新一轮拖拽时同样返回 `false`，保留这轮新拖拽且不改动顺序。调用开始时就因越界或位置未变化而被拒绝的请求，不会改变任何状态，包括拖拽状态。

## 拖拽

- `isDragging()` 表示鼠标或键盘拖拽正在进行。`dragStarted` 槽函数中已经为 `true`，进入 `dragFinished` 或 `dragCanceled` 槽时为 `false`（只有该槽函数自己又开启了新拖拽，之后才重新变为 `true`）。拖拽阈值尚未越过时的 `Pressed` 状态不算拖拽。
- `dragHandle` 限制鼠标拖拽的起点。只有按在手柄或其后代控件上才能拾取卡片。手柄必须位于已加入网格的卡片内部，否则鼠标拖拽不会启动。手柄只限制鼠标拖拽，键盘 `Space` 拾取不受手柄限制。
- `setDragHandleProvider(provider)` 可以按卡片解析手柄。解析器收到鼠标按下位置所属的卡片，返回该卡片的拖拽区域，返回 `nullptr` 表示整张卡片都可拖。设置解析器后，全局 `dragHandle` 完全失效，解析器返回 `nullptr` 的卡片也不受它限制。解析器每次按下都会运行，因此应保持轻量，也不要在其中创建或销毁控件。
- 手柄子树不能拦截鼠标按下事件。`QPushButton` 等控件会先接收按下事件，网格因此无法启动拖拽。手柄建议使用 `QLabel` 等被动控件。如果某个交互控件不需要响应点击，可将它设为鼠标事件透明。
- 只有 `dragEnabled` 为 `true` 时才能开始拖拽。
- `dragThreshold` 小于零时按零处理。
- `ghostScale` 会限制在 `1.0` 到 `3.0` 之间。
- 拖拽中调用 `setDragEnabled(false)` 会取消拖拽，控件顺序保持不变。
- 对正在拖拽的控件调用 `removeWidget()`、`deleteWidget()` 或 `takeWidget()`，会先取消拖拽再移除控件。
- 通过 `Escape`、禁用拖拽或移除被拖控件来取消时，不会重排卡片。拖拽期间通过 API 增删的其他卡片会保留。
- 开始拖拽不会滚动视口。如果焦点位于被拖控件内，会先清除焦点再隐藏控件，避免 Qt 因焦点变化自动滚动。
- 网格在按下或拖拽时被隐藏，会清除按下状态或取消拖拽。隐藏的容器收不到对应的鼠标释放事件，因此必须清理旧状态，避免重新显示后错误启动拖拽。
- 拖拽期间布局变化会立即更新占位符。容器尺寸、`columnCount`、`minimumCellSize`、`equalCellSizeEnabled` 或 `fillIncompleteRowEnabled` 变化，以及插入或移除其他控件时，占位符都会保持在相同的卡片边界。键盘拖拽时，镜像也会移到更新后占位符的中心。鼠标拖拽时，镜像继续跟随指针。
- 鼠标释放时按释放事件的位置提交，而不是沿用最后一次 `MouseMove` 的位置。如果释放坐标与最近一次拖拽反馈坐标不同，网格会先按释放坐标更新占位符，因为事件压缩可能丢掉最后一次移动事件。如果坐标相同，则保留布局变化期间已锚定的槽位，保证外部插入或移除控件后仍落在原卡片边界。
- 边缘自动滚动需要滚动区域目标，详见[滚动区域](#滚动区域)。没有目标时仍可重排，但不会自动滚动。自动滚动只用于鼠标拖拽，并读取真实光标位置 `QCursor::pos()`，所以指针停在视口边缘时仍会持续滚动。每步速度不会超过 `autoScrollMaxSpeed`。`autoScrollMargin` 最大为较短视口边长的一半，避免两侧触发区域重叠。键盘拖拽通过确保占位符可见来滚动。占位符会经全局坐标映射到滚动区内容控件，因此网格位于内容容器内部布局，或 `setScrollArea()` 指向无父子关系的滚动区时也能正常工作。
- 边缘自动滚动改变内容位置后，网格会按真实指针位置重新计算镜像和占位符，避免落点提示随内容一起偏移。
- 键盘拖拽期间发生鼠标按下时，会先取消键盘拖拽，再按常规流程判断鼠标按下目标。被隐藏的卡片会恢复，状态机不会遗留失效的拖拽目标。
- 所有拖拽都会抓取键盘，包括鼠标拖拽。开始后，被拖控件会隐藏，也不会有控件持有焦点。如果不抓取键盘，`Escape`、方向键和 `Enter` 会发给窗口而不是网格。完成、取消或销毁网格时会释放键盘抓取。
- 卡片在按下后、拖拽开始前被程序移除时，网格不会进入拖拽状态。后续按 `Escape` 或再次拖拽仍可正常工作。
- 拖拽启动过程中同步触发的处理器（镜像创建时的绘制/子对象添加事件、`clearFocus()` 的焦点移出、`hide()`、占位落位的布局激活、占位符 `show()`、鼠标抓取切换）都可能禁用拖拽、移除或销毁卡片、隐藏整个网格，或另起一轮拖拽。每个阶段之后以及返回进入 `Dragging` 之前都会按同一口径重新核对。启动被中止时不发 `dragStarted`（也不为这轮未开始的尝试补发 `dragCanceled`），残留的镜像、占位与抓取会被清理；若本次启动已把卡片隐藏且当前没有拖拽在拖同一张卡片，只要它仍由网格管理就会恢复显示。槽函数里重入开启的新拖拽会完整保留。若卡片已被处理器移出网格，可见性由移除路径决定（如 `removeWidget()` 保持隐藏且无父对象），随后的鼠标释放也不会把它重新显示成顶层窗口。
- 落位改变顺序时，卡片会从镜像的位置动画到最终单元格。顺序没变时，卡片会直接显示在原槽位。目标几何始终由布局计算，避免旧布局几何让卡片停在错误尺寸或位置。
- 外层网格会把内部的 `DragGridWidget` 当作一张卡片。内层 `dragEnabled` 为 `true` 时，内层网格接管内部鼠标按下：内层卡片上的鼠标拖拽启动的是内层拖拽，不会启动外层拖拽；内层 `dragEnabled` 为 `false`（默认）时，内层忽略鼠标按下并让它冒泡到外层，外层会把内层网格本身作为一张卡片拖走。键盘处理由内层网格负责，因为外层不会向嵌套网格的子树安装按键过滤器。

## 拖拽信号

一次成功落位会按以下顺序通知。

1. `dragStarted(QWidget *widget)`。卡片已隐藏，占位符已放在对应槽位，键盘已被网格抓取。鼠标拖拽还会抓取鼠标。此时状态机已进入拖拽状态，因此槽函数可调用 `setDragEnabled(false)`、`moveWidget()` 或取消拖拽。
2. `dragPlaceholderChanged(int index)`。拖拽反馈（鼠标悬停或方向键）引起占位索引变化时发出，只会在拖拽过程中发出，参数是布局实际采用的有效索引。重置到 `-1` 时不发出；拖拽期间外部增删卡片导致布局自动调整占位索引（落点边界不变）时也不发出。
3. 若顺序变化，依次发出 `itemMoved`、`orderUpdated`、`orderChanged`。
4. `dragFinished(QWidget *widget, int from, int to)`。卡片落位后发出，索引按 `widgets()` 顺序计算。`from == to` 表示顺序没变，此时前三个顺序信号保持静默，但仍会发出 `dragFinished`。它排在顺序信号之后，业务槽函数可以先保存新顺序，再清理拖拽界面。如果顺序信号的槽函数销毁了被拖卡片，本信号仍会发出，但 `widget` 为 `nullptr`，此后不要再访问卡片。

`dragCanceled()` 用于替代 `dragFinished()`，表示拖拽被放弃。常见触发包括 `Escape`、`setDragEnabled(false)`、通过 `removeWidget()`、`deleteWidget()` 或 `takeWidget()` 移除被拖卡片、调用 `clear()`、拖拽中隐藏网格、键盘拖拽中按下鼠标左键等。取消不会改变顺序。若卡片通过布局本身的 `takeAt()` 移除，或转移到另一个布局，内部状态会同步清理，`dragCanceled()` 则排队到触发调用返回后再发出。这样槽函数可以安全销毁卡片，不会在 Qt 移动控件时释放它。直接经布局 `takeAt()` 摘除且卡片仍是本网格子控件时，恢复显示也排到事件循环下一轮执行（显示在旧坐标上），且不再主动 `setFocus()`；此时卡片已不在布局中，调用方需自行接管其位置与显隐，避免与已补位的卡片重叠。

进入 `dragCanceled` 或 `dragFinished` 槽时 `isDragging()` 为 `false`。`dragCanceled` 槽内允许再次拾取新拖拽：新拖拽的 `dragStarted` 在本信号开始发出之后才开始发出。内部清理（恢复显示/焦点/布局与清理界面）期间以及 `itemMoved` / `orderUpdated` / `orderChanged` 槽内的重入拾取不会启动新拖拽，请在收尾信号返回后再拾取。

`dragFinished` 和 `dragCanceled` 互斥，一次拖拽只会由其中一个结束。拖拽中被拖卡片被外部直接销毁、或网格容器自身在拖拽中析构时，会静默清理而不发这两个信号，避免把正在析构的对象交给槽函数。

## 滚动区域

- 构造函数只接收父控件，因此 Qt Designer 提升控件和代码创建共用同一签名。
- `scrollArea()` 返回当前生效的目标。调用过 `setScrollArea()` 时返回显式传入的值，否则返回父级链上最近的 `QScrollArea`，都没有时返回 `nullptr`。
- 父级链在拖拽开始时解析，不在构造时解析。常见用法是先创建网格，再调用 `scrollArea.setWidget(grid)` 或 `layout->addWidget(grid)`，构造时父级链尚未建立。
- 一次拖拽开始后，滚动区域目标保持不变。拖拽期间重新设置父对象不会切换自动滚动目标。
- `setScrollArea(nullptr)` 表示明确关闭自动滚动，后续不会再解析父级链。拖拽期间调用 setter 会立即生效，并相应启动或停止滚动定时器。
- `setScrollArea()` 只指定自动滚动目标。键盘拖拽时让占位符保持可见也使用同一滚动区域，因此需要键盘拖拽滚动的网格也必须设置目标。

## 键盘操作

- `Space` 拾取当前获得焦点的卡片。方向键移动占位符，`Enter` 落位，`Escape` 取消并保持原顺序。
- 键盘拖拽时，镜像会跟随占位符移动。鼠标拖拽时，镜像跟随指针。
- 启用 `dragEnabled` 后，`Space` 优先用于拾取卡片，会覆盖卡片内可聚焦控件（如按钮和复选框）的激活操作。
- 文本输入框、组合框、滑块和滚动区域内的 `Space` 保留原有行为，不会被用于拾取卡片。
- 拖拽过程中方向键、`Enter` 和 `Escape` 会被网格接管；按住鼠标左键尚未越过阈值（`Pressed`）时按 `Escape` 也会被接受并清除按下状态。其他时候仍由控件按原有语义处理。
- 卡片加入网格后再创建的控件也会安装按键过滤器。因此，运行时创建的按钮不会吞掉 `Space`，导致键盘无法拾取卡片。
- `dragEnabled` 为 `false` 时，网格不拦截按键。

## 布局

- `columnCount` 最小为 `1`。
- `minimumCellSize` 最小为 `1×1`。
- 通过 `layout()->addItem()` 加入的 spacer 等非控件项也会占用网格槽位，参与落点计算，并通过 `QLayoutItem::setGeometry()` 收到对应矩形。它们不会出现在 `widgets()` 中，但会计入 `count()`。
- 布局只接受控件项和 spacer 类非控件项。作为布局项传入的嵌套布局（`item->layout()` 非空）不受支持：它的子控件会绕开 `widgets()`、空状态、按键过滤器和 `clear()`，形成半托管状态，因此 `addItem()` 会发出警告并删除该项。卡片自带的内部布局不受影响，`addWidget()` 包装的是卡片本身，不是它的布局。
- 布局不会重复接收同一个受管控件。无论通过 `addItem()` 还是 `QLayout::addWidget()` 加入，控件都会成为布局宿主的子控件，并随宿主销毁。
- `equalCellSizeEnabled` 会扩展单元格宽度以填满可用行宽。关闭后，单元格保持最小宽度，剩余空间留空。单元格不会缩到最小宽度以下。
- `fillIncompleteRowEnabled` 会让不完整行按项目数分配整行宽度。
- 对齐方式保存在布局项本身。`addWidget()`、`insertWidget()` 的 `alignment` 参数，以及后续 `QLayout::setAlignment()` 使用同一份设置。已有卡片的对齐修改会在下一次布局时生效。未指定对齐的轴会填满单元格，行为与 `QGridLayout` 一致。例如，只设 `Qt::AlignTop` 会保留单元格宽度，只按尺寸提示缩小高度。
- 拖拽时卡片虽被隐藏，其最小尺寸约束仍会参与布局。如果被拖卡片原本尺寸最大，拾取时单元格、行高、占位符和滚动范围都不会收缩。
- 空网格的 `sizeHint()` 和 `heightForWidth()` 会报告 `120` 像素加内容边距的建议高度，避免普通布局把空状态标签压到不可见。`minimumSize()` 仍只报告边距，因此父布局仍可压缩容器。
- 布局始终从左到右，不随界面语言的 RTL 方向镜像。对齐矩形使用 `QStyle::alignedRect()` 和 `Qt::LeftToRight`。

## 空状态

- `emptyText` 设置网格没有受管控件时显示的文本。
- `emptyStateVisible` 控制是否显示空状态提示。

## 外观

- 占位符是一个 `QFrame`，对象名为 `GridPlaceholder`。默认使用半透明高亮色填充和面板边框，无需样式表也能看到落点。
- 样式表中的 `#GridPlaceholder` 规则会覆盖默认背景和边框。半透明 `background-color` 会叠加到内置填充上，需要精确颜色时请使用不透明色。
- 空状态标签对象名为 `GridEmptyState`，拖拽镜像对象名为 `GridDragGhost`。
- 拖拽镜像会按 `ghostScale` 缩放源卡片，并保留设备像素比，在高 DPI 屏幕上保持清晰且逻辑尺寸正确。
- `placeholderOpacity` 限制在 `0.0` 到 `1.0` 之间，也是脉冲动画的基础透明度。`placeholderPulseDuration` 设置脉冲周期，设为 `0` 会关闭脉冲。占位符可见时重新设为正值会立即重启脉冲。停止脉冲后透明度会恢复为 `placeholderOpacity`。

## Qt 属性

`DragGridWidget` 通过 `Q_PROPERTY` 暴露主要配置项，便于使用 Qt 属性系统设置和监听。每个属性都有对应的 `NOTIFY` 信号。信号参数是限制范围后的实际值，重复设置同一值时不会发出。嵌套重入修改时，外层不会重复补发内层已经恢复并通知过的取值。

- `columnCount`
- `minimumCellSize`
- `dragEnabled`
- `dragThreshold`
- `ghostScale`
- `scrollTimerInterval`
- `animationDuration`
- `autoScrollMargin`
- `autoScrollMaxSpeed`
- `placeholderOpacity`
- `placeholderPulseDuration`
- `equalCellSizeEnabled`
- `fillIncompleteRowEnabled`
- `emptyText`
- `emptyStateVisible`

## `DragGridLayout`

`DragGridLayout` 随库导出并安装，适用于只需要网格几何布局、不需要拖拽状态机的场景。以下是它独立于拖拽状态机实现的行为约定。

- 布局项索引和控件索引是两套不同的序号。`count()`、`itemAt()`、`takeAt()` 和 `DragGridLayout::indexOf()` 会统计 spacer 等所有布局项。`widgets()` 和 `DragGridWidget::indexOf()` 只统计控件项。`DragGridWidget` 上的 `widgetAt()` / `takeWidget()` / `insertWidget()` / `indexOf()` / `moveWidget()` 用控件索引空间（控件总数用 `widgetCount()`），但 `DragGridWidget::count()` 本身返回含非控件项的布局项数，不能拿它当控件索引上界。不要把布局项索引传给 `widgetAt()` 或 `takeWidget()`，也不要把控件索引传给 `takeAt()`。
- 非控件项占用一个槽位并收到该槽位的几何矩形：它影响单元格位置与落点计算，布局通过 `setGeometry()` 把矩形交给它，自定义项可据此排布自己的内容。嵌套 `QLayout` 不受支持，`addItem()` 会拒绝并删除。
- `cellRectForIndex(index, contentsRect)` 返回布局项索引对应的单元格矩形。spacer 等非控件项也占槽位。拖拽时，保留的占位槽也计入数量。
- `ignoredWidget` 和 `placeholderIndex` 应配合使用。两者都有效时，`setGeometry()` 会跳过被忽略控件，并由 `placeholderIndex` 指定预留的视觉槽位。只设占位索引不会预留槽位，只设忽略控件也不会隐藏它，因为少一个槽会造成布局项数量与视觉槽位数量不符。
- `targetIndexAt(pos)` 把容器局部坐标转换为 `moveItem()` 可接受的目标索引，并处理预留槽位的索引补偿。布局没有可用于命中测试的几何区域时返回 `-1`。
- `moveItem(from, to)` 按最终索引重排布局项，并返回项目是否实际移动。两个索引都必须在 `0` 到 `count() - 1` 之间。越界时返回 `false` 且不改顺序，不会收敛到首位或末位，避免索引错误变成一次意外重排。它不会自动调整有效的 `placeholderIndex`，结束拖拽时应先调用 `moveItem()`，再重置 `ignoredWidget` 和 `placeholderIndex`。
- 每个成为布局项的控件都会触发 `widgetAdded(QWidget *widget)`，包括经 `QLayout::addWidget()` 或直接 `addItem()` 加入的控件。`DragGridWidget` 用它安装销毁回调和按键过滤器，因此不同加入路径的行为一致。
- 控件布局项经 `takeAt()` 移除时会触发 `widgetRemoved(QWidget *widget)`。包括直接调用 `takeAt()`、`QLayout::removeWidget()`，以及控件加入其他布局时触发的自动摘除。发信号时控件仍存活，布局项由调用方持有。控件被销毁或布局析构时不会发出该信号。`DragGridWidget` 用它清理按键过滤器和销毁回调、取消对应卡片的拖拽并刷新空状态。跨布局转移时，`dragCanceled()` 会等触发转移的调用返回后再发出，详见[拖拽信号](#拖拽信号)。若直接 `takeAt()` 摘除的是被拖卡片且它仍是网格子控件，卡片会在下一轮事件循环按旧坐标恢复显示在布局之外，调用方需自行接管位置与显隐以免重叠。
- 重排信号使用控件索引空间。只有被移动控件在 `widgets()` 中的索引确实变化时，才会发出 `itemMoved()`。只跨过非控件项而控件顺序未变时不会发信号。
- 几何动画按控件分别执行。`setAnimationDuration(0)` 可关闭动画。控件首次布局或处于隐藏状态时会直接定位，不播放动画。
