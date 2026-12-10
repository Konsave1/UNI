#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QTabWidget;
class QTreeView;

class MainWindow : public QMainWindow
{
public:
    MainWindow();

private:
    QTreeView *createTree(const QString &title);
    void openFiles();
    void closeAllFiles();
    void showFileMenu(QTreeView *tree, const QPoint &point);

    QTabWidget *tabs;
    QTreeView *mainTree;
};

#endif
