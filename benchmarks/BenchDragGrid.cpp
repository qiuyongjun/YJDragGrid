// 性能基线：100/500 张卡片时的入队与首次布局、重排提交、拖拽悬停成本。
// 只做测量，不设阈值；结果用于决定是否需要优化遍历与动画路径。
// 用法：BenchDragGrid [输出文件]（无参数时写到 stdout）

#include <QApplication>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QLayout>
#include <QMouseEvent>
#include <QString>
#include <QWidget>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <vector>

#include <YJDragGrid/DragGridWidget.h>

using YJDragGrid::DragGridWidget;

namespace {

QString g_output;

void out(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    g_output += QString::vasprintf(format, args);
    va_end(args);
}

QWidget *createCard()
{
    auto *card = new QWidget;
    card->setMinimumSize(100, 100);
    return card;
}

void sendMouse(DragGridWidget *grid, QEvent::Type type, const QPoint &pos,
               Qt::MouseButton button, Qt::MouseButtons buttons)
{
    QMouseEvent event(type, pos, grid->mapToGlobal(pos), button, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(grid, &event);
}

struct Stats
{
    double medianUs = 0.0;
    double p90Us = 0.0;
    double meanUs = 0.0;
};

Stats summarize(std::vector<double> samples)
{
    Stats stats;
    if (samples.empty()) {
        return stats;
    }
    std::sort(samples.begin(), samples.end());
    stats.medianUs = samples[samples.size() / 2];
    stats.p90Us = samples[std::min(samples.size() - 1, samples.size() * 9 / 10)];
    double sum = 0.0;
    for (double sample : samples) {
        sum += sample;
    }
    stats.meanUs = sum / static_cast<double>(samples.size());
    return stats;
}

void report(const char *label, const Stats &stats, int samples)
{
    out("  %-36s median %9.1f us  p90 %9.1f us  mean %9.1f us  (n=%d)\n",
        label, stats.medianUs, stats.p90Us, stats.meanUs, samples);
}

void runCase(int cardCount, int columns)
{
    out("\n[cards=%d, columns=%d, cell=100x100]\n", cardCount, columns);

    DragGridWidget grid;
    grid.setColumnCount(columns);
    grid.setMinimumCellSize(QSize(100, 100));
    grid.setAnimationDuration(0);
    grid.resize(columns * 110 + 20, 900);
    grid.show();
    QCoreApplication::processEvents();

    QElapsedTimer timer;

    // 首次布局：全部卡片入队 + 一次 activate。
    timer.start();
    for (int index = 0; index < cardCount; ++index) {
        grid.addWidget(createCard());
    }
    const double addMs = timer.nsecsElapsed() / 1.0e6;
    // 入队与 show() 可能已触发过激活；先强制失效，量到的一定是一次全量 pass。
    grid.layout()->invalidate();
    timer.restart();
    grid.layout()->activate();
    const double firstLayoutUs = timer.nsecsElapsed() / 1000.0;
    out("  addWidget total %.1f ms, full layout pass %.1f us\n", addMs, firstLayoutUs);

    // 重排提交：首卡与末卡交替互换，commit 包含随后的布局 pass。
    const auto runCommits = [&](const char *label) {
        std::vector<double> samples;
        samples.reserve(60);
        for (int index = 0; index < 60; ++index) {
            const bool forward = index % 2 == 0;
            const int from = forward ? 0 : grid.widgetCount() - 1;
            const int to = forward ? grid.widgetCount() - 1 : 0;
            timer.restart();
            grid.moveWidget(from, to);
            samples.push_back(timer.nsecsElapsed() / 1000.0);
        }
        report(label, summarize(samples), int(samples.size()));
    };

    runCommits("moveWidget commit (anim=0)");

    // 强制全量布局 pass：目标不变，但遍历与逐项几何比对照常发生。
    std::vector<double> forcedPasses;
    forcedPasses.reserve(50);
    for (int index = 0; index < 50; ++index) {
        grid.layout()->invalidate();
        timer.restart();
        grid.layout()->activate();
        forcedPasses.push_back(timer.nsecsElapsed() / 1000.0);
    }
    report("forced full layout pass", summarize(forcedPasses), int(forcedPasses.size()));

    grid.setAnimationDuration(200);
    runCommits("moveWidget commit (anim=200)");
    grid.setAnimationDuration(0);
    grid.layout()->activate(); // 停掉动画并把几何落定，再测拖拽悬停

    // 拖拽悬停：每次 MouseMove 的反馈成本（占位符可能移动并触发布局）。
    grid.setDragEnabled(true);
    QCoreApplication::processEvents();
    if (QWidget *dragCard = grid.widgetAt(0)) {
        const QPoint pressPos = dragCard->geometry().center();
        sendMouse(&grid, QEvent::MouseButtonPress, pressPos, Qt::LeftButton, Qt::LeftButton);
        sendMouse(&grid, QEvent::MouseMove, pressPos + QPoint(30, 0), Qt::NoButton, Qt::LeftButton);
        QCoreApplication::processEvents();

        const int cellWidth = qMax(1, grid.width() / columns);
        const auto runHover = [&](const char *label, int samplesWanted) {
            std::vector<double> samples;
            samples.reserve(size_t(samplesWanted));
            for (int index = 0; index < samplesWanted; ++index) {
                const int col = index % columns;
                const int row = (index / columns) % 3;
                const QPoint pos(col * cellWidth + cellWidth / 2 + (index % 7),
                                 row * 100 + 50);
                timer.restart();
                sendMouse(&grid, QEvent::MouseMove, pos, Qt::NoButton, Qt::LeftButton);
                samples.push_back(timer.nsecsElapsed() / 1000.0);
            }
            report(label, summarize(samples), int(samples.size()));
        };

        runHover("drag hover MouseMove (anim=0)", 200);
        grid.setAnimationDuration(200);
        runHover("drag hover MouseMove (anim=200)", 100);
        grid.setAnimationDuration(0);

        sendMouse(&grid, QEvent::MouseButtonRelease, pressPos, Qt::LeftButton, Qt::NoButton);
        QCoreApplication::processEvents();
    }
    grid.setDragEnabled(false);
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    out("YJDragGrid performance baseline, Qt %s, %s build\n",
        qVersion(),
#if defined(QT_DEBUG)
        "debug"
#else
        "release"
#endif
        );

    runCase(100, 10);
    runCase(500, 10);

    if (argc > 1) {
        QFile file(QString::fromLocal8Bit(argv[1]));
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write(g_output.toUtf8());
        }
    }
    std::fputs(g_output.toUtf8().constData(), stdout);
    std::fflush(stdout);
    return 0;
}
