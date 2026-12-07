#include <YJDragGrid/DragGridWidget.h>

#include <QApplication>
#include <QtGlobal>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
constexpr int kQtMajor = 5;
#else
constexpr int kQtMajor = 6;
#endif

// 宿主选定 Qt 后再以子目录方式引入库：编译期钉住库跟随的是同一个主版本。
// 库若回退成自己 find_package(QT NAMES Qt6 Qt5)，两套 Qt 会同时进入编译，
// 本断言或随后的链接会直接失败。
static_assert(kQtMajor == YJDRAGGRID_EXPECTED_QT_MAJOR,
              "YJDragGrid did not follow the host's Qt major version");

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    YJDragGrid::DragGridWidget grid;
    grid.setColumnCount(2);

    const bool ok = grid.columnCount() == 2
            && grid.widgetAt(0) == nullptr;
    return ok ? 0 : 1;
}
