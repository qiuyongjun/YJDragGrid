# Changelog / 更新日志

本文件记录项目的重要变更。

格式参考 [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)，
版本号遵循 [Semantic Versioning](https://semver.org/spec/v2.0.0.html)。

## [Unreleased]

### Fixed

- 拖拽启动没有复查容器可见性：启动途中把整个网格隐藏（典型是焦点切走时的业务槽）后，流程仍继续执行——卡片被隐藏、占位符与镜像留在不可见的网格里，键盘抓取还锁在这个不可见控件上，鼠标释放也收不到，用户没有任何收尾入口。`clearFocus()` 与 `hide()` 都会同步派发事件，此前只核对了卡片存活、受管与拖拽启用。现在两次重入点后共用同一判据复查（存活、受管、仍是本次目标、拖拽仍启用、容器仍可见），任一失效即回滚，卡片不会被单独留在隐藏状态。
- `setDragEnabled(false)` 在重入下会把新一轮拖拽打回空闲：旧实现先取消再写标记，而 `cancelDrag()` 同步发出的 `dragCanceled` 里可以再触发一次拾取（取消收尾已把焦点交回卡片），这一轮启动被放行后又被函数尾部无条件复位，新拖拽的卡片因此停在隐藏状态，占位符、镜像与键盘抓取全部遗留。现在先落 `m_dragEnable` 再取消，尾部也只在确实不处于拖拽中时复位。
- 跨网格转移时对正在改父的卡片调用 `show()` / `setFocus()`：被拖卡片的摘除通知发生在 Qt 的 `QLayout::addChildWidget()` 内部，源网格就地恢复可见性并抢焦点，新宿主随后还要再改一次。现在摘除路径只同步收尾内部状态（状态机、占位槽、抓取），恢复显示排到调用栈之外执行，并在执行时确认卡片仍归本网格；转交出去后可见性与焦点由新宿主决定。宿主自己 `layout()->takeAt()` 摘走被拖卡片时同样如此，恢复显示延后到事件循环下一轮。
- 键盘拖拽镜像与占位符错开一格：`dragPlaceholderChanged` 的槽函数增删卡片后，布局会重新换算占位索引，而镜像仍按本次按键算出的索引定位。现在定位前重新读取布局当前的占位索引。
- 被动布局变化后占位符与镜像不刷新：移除 spacer、修改布局间距等操作只以 `QEvent::LayoutRequest` 到达容器，不经过任何容器层 setter，拖拽中的落点提示会停在旧矩形，直到下一次方向键或鼠标移动。现在 `LayoutRequest` 作为统一刷新入口重算两者，并刻意不滚动视口，避免布局一变化就把用户的滚动位置拽到占位符处。
- 键盘拖拽中其他卡片被外部直接销毁（`delete`）后，拖拽镜像不会与占位符一起刷新：外部销毁路径只重画占位符并跳过镜像重定位与视口跟随，而通过 `removeWidget()` / `takeWidget()` 移除时两者都会对齐。镜像会停在删除前的坐标，直到下一次方向键才纠正。现在拖拽中的外部销毁与 API 移除共用同一刷新入口 `refreshPlaceholderAfterLayoutChange()`，镜像与视口跟随都按新槽位更新。
- 摘除卡片时误断业务层的 `destroyed` 连接：`removeWidget()`、`takeWidget()` 与跨网格转移按接收者断开全部 `destroyed` 连接，连带移除业务代码以本网格为 receiver 的回调，卡片销毁后业务收不到通知。现在只断本组件自己建立的那条连接。
- 取消拖拽后的无条件状态复位会把 `dragCanceled()` 槽函数里开始的第二轮拖拽打回空闲：取消收尾已把焦点交回卡片，槽函数里再次拾取会真实启动一轮新拖拽。`moveWidget()` 随后继续提交重排并清掉状态，卡片停在被隐藏状态、占位符仍可见、键盘抓取无人归还；`clear()` 同样留下可见镜像与未释放的抓取；拖拽中按下鼠标则会用 `Pressed` 直接覆盖新一轮 `Dragging`。现在 `moveWidget()` 遇到新拖拽时保留它并返回 `false` 且不改动顺序；`clear()` 只复位非拖拽态，由摘除路径经 `widgetRemoved` 正常取消新拖拽；`mousePressEvent()` 遇到新拖拽直接返回并忽略本次按下，不再覆盖，也不让随后旧物理按下的释放/移动作用到新拖拽上；未抓鼠标的键盘拖拽也不再被无关的鼠标释放误提交落位。
- 释放事件丢失后残留的 `Pressed` 态在再次按到空白区域时不会被清理：`cancelDrag()` 只处理 `Dragging`，`childAt()` 为空时直接返回，过期的按下目标与坐标原样保留，随后带左键的移动会把旧卡片拖起来。现在鼠标按下先清掉非拖拽的按下态，按在空白处不再残留 `Pressed`。
- `DragGridLayout::takeAt()` 摘除控件时仍按接收者断开全部 `destroyed` 连接，与容器层刚修好的问题同一模式：业务代码以布局对象为 receiver 的销毁回调会被连带移除。布局改用成员函数建立自己的连接，摘除时只断这一条。
- 拖拽启动在 `hide()` 之后没有重算被拖卡片的布局索引：`hide()` 同步派发的 Hide 处理器若移除、插入或重排了其他卡片，索引已经偏移，占位符仍按旧索引设置，落在被拖卡片槽位的后一格；直接按 Enter 落位会把顺序错误交换。现在 `hide()` 后的校验通过后按当前索引重新设置占位符。
- 补发排队的 `dragCanceled()` 时，槽函数里再次拾取并开启新一轮拖拽会被随后的启动流程覆盖：旧实现继续覆盖 `m_draggedWidget`、镜像与占位符，原被拾起卡片停在隐藏状态且再也收不到收尾。现在 `startDragOperation()` 补发后检测到已处于拖拽中直接返回 `false`，保留新拖拽。
- `mouseMoveEvent()` 在启动失败后无条件 `resetToIdle()`：启动钩子（`clearFocus()` / `hide()` 的同步事件）里若已重入开启另一轮拖拽，新拖拽会被打回空闲，留下隐藏卡片、占位符、镜像与无人归还的键盘抓取。现在仅在状态不是 `Dragging` 时复位。
- `mousePressEvent()` 取消旧拖拽后没有复查 `dragEnabled`：`dragCanceled()` 槽函数禁用拖拽时，同一次按下仍会设置 `Pressed` 目标，随后的左键移动会进入启动流程、创建镜像并清焦点后才回滚。现在禁用后不再进入按下态。
- 拖拽启动尾段存在未复查的重入窗口：`hide()` 后的复查通过后，流程还要执行 `grabKeyboard()`、`activate()`（布局激活）、`updatePlaceholder()`（占位符 `show()`）、脉冲启动与 `grabMouse()` 才返回 `true` 并进入 `Dragging`。这段同步回调里若禁用拖拽、移除（`removeWidget()` 或布局 `takeAt()`）或销毁被拖卡片，旧实现仍会进入 `Dragging` 并发出参数失效的 `dragStarted`；键盘启动时 `m_dragState` 尚为 `Idle`，卡片被销毁走 `handleWidgetDestroyed` 的 `Idle` 早退分支不清 `m_draggedWidget`，随后按 `Escape` 会在构造 `QPointer` 时触发段错误，而 `cancelDrag()`/`setDragEnabled(false)` 也退不出状态。现在每个同步回调阶段后（含返回 `true` 前的尾部总复核）都按同一判据复查，且取消/删除/摘除回调不再因状态未到 `Dragging` 而漏清启动目标；启动中止时不发 `dragStarted`（也不为未开始的尝试补发 `dragCanceled`），重入开启的新拖拽不被误清，被本次启动隐藏且未被他轮拖拽持有的卡片恢复可见，已被移出网格的卡片不强行重显；启动回滚同时复位布局层的忽略标记与占位索引（而非只隐藏占位符控件），不留残留空槽位。
- 拖拽取消/落位的内部清理与顺序信号槽内可抢先开启新拖拽：`cancelDrag()` 在发 `dragCanceled()` 之前先执行 `draggedWidget->show()` / `setFocus()` / `activate()`，`finishDrag()` 在发 `dragFinished` 之前先执行 `show()` / `setFocus()` 与顺序信号。这些同步回调里若重入拾取下一张卡片，会发出 `dragStarted(新)` 在旧 `dragCanceled`/`dragFinished` 之前，并导致收尾槽入口 `isDragging()` 为 `true`（违背头文件契约）、取消槽里按“当前拖拽”处理的调用误伤新拖拽。现在内部清理阶段与顺序信号槽内不启动新拖拽，终止信号发出前解除守卫：进入 `dragCanceled`/`dragFinished` 槽时 `isDragging()` 恒为 `false`，新 `dragStarted` 不会早于旧终止信号开始发出，而 `dragCanceled`/`dragFinished` 槽内再次拾取仍然支持。
- `createDragGhost()` 在源卡片绘制抓取或新建镜像子控件触发同步事件期间缺少存活保护：处理器若销毁源卡片，后续读取 `source` 宽高与位置属于释放后访问。镜像创建在函数内部用局部 `QPointer` 守护源卡片与镜像并在同步事件后复核，`startDragOperation()` 在创建镜像后立刻复查整体启动有效性；清理镜像时先摘成员再隐藏/延迟删除，避免隐藏事件里销毁镜像导致二次解引用（不新增 `QPointer` 成员、保持类大小不变）。
- `setDragEnabled()` 在 `dragCanceled` 槽内重入改回相反值时重复发 `dragEnabledChanged`：`setDragEnabled(false)` 先把成员置 `false` 再取消，槽内调用 `setDragEnabled(true)` 把成员改回 `true` 并已发过一次通知，外层返回后又按成员当前值再发一次 `true`（属性净变化为零却收到两次同值信号）。现在按函数入口保存的原值比对，只有最终值与入口值不同才由本层发出通知。`setColumnCount()` 与 `setMinimumCellSize()` 在发通知前会同步激活布局并派发 `resize` 事件，存在同类重入恢复窗口，且原先会发出入口缓存的旧值，现一并改为按入口原值比对并回读实时值发出。

### Changed

- 示例与构建门禁：`examples/basic` 的 `CardWidget` 显式设置 `Qt::StrongFocus`（此前卡片主体不可聚焦，点卡片文字区后按 `Space` 无法键盘拾取），并清理 `style.qss` 中无对应控件的 `#demoControlPanel` 死规则。CTest 为每个测试固定 `QT_QPA_PLATFORM=offscreen` 与 `TIMEOUT=120`，本地直接 `ctest` 不再抢占真实桌面鼠标键盘；CI 各 job 增加 `timeout-minutes`；`release.yml` Windows 测试补设 `offscreen` 环境变量（并在 CTest 属性层兜底）。
- 发布流程与预编译包：Windows 预编译 zip 文件名改为 `YJDragGrid-<tag>-Windows-msvc-x64-qt<5|6>.zip`，明确标注 MSVC x64 Release 静态库（MinGW 不可链接、MSVC Debug 直接链会有 CRT 不匹配，README/guide/release 文档已注明推荐源码引入的边界）。GitHub Release 工作流改为产出 `draft` 草稿（维护者核对 5 个包与 CHANGELOG 正文、补英文摘要后手动 Publish），CHANGELOG 缺少对应版本非空段落时直接失败阻断；macOS 部署目标由 `11.0` 调整为 `12.0`（对齐 Qt 6.9 最低系统要求）；GCC `-Werror` 与 MSVC `/WX` 门禁分别纳入基准工具与示例编译。

## [1.0.1] - 2026-12-14

### Fixed

- `DragGridLayout::moveItem()` 对越界的目标索引静默收敛：`to` 超出 `0..count()-1` 时被 `qBound` 钳到首位或末位并照常执行移动，调用方的索引 bug 变成一次"移到开头/结尾"的看似成功操作，与头文件约定的"索引无效返回 `false`"不符。现在 `from` 与 `to` 都必须是现存索引，任一越界直接返回 `false` 且不改动顺序（与 `DragGridWidget::moveWidget()` 同一口径）。`targetIndexAt()` 等内部调用方本就返回有效索引，行为不变。
- 非控件布局项从不收到分配的几何：`setGeometry()` 只处理 `QWidget`，spacer 的矩形永远为空。`QSpacerItem` 恰好不绘制而掩盖了缺陷，依赖 `setGeometry()` 回调定位内容的宿主自定义项则会一直停在无效矩形上。现在控件走原有几何过渡，非控件项按 `QLayoutItem` 契约直接调用 `setGeometry()`。
- 嵌套布局在 `addItem()` 中被静默接受却从不排布：子布局永远收不到 `setGeometry()`，其子控件停在默认位置；这些控件也进不了 `widgets()`，空状态、按键过滤、摘除与 `clear()` 都管不到，形成半托管。现在明确不支持并拒绝：打印警告后连同布局项一起释放（所有权按约定已转移），控件项与 spacer 的行为不变。
- 按下状态的收敛不再依赖 `destroyed()` 的发射时序：销毁处理靠 `QPointer` 与按下目标比较，而 `destroyed()` 的发射点因对象类型而异——Qt 6 的 `QWidget` 在 `~QWidget` 中自行发出（此时弱引用仍有效），普通 `QObject` 才在 `~QObject` 中、且在清空弱引用之后发出。当前 Qt 上控件路径恰好匹配成功，一旦发射点或清理顺序变化，`Pressed` 会滞留到下一次鼠标事件，这段时间按 `Space` 拾取不到卡片。现在状态为 `Pressed` 而按下目标已为空时直接复位为空闲。
- 拖拽收尾期间被槽函数销毁的卡片仍可能被解引用：`cancelDrag()`、`clear()` 与 `takeWidget()` 的清理路径现在全程用 `QPointer` 观察卡片，`widgetRemoved` 的槽函数就地销毁卡片不再留下 use-after-free。
- 落点计算把最后一行下方的空白误判成末行中间的插入位：该区域现在直接按"追加到末尾"处理，4 项 2 列时拖到网格下方不再返回索引 1。
- 作为子目录引入时改按宿主已建出的 `Qt5::Core` / `Qt6::Core` 判定主版本：此前只看 `Widgets` 目标，只引入 Core 的宿主在机器同时装有 Qt6 时会被误选到 Qt6。示例的 `style.qss` 复制在 CMake < 3.19 上不再形成依赖环，并放到 macOS bundle（含安装后的 bundle）可执行文件旁边。

## [1.0.0] - 2026-12-08

**1.0 is a breaking release.** The deprecated `<DragGridWidget.h>` / `<DragGridLayout.h>` include paths, the `DragGrid` target alias, the `YJDRAGGRID_BUILD_DEMO` build option and the `compactWhenSparseEnabled` alias are removed. Migration steps: [docs/migration-0.x-to-1.0.md](https://github.com/qiuyongjun/YJDragGrid/blob/master/docs/migration-0.x-to-1.0.md).

### Removed

- 删除 `<DragGridWidget.h>` 与 `<DragGridLayout.h>` 两个兼容头：旧路径自 0.6 起标记弃用，1.0 按承诺移除；统一使用 `<YJDragGrid/...>`。
- 删除目标别名 `DragGrid`（构建树与安装导出都移除），只保留 `YJDragGrid::YJDragGrid`。
- 删除 CMake 选项兼容别名 `YJDRAGGRID_BUILD_DEMO`，统一使用 `YJDRAGGRID_BUILD_EXAMPLES`。
- 删除 `compactWhenSparseEnabled` 兼容属性、通知信号，以及 `DragGridLayout::compactWhenSparseEnabled()` / `setCompactWhenSparseEnabled()`；改用 `fillIncompleteRowEnabled` 一族接口。

### Changed

- 版本进入 1.0：`SOVERSION` 跟随主版本号，安装包兼容级别改为 `SameMajorVersion`；1.0 起公共 API 与 ABI 按主版本兼容。
- 安装产物 consumer 显式要求 `YJDragGrid 1.0`，版本文件路径也纳入发布前验证。

### Added

- `docs/migration-0.x-to-1.0.md`：0.x 到 1.0 的 include、CMake 目标、构建选项、属性与 ABI 迁移清单。

## [0.7.1] - 2026-12-08

### Added

- 可选构建目标 `BenchDragGrid`（`-DYJDRAGGRID_BUILD_BENCHMARKS=ON`，默认关闭、不进 CI）：测量 100/500 张卡片的入队与首次布局、重排提交、拖拽悬停耗时，输出中位数与 p90，作为后续性能决策的基线。

### Fixed

- 拖拽启动期间的同步回调重入：`clearFocus()` 与 `hide()` 都会同步派发事件，业务槽函数可能在这一刻禁用拖拽、把卡片移出网格或延迟删除。启动流程现在在每次同步回调后重新核对卡片存活、布局归属、拖拽目标与启用状态，任一失效即回滚镜像与拖拽状态；被本次启动隐藏且仍受管的卡片会恢复显示。此前流程会继续完成启动：卡片隐藏后没有路径恢复，摘除路径下 `destroyed` 回调已断开，`deleteLater` 之后还会留下悬垂指针。
- 隐藏控件的直接定位不停止仍在运行的几何动画：动画结束后把几何写回旧目标，覆盖新布局（独立探针复现：布局宽度 600 被写回 400）。现在直接定位前先停止该控件的动画。
- 单轴对齐把另一轴一并收缩到 sizeHint：只设置 `Qt::AlignTop` 时卡片宽度也从 200 变成 50，与 `QGridLayout` 不一致。现在未设置对齐标记的轴填满单元格。
- 鼠标释放坐标与最后一次 `MouseMove` 不同时仍按旧占位索引落位（事件压缩会丢掉末次移动）。释放坐标变化时先按 `event->pos()` 刷新占位符再提交；坐标未变时保留拖拽中已随布局调整的落点槽位，外部增删后的锚定行为不变。
- 键盘拖拽中修改列数、容器尺寸或移除其他卡片后，镜像停在旧坐标直到下一次方向键。布局变化刷新现在同时把镜像对齐到新占位符中心；鼠标拖拽的镜像仍只跟随光标。

## [0.7.0] - 2026-12-07

### Added

- CI 新增双 Qt 共存场景：宿主显式 `find_package(Qt5 ...)`（该写法不定义 `QT_VERSION_MAJOR`），机器上同时装有 Qt6，库以子目录引入时必须跟随宿主的 `Qt5::Widgets`，而不是按 `find_package(QT NAMES Qt6 Qt5)` 的最新优先规则改链 Qt6。`tests/subdirectory` 增加 `YJDRAGGRID_SUBDIRECTORY_QT` 供宿主固定主版本。
- CI 新增两条集成验证：自定义 `CMAKE_INSTALL_INCLUDEDIR` 安装后构建并运行 consumer，覆盖导出接口与安装目录的一致性；宿主先选定 Qt 再 `add_subdirectory` 引入本库（Ubuntu Qt5/Qt6 各一次），覆盖 `YJDRAGGRID_IS_TOP_LEVEL=OFF` 与跟随宿主 Qt 主版本的分支。
- `DragGridLayout::widgetAdded(QWidget *)`：所有成为布局项的控件都会发出该信号，包括经 `QLayout::addWidget()` / 手工 `addItem()` 直接加入的控件。`DragGridWidget` 据此建立 `destroyed` 回调、按键过滤器与空状态刷新，两条入队路径不再有行为差异。
- `DragGridLayout::widgetRemoved(QWidget *)`：控件布局项经 `takeAt()` 摘除时发出，覆盖宿主直接操作布局、`QLayout::removeWidget()` 与跨网格 `addWidget()` 触发的自动摘除；控件析构与布局自身析构不发。`DragGridWidget` 据此卸载按键过滤器与 `destroyed` 回调、刷新空状态，并在被拖/被按卡片被摘走时收尾对应状态——跨网格转移后，卡片完全归属新网格，原网格不再截获其按键。该路径的 `dragCanceled` 会等到转移调用返回后才发出，槽函数可以安全销毁卡片。

### Fixed

- 跨网格转移期间的取消通知改为递延：`widgetRemoved` 发生在 Qt 的 `QLayout::addChildWidget()` 内部，同步发出 `dragCanceled` 时槽函数若销毁卡片，Qt 返回后继续访问已释放对象（独立复现为 SIGSEGV）。拖拽内部状态仍同步收尾，`dragCanceled` 排队到转移调用栈之外发出，重复调度只发一次；新拖拽开始前会先补发排队中的取消。
- 示例的 `style.qss` 复制改为示例目标的构建依赖（独立目标 + `add_dependencies(YJDragGridDemo → YJDragGridDemoStyle)`，`copy_if_different`）：`POST_BUILD` 只在示例重链时执行，单独修改 QSS 会留下过期副本；方向反了则 `--target YJDragGridDemo` / IDE 单目标构建会漏掉复制。现在单独构建示例也先同步样式。文档中的多配置测试命令统一补上 `-C Release`。
- `targetIndexAt()` 的占位槽补偿改为只认实际生效的占位（`hasActivePlaceholder()`）：忽略项已被移出布局或占位索引失效时，静态槽序号里没有被跳过的格子，此前仍按「忽略项非空」减一，落点会前移一格。命中计算与 `setGeometry()` 现在共用同一套占位判定。
- 键盘拖拽在嵌套滚动容器中滚错位置：网格位于滚动区内容容器的内部布局时，`ensurePlaceholderVisible()` 把网格坐标经 `mapFrom()` 反向映射（后代当祖先），Qt 5 debug 构建断言、release 构建解引用空指针崩溃，Qt 6 下占位符落点偏移。现在经全局坐标中转映射到内容坐标系，`setScrollArea()` 指定无父子关系的滚动区同样成立。
- 手工 `QLayout::addItem(new QWidgetItem(w))` 加入的控件没有成为网格子控件：`parentWidget()` 为空，`show()` 会把它显示成独立窗口，销毁也不随宿主回收。`addItem()` 现在与 `insertWidget()` / `QLayout::addWidget()` 一样调用 `addChildWidget()`。
- 只按下卡片、未越过拖拽阈值时隐藏网格，按下态会残留到重新显示：开启鼠标跟踪后，一个无按键的移动事件就会误启动拖拽并隐藏卡片。`Hide` 现在连同按下态一起清理，鼠标移动启动拖拽前也会校验左键仍按住，释放事件丢失时不会按过期状态起拖。
- `dragFinished(QWidget *, int, int)` 在顺序信号槽函数销毁被拖卡片时改传 `nullptr`：此前缓存的裸指针在被 `itemMoved` / `orderUpdated` / `orderChanged` 的槽 `delete` 后仍会交给 `dragFinished`，调用方一访问就崩溃。现在全程用 `QPointer` 观察，销毁后按空指针通知。
- 拖拽中被拖卡片的尺寸约束不再随隐藏丢失：`QWidgetItem` 对隐藏控件返回零最小尺寸，独占最大约束的卡片一被拾起，单元格、行高、占位符与滚动范围就整体收缩。布局现在按可见口径补算被忽略控件的最小尺寸。
- `QLayout::setAlignment()` 现在生效：布局此前另存一份对齐字段，`addWidget()` 之后再设置或修改对齐不会反映到几何。对齐统一读写布局项自身的 `alignment`，与 `addWidget()` 的 `alignment` 参数共用同一来源。
- 安装导出的头文件路径改用 `CMAKE_INSTALL_INCLUDEDIR` 并提前引入 `GNUInstallDirs`：自定义安装目录后，导出目标此前仍固定指向 `include`，下游项目找不到头文件。
- `SOVERSION` 在 0.x 期间带上次版本号（当前为 `0.7`）：0.x 次版本会改公共 API 或类布局，此前固定为 `0` 会让 Linux 旧程序静默加载 ABI 不兼容的新库；1.0 起回到按主版本。
- 安装产物 consumer 测试不再自行 `find_package(QT NAMES Qt6 Qt5)`：包配置已按构建时主版本 `find_dependency(Qt<major>)`，二次选择会在使用 Qt5 安装包且机器同时装有 Qt6 时把两套 Qt 同时拉进链接。现在只链接 `YJDragGrid::YJDragGrid`。
- `moveWidget()` 取消拖拽后改用原卡片身份重新换算索引：此前缓存的布局索引在 `dragCanceled()` 槽函数增删或重排卡片后已经过期，会移动错误的卡片并发出与实际顺序不符的 `itemMoved` 索引；原卡片或目标卡片已不在网格时现在返回 `false`。
- 析构时按全部子控件断开 `destroyed` 连接：宿主直接经 `layout()->takeAt()` 摘走的控件已不在 `widgets()` 里，但仍是网格子对象，此前会在网格析构时回调进成员已销毁的对象。
- 子控件被重父化移出卡片时同步摘除按键过滤器：此前移出后的控件仍会被网格截获方向键等按键，拖拽进行中会错误移动占位符。
- Space 键的输入控件豁免只覆盖事件过滤器：焦点在 `QSlider`、可聚焦 `QScrollArea` 等不消费 Space 的控件上时，按键会沿父链传播到网格，仍会把卡片拾起。现在键盘拾取入口按当前焦点再判一次，与文档承诺一致。
- 经 `layout()->addWidget()` / `addItem()` 直接加入的卡片缺少容器层接线：外部销毁时空状态不刷新，拖拽中销毁还会让 `finishDrag()` / `cancelDrag()` 解引用已销毁的卡片。现在由布局统一发出 `widgetAdded()`，两种入队路径共用同一套接线。
- 几何动画在目标恰好等于控件当前几何时提前返回，没有停止仍在跑向旧目标的动画：极端重排或拖拽中卡片会继续滑向过期位置。现在到位时先停掉残留动画。
- 拖拽中容器被隐藏时未收尾：`Hide` 后收不到鼠标释放，卡片会一直保持隐藏。现在隐藏时按取消结束拖拽；析构阶段不再进入该逻辑。
- 作为子目录被宿主直接 `find_package(Qt5/Qt6)` 引入且开启示例时，`QT_VERSION` 未定义会让 `examples/basic/CMakeLists.txt` 的版本判断展开失败；顶层现在按已选定的主版本兜底定义。

## [0.6.0] - 2026-11-30

### Added

- `scrollArea()` / `setScrollArea()`：显式指定边缘自动滚动所用的滚动区域，或在传入 `nullptr` 时主动关闭它。未显式设置时按父级链解析最近的 `QScrollArea`，因此把网格放进滚动区即可，不必再用构造函数注入。解析发生在拖拽开始时而不是构造时——常见接入顺序是先 `new` 网格再交给滚动区布局，构造那一刻父级链还不完整。
- 全部 16 个 `Q_PROPERTY` 补齐 `NOTIFY` 信号：此前只有 READ / WRITE，属性系统只能写不能观察，Designer、QML 绑定与依赖变更通知的宿主都收不到变化。信号携带钳位后实际生效的取值，重复设置同一值不再发出；`compactWhenSparseEnabled` 与 `fillIncompleteRowEnabled` 读同一个标志，两个通知成对发出。
- 回归测试覆盖滚动区域的解析规则：无祖先时为 `nullptr`、中间隔一层普通容器仍可解析、`setScrollArea()` 优先于父级链、`setScrollArea(nullptr)` 不再回落到父级链。

### Changed

- **破坏性：构造函数改为 `DragGridWidget(QWidget *parent = nullptr)`。** 原签名 `(QScrollArea *, QWidget *)` 让 Qt Designer 提升控件无法编译——`ui_*.h` 生成的是 `new DragGridWidget(parentWidget)`，`QWidget *` 不能隐式转换为 `QScrollArea *`，而 README 又声称属性可直接用于 Designer。迁移：`new DragGridWidget(scrollArea, parent)` → `new DragGridWidget(parent)`（网格位于该滚动区内时行为不变，自动滚动会自行解析），需要指向别的滚动区时再 `setScrollArea()`。旧签名没有保留兼容重载：`DragGridWidget(nullptr)` 会在两个单参重载之间产生歧义，而只保留单参 `QScrollArea *` 重载又会让 `new DragGridWidget(scrollArea)` 静默降级成"没有自动滚动"，两种保法都比一次编译错误更难查。按语义化版本，本项要求下一次发布提升次版本号（0.6.0）。
- 包版本兼容级别按主版本分流：0.x 用 `SameMinorVersion`，1.0 起回到 `SameMajorVersion`。此前 `find_package(YJDragGrid 0.4)` 会接受 0.5，而 0.4 → 0.5 改过类布局与 `insertWidget()` 索引语义，等于让调用方静默拿到不兼容版本。
- 安装规则补装 `LICENSE` 与 `README.md` 到 `share/YJDragGrid`：安装树此前不含许可证全文，不满足 MIT 对分发的要求，vcpkg/Conan 端口也无从取用。
- 安装产物 consumer 增加 `scrollArea()` 断言：新增访问器在安装后的链接路径上也要被验证一次。
- README 新增「快速接入」并前置到构建说明之前（`FetchContent` 片段、三步最小接入、五条接入注意），「作为库使用」只保留弃用说明：原结构把接入步骤排在"如何构建本库"之后，对只是想用一下的读者是多余的一跳。
- README 进一步压缩为上手页：拖拽手柄、键盘、外观、完整 API、构建/安装与适用场景移入 `docs/guide.md`（英文对应 `docs/guide.en.md`），首屏只保留快速接入与验收清单。
- 作为子目录引入时跟随宿主已选定的 Qt 主版本：判据是宿主是否已经建出 `Qt5::Widgets` / `Qt6::Widgets`，只有宿主完全没表态时才自己挑最新的。此前无条件 `find_package(QT NAMES Qt6 Qt5)` 会在宿主用 Qt5、机器又装了 Qt6 时把本库链到 `Qt6::Widgets`，两套 Qt 进同一个可执行文件：Windows 上是重复符号，Linux 上是两套运行时互相顶替符号，报错都不指向真正的原因。用目标而不是 `QT_VERSION_MAJOR` 作判据，是因为直接写 `find_package(Qt5 ...)` 的宿主不会定义该变量，但一定会留下目标。
- CI 的 `warnings`（GCC/Clang `-Werror`）job 转为阻塞项：run 46362207074 上 `Build with -Werror` 已为 success，原先"等 runner 编译器稳定"的条件满足。非阻塞的 `-Werror` 只是记录告警，拦不住新告警合入；`CONTRIBUTING.md` 的说法同步改为"CI 会阻塞"。
- 配置类 setter 在钳位后取值未变化时提前返回，跳过无谓的 `updateGeometry()` 与占位符重算。`setDragEnabled()` 例外：它保留原有清理路径，重复调用仍会复位 Pressed 状态，避免在收紧判重时顺带改掉既有行为。
- README 首屏改为按「边界情况是否收干净」定位，并补一张与 `QGridLayout` / `QListView` 的选择对照表：此前的首屏卖点（拖拽重排、自动滚动、可配置列数）是同类组件的标配，没有回答「为什么选这个库」。
- 新增 `CMakePresets.json`（`debug` / `release` / `vs2022` / `sanitizers`）：Qt 路径从 `QTDIR` 读取，不必在仓库里写死本机路径；README 构建段改为 presets 优先，手工命令保留。
- `cmake_minimum_required` 改为 `3.16...3.28` 区间写法：消费者门槛仍是 3.16，而新版本 CMake 按 3.28 的策略语义配置，不再停在 3.16 的旧默认行为。
- `yjdraggrid_apply_warnings()` 现在覆盖 MSVC：CMake 3.24+ 下启用 `/W4` + `/external:anglebrackets` + `/external:W0`，`YJDRAGGRID_WARNINGS_AS_ERRORS=ON` 时追加 `/WX`；更早的 CMake 保持沉默，避免第三方告警淹没本库诊断。CI 新增 `warnings-msvc` job，以阻塞方式构建这条此前无人验证的分支。
- `docs/release.md` 的发布清单增加「确认 tag 指向的提交已通过 CI」一步：0.5.0 之前的发布断层，缺的正是这道检查。

### Fixed

- 拖拽进行中调用 `setDragEnabled(true)`（即设成当前值）会把状态机打回 Idle 却不清理 UI：卡片保持隐藏、占位符与拖拽镜像残留，松开鼠标也走不到落位，卡片再也回不来。现在值未变化时只复位尚未越过阈值的按下，进行中的拖拽不受影响。

### Deprecated

- `<DragGridWidget.h>` 与 `<DragGridLayout.h>` 两个兼容头标记弃用：它们用 `using` 把符号注入全局命名空间，新代码应当用 `<YJDragGrid/...>` 的命名空间路径。包含时打印提示而不是发 `[[deprecated]]` 警告——后者在 `-Werror` 下会直接打断仍在用旧路径的项目，而迁移窗口期内应当只是提醒。1.0 删除。

## [0.5.0] - 2026-11-30

> 0.4.0 的 tag 与 GitHub Release 此前未创建，本版本是这条线上的首个发布产物，
> 内容包含 0.4.0 的全部改动。

### Added

- `isDragging()`：查询当前是否处于拖拽中（鼠标与键盘拖拽都算）。`dragStarted` 槽内已为 `true`，`dragFinished` / `dragCanceled` 槽内为 `false`，业务层无需自己维护影子状态。
- `widgetCount()`：只数受管控件（不含 spacer 等非 widget 项）。`count()` 仍返回布局项数；示例里的「第 N / 共 M 张」标签此前用 `count()` 拼，布局里一旦有 spacer 就会显示成错的张数。

### Changed

- `YJDRAGGRID_INSTALL` 默认值改为 `${YJDRAGGRID_IS_TOP_LEVEL}`：作为子目录被引入时默认不安装，避免宿主执行 `install` 时把本库的头文件与导出文件塞进它的安装树。顶层构建行为不变。
- `DragGridLayout::setGeometry()` 只在占位槽有效时跳过忽略项（忽略项仍在布局中且占位索引有效）。此前只设 `ignoredWidget` 而不设占位索引会让该项被跳过却无人顶替，视觉槽位比实际项数少一个，行数与不完整行拉伸按多一项计算。
- 占位索引的「锚点 ↔ 视觉序号」换算收拢为 `visualIndexFromAnchor()`：插入、显式移除、外部销毁三条维护路径此前各自复制了同一段换算与钳位逻辑，改一处漏两处的风险随路径增加而升高，现在共用同一实现。
- CI 新增 `sanitizers` job：在 Ubuntu + Qt 6.8 下以 `-fsanitize=address,undefined` 构建并运行全部用例。Qt 在 offscreen 平台会保留字体与缓冲区分配，因此只关闭 leak 检测，use-after-free、越界与未定义行为仍作为阻塞项。
- 版本号提升到 `0.5.0`：新增 `isDragging()` / `widgetCount()` 公共 API，`YJDRAGGRID_INSTALL` 的默认值随构建方式变化，按语义化版本在 0.x 线上提升次版本号。0.4.0 的内容包含在本版本内，共享库方式的类布局与元对象仍有变化，下游需重新编译。

### Fixed

- 析构期 `destroyed` 回调的防护此前是空操作：`disconnect(this)` 断开的是本对象作为**发送者**的连接，接收者一侧一条都没断。受管控件在 `~QWidget` 中销毁（早于 `~QObject` 的连接清理），卡片仍会回调进已结束生命周期的成员，读到过期值就会访问已删除的布局对象。改为按发送者逐条断开（`disconnect(managed, nullptr, this, nullptr)`）。0.4.0 中「析构时断开以容器为接收者的所有连接」一条描述的是预期行为，实现并未生效。
- 拖拽期间网格不持有键盘抓取：`clearFocus()` 之后没有任何控件持有焦点，被拖卡片又被隐藏，`Escape` / 方向键 / `Enter` 会投递给窗口而不是网格——鼠标拖拽时按 `Escape` 通常取消不掉，键盘拖拽的后续按键也会丢失。现在鼠标与键盘两条路径都调用 `grabKeyboard()`，结束、取消或销毁时归还。原有 Escape 用例用 `QTest::keyClick(&grid, ...)` 直接投递，绕过了真实路由，因此一直没有暴露该缺口。
- 几何动画在同一目标的重复布局里被反复重启：每次 `setGeometry()` 都 `stop()` + `start()`，缓动进度清零。拖拽过程中的每个布局 pass（占位符移动、视口滚动、容器缩放）都会让卡片从当前位置重新开始挪，看起来永远追不上目标槽位。现在目标矩形与时长都未变时直接跳过重启。
- 键盘拖拽时拖拽镜像停在原格不动：镜像只在鼠标移动路径（`updateDragFeedback()`）上更新。现在键盘移动占位符时把镜像对齐到占位符中心，镜像不再像一张没被拾取的卡片僵在原位。

## [0.4.0] - 2026-11-16

### Added

- 拖拽生命周期信号：`dragStarted(QWidget *)`、`dragPlaceholderChanged(int)`、`dragCanceled()`、`dragFinished(QWidget *, int from, int to)`。`dragFinished` 与 `dragCanceled` 互斥，顺序信号先于 `dragFinished` 发出，落点未变时 `dragFinished` 仍发（`from == to`）。
- `setDragHandleProvider()`：按卡片解析自己的拖拽区域，返回 `nullptr` 的卡片整张可拖拽；设置解析器后全局 `setDragHandle()` 不再生效。解析在每次按下时进行，进行中的拖拽不受切换影响。
- 查询与重排 API：`widgetAt(index)`、`indexOf(widget)`、`moveWidget(from, to)`。`moveWidget()` 的两个索引都必须是现存位置（越界返回 `false`，不做静默收敛），被拒绝的调用不改动任何状态；成功移动前会先取消进行中的拖拽，随后发出 `itemMoved` / `orderUpdated` / `orderChanged`。

### Fixed

- `itemMoved` / `orderUpdated` / `orderChanged` 仅在控件的 `widgets()` 索引真的变化时发出：此前按 `moveItem()` 的返回值判定，拖拽只跨越 spacer 等非 widget 项时会发出 `itemMoved(from, from)`，违反"仅当最终顺序变化才发信号"的公开契约。
- 空网格现在保留约 120 px 的建议高度（`sizeHint()` 与 `heightForWidth()` 同时抬高，`minimumSize()` 仍只含边距）：此前网格放进普通布局会被压成 0 高，空状态提示得到无效矩形而永远不可见。
- 未传入 `QScrollArea` 时不再启动自动滚动定时器：`autoScroll()` 首行即返回，16 ms 定时器空转只白占 tick。
- 析构时断开以容器为接收者的所有连接，不再依赖 `m_destructing` 标志阻止 `destroyed` 回调进入已析构对象：基类析构销毁卡片时，本类成员（含该标志自身）已经结束生命周期。
- `m_pressWidget` 改用 `QPointer` 持有：与 `m_draggedWidget` 一致，按下目标被业务层移出网格或销毁后不再留下悬垂指针。
- `DragGridLayout::addItem()` 拒绝重复入队的控件：手工 `addItem()` 加入已在布局中的控件会留下两个布局项，而 `removeDestroyedWidget()` 只摘除首个匹配项，残留项会在下次布局计算中解引用已销毁控件。
- spacer 等非 widget 布局项在空闲与拖拽状态下占用同一槽位：修复前空闲布局会因与空的 `m_ignoredWidget`（`nullptr`）比较而跳过它们，拖拽开始时后续卡片整体跳一格。
- 键盘拖拽进行中按下鼠标左键不再覆盖拖拽状态机：此前被隐藏的卡片会永久丢失、拖拽镜像残留，且 `Escape` / `Enter` 全部失效。现在先取消键盘拖拽，再按正常流程判定本次按下。
- 几何动画结束后释放 `QPropertyAnimation` 对象：此前只摘除表项，动画对象以卡片为父对象长期留存，每次重排都会新增一批。
- 卡片加入网格之后才创建的子控件也会安装按键过滤器（`ChildAdded`）：此前运行期构建的按钮会吞掉 `Space`，使该卡片无法用键盘拾取。
- 边缘自动滚动把边缘距离收窄到视口尺寸，并按 `qint64` 计算平方，消除 `margin * margin` 的整型溢出。
- 键盘拖拽改用 `QApplication::focusWidget()` 判定焦点，不再因 `QWidget::focusWidget()` 返回过期结果而拾取到错误的卡片。
- 键盘拖拽期间不再触发边缘自动滚动：`autoScroll()` 仅在鼠标抓取有效（真实鼠标拖拽）时执行，键盘拖拽的视口滚动仍由占位符可见性保证。
- 外部直接销毁受管控件（不经 `removeWidget()` / `deleteWidget()`）时，`DragGridLayout` 自动摘除对应布局项并清理动画表项，消除布局计算中的 use-after-free。
- 拖拽中的控件被外部销毁时，`DragGridWidget` 安全终止拖拽并清理占位符、镜像与鼠标抓取状态。
- `setPlaceholderOpacity()` 现在同步更新占位符脉冲动画的关键帧，避免脉冲仍在旧透明度区间振荡。
- 几何动画所属控件被销毁后，`m_geometryAnimations` 中的残留条目会被清理。
- 拖拽容器在拖拽未结束时被销毁不再解引用已销毁的内部对象（析构期间 `destroyed` 回调直接退出）。
- 启动拖拽时若焦点在被拖拽控件上，先收走焦点再隐藏，避免 Qt 6.9+ 的 QScrollArea 因焦点转移滚动视口，导致拖拽一开始内容就跳走。
- 边缘自动滚动改用真实光标位置（`QCursor::pos()`）计算：内容滚动后不再依据过期坐标漂移，鼠标静止在边缘时可持续滚动；速度在边缘处饱和于 `autoScrollMaxSpeed`，远离边缘不会无限加速。
- 外部销毁受管控件现在会立即刷新空状态提示与几何约束（含拖拽进行中销毁非拖拽控件的情形），不再等到下一次交互。
- 拖拽启动失败（如按住的控件已被程序移除）不再把状态机卡在拖拽中，Esc 与后续拖拽均可正常工作。
- `takeWidget()` / `takeAt()` 移除控件时会断开 `destroyed` 连接，避免移除后的销毁触发无效回调。
- 高 DPI 缩放下拖拽镜像按设备像素比正确生成：修复 150%/200% 缩放时镜像缩为一半、锚点同时偏移的问题。
- 边缘自动滚动期间，拖拽镜像与占位符按真实光标位置同步刷新，不再随内容一起漂离光标。
- 拖拽落位的目标几何完全由布局计算，`finishDrag()` 不再用可能过期的布局几何手工推算矩形；落位只保留一条几何动画，消除抖动与错误尺寸。
- 启用拖拽时 `Space` 由网格优先接管，焦点停在卡片内按钮上也能开始键盘拖拽，不再误触按钮（例如示例中的关闭按钮）。
- `clear()` 改用 `takeAt()` 循环，布局中存在非 widget 项（如 spacer）时不再死循环。
- 运行期修改卡片 `minimumSize` 后布局立即按新尺寸排布：移除无法可靠失效的最小单元格缓存。
- 占位符改为 `QFrame` 并提供内置默认外观，未提供 QSS 时也能看到拖拽落点。
- `takeWidget()` / `removeWidget()` 在布局含非 widget 项时按控件重新换算布局索引，不再摘错对象或返回空。
- 拖拽期间删除其他卡片后，占位索引会收回有效槽位，不再出现卡片挤进同一格。
- 键盘拾取不再抢占卡片内输入框、下拉框、滑块与滚动区域的 `Space`，空格输入保持可用。
- 修复快速拖拽（一两个 move 事件即释放）时落点向右过冲一位的问题：`targetIndexAt()` 现在对被保留的占位槽做补偿，返回值直接可用作 `moveItem()` 的目标索引，向左拖与向右拖的半区语义对称。悬停被拖项自身单元格不再触发重排。
- 经基类 `QLayout::addWidget()`（非虚函数）或手工 `addItem()` 加入的控件现在与 `insertWidget()` 路径一样受生命周期管理：外部销毁后布局项自动摘除，`count()` 不再虚高。
- 拖拽期间删除其他卡片后，占位符几何立即跟随布局重排刷新，不再停留在删除前的旧矩形等待下一次鼠标移动。
- `setPlaceholderPulseDuration(0)` 不再启动（或拖拽中改 0 时立即停止）无限循环的脉冲动画，消除 `duration=0` + `loopCount=-1` 占满事件循环 tick 的忙转风险。
- 拖拽落点的占位槽补偿基准由被拖项原始索引改为当前占位索引：占位符移动后的稳态拖拽落点不再过冲，悬停占位格任意半区占位符都原地不动（落点恒等于光标左侧已渲染项数）；快速释放行为不变。
- 拖拽过程中容器尺寸、列数或单元格尺寸变化后，占位符立即按新布局重算，不再停留在旧矩形。
- 拖拽期间插入或删除占位槽之前的卡片时，占位索引随锚点迁移，落点不再偏移；被忽略项位于槽位之前时删除紧邻槽位项目的边界也已覆盖。
- 取消拖拽不再按拖拽起始索引回移卡片：期间外部增删卡片后按 `Escape` 或调用 `setDragEnabled(false)` 不会打乱顺序。
- `removeWidget()` / `deleteWidget()` 先按 `widgets()` 顺序换算公共索引再调用 `takeWidget()`，布局含 spacer 时不再误删其他卡片。
- 自动滚动边缘距离限制为视口较小边的一半，避免上下（或左右）边缘区重叠导致光标在视口中部仍持续滚动。
- 占位符脉冲时长从 0 改回正值时立即恢复动画；停止脉冲后透明度恢复为基础值，不再停在中间帧。

### Changed

- `insertWidget()` 改为按 `widgets()` 顺序解释索引，与 `takeWidget()` 一致；存在 spacer 等非 widget 布局项时不再出现插入与取出位置错位。`addWidget()` 仍追加到布局末尾。
- 补充 `dragHandle` 使用约束文档：手柄子树内不应放置会接受鼠标事件的控件（如按钮），否则按下事件不会到达网格。
- `itemMoved(int from, int to)` 的索引改按 `widgets()` 控件序报告，与 `orderUpdated()` 保持一致；布局含非 widget 项时不再错位。
- 空状态改为按控件数判断：布局里只剩 spacer 时也会显示提示（`count()` 仍返回布局项数量，语义未变）。
- `setGhostScale()` 增加 `3.0` 上限，避免按面积增长的镜像位图占用过多内存。
- `DragGridLayout` 补齐 `Q_OBJECT`，`qobject_cast` 可以识别该类型。
- 构造 `DragGridWidget` 时注册 `QList<QWidget *>` 元类型，`orderUpdated` 可直接用于队列连接。
- Windows CI 测试改用 offscreen 平台，与 Unix 保持一致。
- CI 在 Unix 上构建安装产物 consumer 后实际运行它：其返回码承载断言（`columnCount == 2`），此前只构建从未执行。
- `docs/api.md` 补充 `DragGridLayout` 的公开契约（索引空间、占位槽、`targetIndexAt` / `moveItem`、几何动画），此前只覆盖 `DragGridWidget`。
- README 英文版补齐"定位与未来计划"章节与项目结构说明，与中文版对齐。
- 补充回归测试：`dragHandle` 手柄过滤、拖拽中 `clear()`、边缘自动滚动、`equalCellSizeEnabled(false)` 布局、空网格建议高度——这些路径此前没有自动化覆盖。
- 版本号提升到 `0.4.0`：`insertWidget()` 索引语义调整与新增信号属于公共 API 变化，按语义化版本发布次版本号。以共享库方式构建（`-DYJDRAGGRID_BUILD_SHARED=ON`）时类布局与元对象均发生变化，下游需重新编译，不能与 0.3.0 的二进制混用。
- 安装产物 consumer 增加对新信号、手柄解析器与查询/重排接口的断言，CI 在 Unix 与 Windows 上都会实际运行它。

## [0.3.0] - 2026-07-01

### Added

- `DragGridWidget` exposes main configuration options through `Q_PROPERTY`.
- Added `itemMoved(int from, int to)` and `orderUpdated(const QList<QWidget *> &widgets)` for easier order persistence.
- Added public API contract and release checklist documentation.
- CI now verifies install/export metadata with `cmake --install`.

## [0.2.0] - 2026-07-01

### Added

- 新增键盘拖拽支持：`Space` 拾取、方向键移动、`Enter` 放下、`Escape` 取消。
- 新增可选 `dragHandle()` / `setDragHandle()`，可限制仅通过手柄控件启动拖拽。
- 新增自动滚动边距/速度、占位符透明度/脉冲时长配置。
- 新增不完整行填满整行能力：`setFillIncompleteRowEnabled()`，旧的 `setCompactWhenSparseEnabled()` 作为兼容别名保留。
- 演示程序新增列数、拖拽开关、不完整行填满、动画时长和清空卡片控制。
- 新增基于 Qt Test 的 `DragGridLayout` 和 `DragGridWidget` 单元测试。
- 更新项目预览图，展示最新拖拽和布局效果。

### Changed

- 将 `GridDragController` 状态合并到 `DragGridWidget`，并移除不再使用的控制器类。
- `finishDrag()` 现在会将被拖拽控件平滑动画到最终单元格。
- `autoScroll()` 不再标记为 `const`。
- 将拖拽清理逻辑收敛到 `cleanupDragUi()`，避免 `finishDrag()` 与 `cancelDrag()` 重复实现。
- CI 在 macOS 上改用 Qt 6.9.3，避开 Qt 6.8.0 与最新 macOS SDK 的 `AGL.framework` 链接问题。

### Fixed

- 键盘拖拽不再抓取鼠标；使用方向键移动占位符时，视口会自动滚动。
- 拖拽手柄检测改为沿父级链查找，提高嵌套控件场景的稳定性。
- `setPlaceholderOpacity()` 增加占位符控件未构造时的保护。
- 移除 `DragGridWidget.cpp` 中未使用的 `#include <QCursor>`。
- 子控件发出 `LayoutRequest` 时，`DragGridLayout` 会使最小单元格尺寸缓存失效。
- 几何动画完成后会从 `m_geometryAnimations` 移除，避免残留条目。
- 修复不完整行填满时拖拽占位符和实际控件几何不一致导致的错位。
- 修复原位置释放时复用拖拽镜像缩放几何导致的卡片重叠。
- 修复非中心点按下拖拽时镜像锚点跳动的问题。

## [0.1.0] - 2026-06-22

### Added

- 首次开源发布。
- 新增基于 `QLayout` 的自定义 `DragGridLayout`。
- 新增支持鼠标拖拽重排的 `DragGridWidget` 容器。
- 新增示例 `CardWidget` 和演示程序。
- 新增支持 Qt 5 / Qt 6 的 CMake 构建系统。
