# YJDragGrid API Contract

This document describes the public behavior of `YJDragGrid::DragGridWidget` and `YJDragGrid::DragGridLayout`.

For the Chinese version, see [api.zh.md](api.zh.md).

## Ownership

- `addWidget()` appends a widget at the end of the layout item list; `insertWidget(index)` inserts by `widgets()` order and clamps out-of-range indices to the valid range. The widget remains a Qt child of the grid container. Adding a widget shows it: even a widget the caller hid explicitly becomes visible once it joins the grid. To keep a card hidden, hide it after adding it.
- `removeWidget()` removes the widget from the grid and clears its parent. It locates the widget by pointer, so non-widget layout items do not affect it. The widget is hidden and the caller owns it afterwards.
- `takeWidget(index)` removes and returns the widget at the requested `widgets()` index. The returned widget is hidden and has no parent; call `show()` before displaying it outside the grid — re-adding it to a grid shows it automatically.
- `deleteWidget()` removes the widget and schedules it for deletion with `deleteLater()`.
- `clear()` removes every layout item and schedules each managed widget for deletion with `deleteLater()`. An active drag is canceled first. Non-widget items (for example spacers added through `layout()->addItem()`) are deleted with their layout item.
- `count()` returns the number of layout items, including non-widget items. `widgets()` returns the managed widgets only; its order is the index space used by `insertWidget()` and `takeWidget()`, so when spacers are present `count()` can be larger than `widgets().size()`. The empty state is driven by `widgets()`, so a grid holding nothing but a spacer still shows its empty-state label.
- If a managed widget is destroyed externally (without `removeWidget()` / `deleteWidget()`), the grid automatically removes it from the layout, cleans up, and refreshes the empty state immediately. If that widget was being dragged, the drag is terminated safely. Do not rely on this for normal removal; use the ownership API above.
- Destroying the grid container while a drag is active is safe; drag UI state is reset during destruction and never touches already-destroyed internals.

## Ordering

- `widgets()` returns widgets in their current visual order.
- User-driven reorder emits all reorder signals only when the final order changes.
- `itemMoved(int from, int to)` reports the original index and final index of the moved widget in the `widgets()` order, so it always matches the list delivered by `orderUpdated()`, even when the layout also holds non-widget items.
- `orderUpdated(const QList<QWidget *> &widgets)` reports the complete order after the move.
- `orderChanged()` is the source-compatible legacy notification signal.

## Query and Reorder

