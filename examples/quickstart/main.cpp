#include <YJDragGrid/DragGridWidget.h>

#include <QApplication>
#include <QDebug>
#include <QLabel>
#include <QScrollArea>
#include <QSize>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

// Build a small card grid and print its stable IDs whenever the order changes.
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QScrollArea scrollArea;
    scrollArea.setWindowTitle(QStringLiteral("YJDragGrid Quick Start"));
    scrollArea.resize(1000, 700);
    scrollArea.setWidgetResizable(true);

    auto *grid = new YJDragGrid::DragGridWidget;
    grid->setColumnCount(4);
    grid->setMinimumCellSize(QSize(220, 160));
    grid->setDragEnabled(true);
    scrollArea.setWidget(grid);

    for (int id = 1; id <= 24; ++id) {
        auto *card = new QWidget;
        card->setFocusPolicy(Qt::StrongFocus);
        card->setMinimumSize(180, 120);
        card->setProperty("cardId", id);

        auto *layout = new QVBoxLayout(card);
        auto *label = new QLabel(QStringLiteral("Card %1").arg(id), card);
        label->setAlignment(Qt::AlignCenter);
        layout->addWidget(label);

        grid->addWidget(card);
    }

    QObject::connect(grid, &YJDragGrid::DragGridWidget::orderUpdated,
                     [](const QList<QWidget *> &order) {
        QStringList cardIds;
        for (QWidget *card : order) {
            cardIds.append(card->property("cardId").toString());
        }
        qInfo().noquote() << "Card order:" << cardIds.join(QStringLiteral(", "));
    });

    scrollArea.show();
    return app.exec();
}
