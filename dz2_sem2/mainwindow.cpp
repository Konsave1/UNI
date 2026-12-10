#include "mainwindow.h"
#include "xmlmodel.h"

#include <QFileDialog>
#include <QKeySequence>
#include <QMenuBar>
#include <QMessageBox>
#include <QTabWidget>
#include <QTreeView>

MainWindow::MainWindow()
{
    setWindowTitle("ДЗ 2 — просмотр XML");
    resize(920, 600);

    tabs = new QTabWidget(this);
    setCentralWidget(tabs);
    mainTree = createTree("Открытые файлы");

    QMenu *fileMenu = menuBar()->addMenu("&Файл");
    QAction *open = fileMenu->addAction("&Открыть…");
    open->setShortcut(QKeySequence::Open);
    connect(open, &QAction::triggered, this, &MainWindow::openFiles);
    QAction *closeAll = fileMenu->addAction("Закрыть &все");
    connect(closeAll, &QAction::triggered, this, &MainWindow::closeAllFiles);
    fileMenu->addSeparator();
    QAction *quit = fileMenu->addAction("В&ыход");
    quit->setShortcut(QKeySequence("Ctrl+Q"));
    connect(quit, &QAction::triggered, this, &QWidget::close);
}

QTreeView *MainWindow::createTree(const QString &title)
{
    QTreeView *tree = new QTreeView(tabs);
    tree->setModel(new XmlModel(tree));
    tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tree->setSelectionBehavior(QAbstractItemView::SelectRows);
    tree->setUniformRowHeights(true);
    tree->setAlternatingRowColors(true);
    tree->setColumnWidth(0, 330);
    tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(tree, &QTreeView::customContextMenuRequested, this,
            [this, tree](const QPoint &point) { showFileMenu(tree, point); });
    tabs->addTab(tree, title);
    return tree;
}

void MainWindow::openFiles()
{
    const QStringList files = QFileDialog::getOpenFileNames(
        this, "Открыть XML-файлы", QString(), "Файлы XML (*.xml)");
    QStandardItemModel *model = static_cast<QStandardItemModel *>(mainTree->model());
    for (const QString &fileName : files) {
        XmlModel fileModel(fileName);
        if (!fileModel.error().isEmpty()) {
            QMessageBox::critical(this, "Ошибка чтения XML", fileModel.error());
            continue;
        }
        model->appendRow(fileModel.takeRow(0));
        tabs->setCurrentWidget(mainTree);
        mainTree->scrollTo(model->index(model->rowCount() - 1, 0));
    }
}

void MainWindow::closeAllFiles()
{
    while (tabs->count() > 1) {
        QWidget *page = tabs->widget(tabs->count() - 1);
        tabs->removeTab(tabs->count() - 1);
        delete page;
    }
    QStandardItemModel *model = static_cast<QStandardItemModel *>(mainTree->model());
    model->removeRows(0, model->rowCount());
}

void MainWindow::showFileMenu(QTreeView *tree, const QPoint &point)
{
    QModelIndex index = tree->indexAt(point);
    if (!index.isValid() || index.parent().isValid())
        return;

    QStandardItemModel *model = static_cast<QStandardItemModel *>(tree->model());
    QMenu menu(this);
    QAction *close = menu.addAction("Закрыть");
    QAction *move = menu.addAction("Переместить в новую вкладку");
    move->setEnabled(model->rowCount() > 1);
    QAction *chosen = menu.exec(tree->viewport()->mapToGlobal(point));
    if (chosen == close) {
        model->removeRow(index.row());
        if (model->rowCount() == 0 && tree != mainTree) {
            tabs->removeTab(tabs->indexOf(tree));
            tree->deleteLater();
        }
    } else if (chosen == move) {
        const QString title = model->item(index.row())->text();
        const QList<QStandardItem *> row = model->takeRow(index.row());
        QTreeView *newTree = createTree(title);
        QStandardItemModel *newModel = static_cast<QStandardItemModel *>(newTree->model());
        newModel->appendRow(row);
        newTree->expand(newModel->index(0, 0));
        tabs->setCurrentWidget(newTree);
    }
}
