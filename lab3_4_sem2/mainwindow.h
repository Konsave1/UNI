#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "syntax.h"

#include <QMainWindow>

class DocumentEdit;
class QLabel;
class QListView;
class QMenu;
class QStringListModel;
class QTabWidget;

class MainWindow : public QMainWindow
{
public:
    MainWindow(const SettingsReader &reader, const QString &settingsFile);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QAction *action(QMenu *menu, const QString &text, const QKeySequence &shortcut);
    void createMenus();
    void createDocks();
    DocumentEdit *documentAt(int index) const;
    DocumentEdit *currentDocument() const;
    DocumentEdit *documentForPath(const QString &fileName) const;
    void addDocument(DocumentEdit *editor);
    void newDocument();
    void openFiles();
    void openFile(const QString &fileName);
    bool saveDocument(DocumentEdit *editor, bool saveAs = false);
    void saveAll();
    void closeDocument(int index);
    void closeAllDocuments();
    bool confirmCloseAll();
    void updateDocuments();
    void updatePosition();
    void applySyntax(DocumentEdit *editor);

    QTabWidget *tabs;
    QListView *openList;
    QStringListModel *openModel;
    QLabel *positionLabel;
    QList<QAction *> documentActions;
    QList<Syntax> syntaxes;
    int newNumber;
};

#endif