- `widgetAt(index)` returns the widget at a `widgets()` index, or `nullptr` when the index is out of range.
- `widgetCount()` returns the number of managed widgets, i.e. `widgets().size()`. `count()` counts layout items and is larger once spacers are present, so it is the wrong source for a card total.
- `DragGridWidget::indexOf(widget)` returns the `widgets()` index of a widget, or `-1`. Non-widget layout items never affect this index; the layout-level `DragGridLayout::indexOf()` is a different index space and does count them (see [Layout](#layout)).
- Only `widgetAt()` and `DragGridWidget::indexOf()` build the widget list on every call; `widgetCount()` and `DragGridLayout::indexOf()` iterate layout items directly. A loop that walks the whole grid should still take one `widgets()` snapshot instead of querying per index.
- `moveWidget(from, to)` moves a widget to its final position in `widgets()` order. Both indices must be existing positions: out-of-range values return `false` instead of being clamped, so a caller's index bug cannot silently degrade into "move to the end". A move that would not change the position returns `false` and changes nothing.
- `moveWidget()` behaves like a user reorder as far as signals are concerned: a successful move cancels an active drag first (emitting the usual `dragCanceled()`), then emits `itemMoved`, `orderUpdated` and `orderChanged`. Because `dragCanceled()` slots may add, remove or reorder cards, the move is re-resolved by card identity after the cancel: if the original card or the target card is no longer in the grid, the call returns `false` and no reorder signals are emitted. If a slot starts a new drag, the call likewise returns `false`, leaving the new drag and the order untouched. Calls rejected up front (out-of-range indices or an unchanged position) change nothing, including the drag state.

## Dragging

- `isDragging()` reports whether a drag is in progress (mouse or keyboard). It is already `true` inside a `dragStarted` slot and `false` on entry to `dragFinished` / `dragCanceled` slots (it becomes `true` again inside the same slot only if that slot itself starts a new drag), so business code can gate its own actions without keeping a shadow flag. The `Pressed` state before the threshold is not reported as dragging.
- `dragHandle` restricts where a mouse drag can start: only the handle itself or its descendants can pick up a card. The handle must live inside a card that is already added to the grid; a handle outside every card prevents mouse dragging from starting. Handles only restrict mouse drags; keyboard `Space` pick-up ignores handles.
- `setDragHandleProvider(provider)` resolves a handle per card instead. The provider receives the card the press landed on and returns that card's drag area, or `nullptr` to make the whole card draggable. Setting a provider disables the global `dragHandle` completely: a card the provider answers `nullptr` for is not restricted by it. Providers run on every press, so they must be cheap and must not create or delete widgets.
- The handle subtree must not consume mouse presses. Controls such as `QPushButton` accept the press before the grid sees it, so pressing them never starts a drag; use a passive widget (for example a `QLabel`) as the handle, or make interactive handle children mouse-transparent when clicking them is not required.
- Dragging starts only when `dragEnabled` is true.
- `dragThreshold` values below zero are treated as zero.
- `ghostScale` is clamped to the range `1.0`–`3.0`.
- Calling `setDragEnabled(false)` while dragging cancels the drag; the existing order is left unchanged.
- Calling `removeWidget()`, `deleteWidget()` or `takeWidget()` for the dragged widget cancels the drag before removal.
- Canceling a drag (`Escape`, `setDragEnabled(false)`, or removing the dragged widget) never reorders the cards; additions or removals made through the API during the drag are preserved.
- Starting a drag never scrolls the viewport: if the dragged widget holds focus, focus is cleared before it is hidden, so Qt's focus-driven scroll-to-widget does not jump the content.
- Hiding the grid while a card is pressed or dragged drops that state: a hidden container never receives the matching mouse release, so a stale press cannot start a drag after the grid is shown again, and an active drag is canceled.
- The placeholder follows layout changes during a drag: resizing the container or changing `columnCount`, `minimumCellSize`, `equalCellSizeEnabled` or `fillIncompleteRowEnabled` recomputes its geometry immediately, and inserting or removing other widgets keeps it anchored to the same card boundary. During a keyboard drag the ghost is recentered on the refreshed placeholder as well; a mouse drag keeps the ghost under the pointer.
- A mouse drop commits the position of the release event, not the position of the last `MouseMove`: if the release coordinate differs from the last drag feedback position (event compression can drop the final move), the placeholder is refreshed from the release event before reordering. If the coordinate is unchanged, the slot already maintained through layout changes is kept, so a drop after external insertions or removals still lands on the anchored boundary.
- Edge auto-scroll requires a scroll area target, see [Scroll Area](#scroll-area); without one the grid still reorders but never scrolls. It runs only during mouse drags and tracks the real cursor position (`QCursor::pos()`), so it keeps scrolling while the mouse rests at the viewport edge; the step speed saturates at `autoScrollMaxSpeed`. The configured `autoScrollMargin` is capped at half the smaller viewport dimension, so opposite edge zones cannot overlap. Keyboard drags scroll the viewport through placeholder visibility (`ensurePlaceholderVisible`); the placeholder rectangle is mapped to the scroll area's content widget through global coordinates, so this also works when the grid sits inside a content container rather than being the scroll area's widget itself, and when `setScrollArea()` points at an unrelated scroll area.
- While edge auto-scroll moves the content, the drag ghost and the placeholder are recomputed from the real cursor position, so the landing hint stays anchored under the pointer instead of drifting with the content.
- A mouse press while a keyboard drag is active cancels the keyboard drag first. The pressed card is then evaluated normally, so the hidden card is always restored and the state machine never keeps an orphaned drag target.
- While a drag is active the grid holds the keyboard grab (for mouse and keyboard drags alike). The dragged card is hidden and `clearFocus()` leaves no widget with focus, so without the grab `Escape`, the arrow keys and `Enter` would be delivered to the window instead of the grid. The grab is released when the drag finishes, is canceled, or the grid is destroyed.
- If the pressed widget is removed programmatically between press and drag start, the grid does not enter the dragging state; Esc and subsequent drags keep working.
- Any handler that runs synchronously while a drag starts (paint or child-added notifications during ghost creation, focus-out from `clearFocus()`, `hide()`, layout activation during placeholder placement, placeholder `show()`, or mouse-capture changes) can disable dragging, remove or delete the card, hide the whole grid, or start another drag. The start re-validates the card after every such stage, including once more after the final layout and placeholder updates and before returning to enter the `Dragging` state. An aborted start is rolled back without emitting `dragStarted` (or `dragCanceled` for the un-started attempt): partial ghost/placeholder/grab state is cleaned up, and if this attempt had already hidden the card and no drag is currently dragging that same card, it is shown again as long as it is still managed by the grid. A new drag started reentrantly by a handler is preserved with its own state intact. If the card was removed from the grid by the handler, the removal path decides its final visibility (for example `removeWidget()` leaves it hidden and unparented), and the subsequent mouse release cannot re-show it as a top-level window.
- When a drop changes the order, the widget animates from the ghost geometry to its final cell; a drop that leaves the order unchanged shows it directly at its slot. The target geometry always comes from the layout, never from a manually computed rectangle, so a stale layout geometry cannot leave a card at the wrong size.
- A `DragGridWidget` placed inside another one is treated as a single card by the outer grid. With `dragEnabled` true on the inner grid, mouse presses inside it are handled by the inner grid: inner mouse drags start inner-card drags and do not start a drag in the outer grid. With `dragEnabled` false on the inner grid (the default), the inner grid ignores mouse presses and they propagate to the outer grid, which can then drag the inner grid itself as one card. Keyboard handling stays with the inner grid because the outer one does not install key filters on a nested grid's subtree.

## Drag Signals

A completed drag emits, in this order:

1. `dragStarted(QWidget *widget)` — the card is hidden, the placeholder sits on its slot, the keyboard is grabbed and, for mouse drags, the mouse is grabbed too. The state machine is already in the dragging state when the slot runs, so it may safely call `setDragEnabled(false)`, `moveWidget()` or cancel.
2. `dragPlaceholderChanged(int index)` — the drop slot moved in response to drag feedback (mouse hover or arrow keys). Emitted only while a drag is in progress, only when the index actually changes, and always with the clamped value the layout is using. It is not emitted for the reset to `-1`, and external insertions or removals during a drag that shift the index automatically (while keeping the same card boundary) do not emit it either.
3. When the order changes, `itemMoved`, `orderUpdated` and `orderChanged` in that order.
4. `dragFinished(QWidget *widget, int from, int to)` — the card was dropped, with its `widgets()` index before and after the drop. `from == to` means the order did not change, in which case `itemMoved`, `orderUpdated` and `orderChanged` stay silent while `dragFinished` is still emitted. It is emitted after those reorder signals, so a slot can persist the new order first and tear down drag UI afterwards. If a slot of one of those reorder signals destroys the dragged card, `dragFinished` still fires but reports `nullptr` as the widget; do not access the card afterwards.

`dragCanceled()` takes the place of `dragFinished()` when a drag is abandoned instead of dropped. Common triggers include `Escape`, `setDragEnabled(false)`, removing the dragged card through `removeWidget()`, `deleteWidget()` or `takeWidget()`, calling `clear()`, hiding the grid mid-drag, and pressing the left mouse button during a keyboard drag. The order is unchanged. When the card is taken out through the layout itself (a direct `takeAt()` or a cross-grid transfer into another layout), the internal drag state is cleaned up synchronously, but `dragCanceled()` is queued and emitted only after the triggering call returns, so a slot that deletes the card cannot run while Qt is still moving it. On a direct layout `takeAt()` where the card is still a child of this grid, restoring its visibility is also deferred to the next event-loop turn (at the card's old coordinates) and `setFocus()` is not called; the card is no longer in the layout, so the caller must take over its placement/visibility to avoid overlapping cards that reflowed into its slot.

On entry to a `dragCanceled` or `dragFinished` slot `isDragging()` is `false`. A slot of `dragCanceled` may start a new drag: the new `dragStarted` begins emitting only after `dragCanceled` has started emitting. Pick-up attempts made synchronously during internal teardown (`show()`/`setFocus()`/`activate()` and other cleanup steps) or inside `itemMoved` / `orderUpdated` / `orderChanged` slots do not start a new drag; start the next drag after the terminal signal has returned.

`dragFinished` and `dragCanceled` are mutually exclusive: a drag ends with one or the other. Silent cleanup without either signal happens when the dragged card is destroyed directly while a drag is active or when the grid container itself is destroyed mid-drag, so a dying object is never handed to signal slots.

## Scroll Area

- The constructor takes a parent only, so a promoted Designer widget and code-built grids share one signature.
- `scrollArea()` reports the effective target: the value passed to `setScrollArea()` when it has been called, otherwise the nearest `QScrollArea` ancestor, otherwise `nullptr`.
- Ancestor resolution happens when a drag starts, not at construction. That order is deliberate: the usual integration is `new DragGridWidget` followed by `scrollArea.setWidget(grid)` or `layout->addWidget(grid)`, so the parent chain is still incomplete during construction.
- The resolved target is fixed for the whole drag. Reparenting mid-drag does not move auto-scroll to a different scroll area.
- `setScrollArea(nullptr)` is an explicit opt-out: auto-scroll stays off and ancestor resolution never runs again for this grid. A setter call during a drag takes effect immediately and starts or stops the scroll timer accordingly.
- `setScrollArea()` only affects auto-scroll. Placeholder visibility during keyboard drags uses the same target, so a grid whose keyboard drags are expected to scroll a viewport must have a target too.

## Keyboard

- `Space` picks up the focused card; arrow keys move the placeholder; `Enter` drops it; `Escape` cancels and leaves the order unchanged.
- A keyboard drag moves the drag ghost with the placeholder: there is no cursor to follow, and a ghost frozen on the card's original slot looks like the card was never picked up. A mouse drag keeps the ghost under the pointer instead.
- While `dragEnabled` is true, `Space` takes priority over the activation of focusable controls inside a card (buttons, checkboxes). Without this priority a focused close button would consume `Space` and activate instead of starting a keyboard drag.
- `Space` is left untouched for text inputs, combo boxes, sliders and scroll areas inside a card, so typing spaces keeps working. Those widgets are never turned into pick-up targets.
- Arrow keys, `Enter` and `Escape` are intercepted while a drag is active; `Escape` is also accepted when a mouse button is held down before the drag threshold (`Pressed`) to clear that pending press. Otherwise they keep their normal widget semantics.
- Key handling also covers widgets created after a card was added: the grid installs its filters on newly added descendants (`ChildAdded`), so a button built at runtime cannot swallow `Space` and block keyboard pick-up.
- When `dragEnabled` is false the grid does not intercept any key.

## Layout

- `columnCount` is clamped to at least `1`.
- `minimumCellSize` is clamped to at least `1x1`.
- Non-widget layout items (for example spacers added through `layout()->addItem()`) occupy a grid slot just like widgets, take part in drop-target calculation, and receive the slot rectangle through `QLayoutItem::setGeometry()`. They are not returned by `widgets()`; `count()` still includes them.
- Only widget items and spacer items are accepted. A nested layout (`item->layout()` is not null) is rejected with a warning and deleted, because its child widgets would bypass `widgets()`, the empty state, the key filters and `clear()`. A card's own internal layout is unaffected: `addWidget()` wraps the card, not its layout.
- A widget that is already managed by the layout is never added twice: `addItem()` refuses the duplicate item. Both a direct `addItem()` call and `QLayout::addWidget()` run `addChildWidget()`, so a card added through either path becomes a child of the layout's host widget and is destroyed with it.
- `equalCellSizeEnabled` expands cells to fill available row width. With it disabled, cells stay at the minimum cell width and the remaining width is left empty; cells are never shrunk below the minimum.
- `fillIncompleteRowEnabled` lets incomplete rows distribute their remaining items across the row.
- Alignment is stored on the layout item itself, the same value `QLayout::setAlignment()` writes. The `alignment` argument of `addWidget()` / `insertWidget()` and later `setAlignment()` calls therefore share one source of truth; changing the alignment after a card was added takes effect on the next layout pass. An axis without an alignment flag fills the cell, matching `QGridLayout`: giving only `Qt::AlignTop` keeps the full cell width and shrinks only the height to the item's size hint.
- While a card is dragged it is hidden, but its minimum-size contribution is kept. If the dragged card was the largest item, cells, row heights, the placeholder and the scroll range do not shrink during the drag.
- An empty grid keeps the empty state visible: `sizeHint()` and `heightForWidth()` report a preferred height of `120` px plus the contents margins, so the label is not squeezed into an invalid rectangle inside a plain layout. `minimumSize()` still reports the margins only, so the container can be compressed when the parent layout needs the space.
- Layout direction is ignored: cells are always placed left to right (alignment uses `QStyle::alignedRect` with `Qt::LeftToRight`), so right-to-left locales get the same geometry as left-to-right ones.

## Empty State

- `emptyText` controls the label shown when the grid has no managed widgets.
- `emptyStateVisible` controls whether the empty-state label can be shown.

## Appearance

- The placeholder is a `QFrame` with object name `GridPlaceholder`. It ships a default appearance (highlight-tinted translucent fill plus a panel frame), so drag feedback is visible without any stylesheet.
- Any `#GridPlaceholder` rule in a stylesheet overrides the default background and frame. A semi-transparent `background-color` is painted over the built-in fill, so use an opaque color when the exact tone matters.
- The empty-state label uses object name `GridEmptyState`; the drag ghost uses `GridDragGhost`.
- The drag ghost reproduces the source card at `ghostScale` and preserves the source device pixel ratio, so it stays sharp and correctly sized on high-DPI screens.
- `placeholderOpacity` is clamped to the range `0.0`–`1.0` and is also the base value for the pulse. `placeholderPulseDuration` controls the pulse animation; `0` disables it, switching back to a positive value while the placeholder is visible restarts it immediately, and stopping the pulse restores `placeholderOpacity`.

## Qt Properties

`DragGridWidget` exposes the main configuration options as `Q_PROPERTY`, so they can be configured and observed through Qt's property system. Every property has a `NOTIFY` signal, emitted with the clamped value that actually took effect and skipped when the assignment would not change the value. Under nested reentrant calls the outer call does not re-emit a value that an inner call already restored and notified.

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

`DragGridLayout` is exported and installed next to the widget, for callers that need the grid geometry without the drag machinery. The contract below is the part that survives a reimplementation of the drag state machine.

- Index spaces are distinct. `count()`, `itemAt()`, `takeAt()` and the layout-level `DragGridLayout::indexOf()` address every layout item, including non-widget items such as spacers; `widgets()` and `DragGridWidget::indexOf()` address widget items only. On `DragGridWidget`, `widgetAt()` / `takeWidget()` / `insertWidget()` / `indexOf()` / `moveWidget()` use the widget index space (with `widgetCount()` for the widget total), but `DragGridWidget::count()` itself returns the layout item count including non-widget items — do not use it as a widget index bound. Do not pass a layout-level index to `widgetAt()` or `takeWidget()`, or a widget index to `takeAt()`.
- Non-widget items occupy a slot and receive its geometry: they affect cell positions and drop-target calculation, and the layout hands them the cell rectangle through `setGeometry()` so custom items can lay their content out. Nested `QLayout` items are not supported and are rejected by `addItem()`.
- `cellRectForIndex(index, contentsRect)` returns the cell rectangle for a layout slot index. Non-widget items such as spacers occupy slots too, so the slot order matches the layout item order; during a drag the reserved placeholder slot is included in the count.
- `ignoredWidget` / `placeholderIndex` describe the drag-time slot reservation and are only meaningful together: while both are valid, `setGeometry()` skips the ignored widget, and `placeholderIndex` names the visual slot that reservation leaves behind. A placeholder index without an ignored widget reserves nothing; an ignored widget without a valid placeholder index does not hide anything either, because the slot count would otherwise be one short of the item count.
- `targetIndexAt(pos)` maps a container-local position to the insertion index accepted by `moveItem()`, including the compensation for a reserved placeholder slot. It returns `-1` when the layout has no geometry to hit-test against.
- `moveItem(from, to)` reorders layout items and reports whether the item actually moved. Both indices must address an existing layout item (`0` to `count() - 1`); an out-of-range index returns `false` without touching the order instead of being clamped to the first or last slot, so a caller's indexing bug is not silently turned into a move. It does not renumber an active `placeholderIndex`, so finish a drag by calling `moveItem()` and then resetting `ignoredWidget` and `placeholderIndex`.
- `widgetAdded(QWidget *widget)` is emitted for every widget that becomes a layout item, including widgets added through `QLayout::addWidget()` or a direct `addItem()` call. `DragGridWidget` uses it to install its `destroyed` hook and key filters, so all insertion paths behave like `addWidget()`.
- `widgetRemoved(QWidget *widget)` is emitted for every widget layout item taken out through `takeAt()`. That includes a direct `takeAt()` call, `QLayout::removeWidget()`, and the automatic removal performed when a card is added to another layout (a cross-grid transfer). The widget is still alive and the caller still owns the layout item. It is not emitted when the widget is destroyed or when the layout itself is destroyed. `DragGridWidget` uses it to drop its key filters and `destroyed` hook, to cancel a drag whose card was taken, and to refresh the empty state, so a moved card is fully owned by its new grid. A drag cancelled this way cleans up synchronously, but emits `dragCanceled()` after the triggering call returns (see [Drag Signals](#drag-signals)). When `takeAt()` removes the dragged card and it remains a child of this grid, it is re-shown on the next event-loop turn at its old coordinates outside the layout; take over its placement and visibility yourself to prevent overlap.
- Signals are driven by the widget index space: `itemMoved()` is only emitted when the moved widget's `widgets()` index actually changed, so a move that only crosses a non-widget item is silent.
- Geometry transitions are per widget and are disabled by `setAnimationDuration(0)`; a widget's first layout and hidden widgets are positioned directly instead of animated.
