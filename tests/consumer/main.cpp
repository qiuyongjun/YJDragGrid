#include <YJDragGrid/DragGridWidget.h>

#include <QApplication>

// 安装产物的冒烟断言：既验证头文件与静态库可用，也覆盖 0.4.0 起提供的
// 信号、查询与重排接口能被正确链接。返回码承载断言，CI 直接运行本程序。
int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    YJDragGrid::DragGridWidget grid;
    QObject::connect(&grid, &YJDragGrid::DragGridWidget::orderChanged, []() {});
    QObject::connect(&grid, &YJDragGrid::DragGridWidget::orderUpdated,
                     [](const QList<QWidget *> &) {});
    QObject::connect(&grid, &YJDragGrid::DragGridWidget::dragFinished,
                     [](QWidget *, int, int) {});

    grid.setColumnCount(2);
    grid.setDragHandleProvider([](QWidget *card) -> QWidget * { return card; });
    const bool providerSet = static_cast<bool>(grid.dragHandleProvider());
    const bool moveOnEmptyGrid = grid.moveWidget(0, 1); // 空网格越界 → false

    const bool ok = grid.columnCount() == 2
            && grid.widgetAt(0) == nullptr
            && grid.indexOf(nullptr) == -1
            && grid.scrollArea() == nullptr
            && providerSet
            && !moveOnEmptyGrid;
    return ok ? 0 : 1;
}
