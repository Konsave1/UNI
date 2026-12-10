#include "mainwindow.h"

#include <QAction>
#include <QCloseEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFontDatabase>
#include <QHeaderView>
#include <QKeySequence>
#include <QLabel>
#include <QListView>
#include <QMenuBar>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStatusBar>
#include <QStringListModel>
#include <QTableWidget>
#include <QTabWidget>
#include <QToolBar>
#include <QTreeView>
#include <QVBoxLayout>

class DocumentEdit : public QPlainTextEdit
{
public:
    explicit DocumentEdit(const QString &name)
        : name(name), highlighter(nullptr)
    {
        setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    }

    QString name;
    QString filePath;
    Highlighter *highlighter;
};

namespace {

QString absolutePath(const QString &name)
{
    const QFileInfo info(name);
    const QString canonical = info.canonicalFilePath();
    return canonical.isEmpty() ? info.absoluteFilePath() : canonical;
}

}

MainWindow::MainWindow(const SettingsReader &reader, const QString &settingsFile)
    : newNumber(1)
{
    setWindowTitle("Текстовый редактор");
    resize(1024, 660);
    tabs = new QTabWidget(this);
    tabs->setTabsClosable(true);
    tabs->setDocumentMode(true);
    setCentralWidget(tabs);

    positionLabel = new QLabel(this);
    statusBar()->addPermanentWidget(positionLabel);
    createMenus();
    createDocks();
    connect(tabs, &QTabWidget::tabCloseRequested, this, &MainWindow::closeDocument);
    connect(tabs, &QTabWidget::currentChanged, this, [this] {
        updateDocuments();
        updatePosition();
    });

    QString error;
    if (!reader.read(settingsFile, syntaxes, error)) {
        QMessageBox::critical(this, "Ошибка настроек",
                              QString("Не удалось прочитать «%1».\n%2")
                                  .arg(settingsFile, error));
    }
    updateDocuments();
    updatePosition();
}

QAction *MainWindow::action(QMenu *menu, const QString &text, const QKeySequence &shortcut)
{
    QAction *item = menu->addAction(text);
    item->setShortcut(shortcut);
    return item;
}

void MainWindow::createMenus()
{
    QMenu *file = menuBar()->addMenu("&Файл");
    QAction *newFile = action(file, "&Новый", QKeySequence::New);
    QAction *open = action(file, "&Открыть…", QKeySequence::Open);
    QAction *save = action(file, "&Сохранить", QKeySequence::Save);
    QAction *saveAs = action(file, "Сохранить &как…", QKeySequence("Ctrl+Shift+S"));
    QAction *saveAllFiles = action(file, "Сохранить &все", QKeySequence("Ctrl+Alt+S"));
    file->addSeparator();
    QAction *closeFile = action(file, "&Закрыть", QKeySequence("Ctrl+W"));
    QAction *closeAllFiles = action(file, "Закрыть в&се", QKeySequence("Ctrl+Shift+W"));
    file->addSeparator();
    QAction *quit = action(file, "В&ыход", QKeySequence("Ctrl+Q"));

    connect(newFile, &QAction::triggered, this, &MainWindow::newDocument);
    connect(open, &QAction::triggered, this, &MainWindow::openFiles);
    connect(save, &QAction::triggered, this, [this] { saveDocument(currentDocument()); });
    connect(saveAs, &QAction::triggered, this, [this] { saveDocument(currentDocument(), true); });
    connect(saveAllFiles, &QAction::triggered, this, &MainWindow::saveAll);
    connect(closeFile, &QAction::triggered, this, [this] { closeDocument(tabs->currentIndex()); });
    connect(closeAllFiles, &QAction::triggered, this, &MainWindow::closeAllDocuments);
    connect(quit, &QAction::triggered, this, &QWidget::close);

    QMenu *edit = menuBar()->addMenu("&Правка");
    QAction *cut = action(edit, "Выре&зать", QKeySequence::Cut);
    QAction *copy = action(edit, "&Копировать", QKeySequence::Copy);
    QAction *paste = action(edit, "В&ставить", QKeySequence::Paste);
    QAction *selectAll = action(edit, "Выделить &все", QKeySequence::SelectAll);
    connect(cut, &QAction::triggered, this, [this] { currentDocument()->cut(); });
    connect(copy, &QAction::triggered, this, [this] { currentDocument()->copy(); });
    connect(paste, &QAction::triggered, this, [this] { currentDocument()->paste(); });
    connect(selectAll, &QAction::triggered, this, [this] { currentDocument()->selectAll(); });
    documentActions << save << saveAs << saveAllFiles << closeFile << closeAllFiles
                    << cut << copy << paste << selectAll;

    newFile->setIcon(QIcon(":/icons/new.png"));
    open->setIcon(QIcon(":/icons/open.png"));
    save->setIcon(QIcon(":/icons/save.png"));
    saveAllFiles->setIcon(QIcon(":/icons/save-all.png"));
    QToolBar *toolbar = addToolBar("Файл");
    toolbar->setIconSize(QSize(24, 24));
    toolbar->addAction(newFile);
    toolbar->addAction(open);
    toolbar->addAction(save);
    toolbar->addAction(saveAllFiles);
}

void MainWindow::createDocks()
{
    QMenu *view = menuBar()->addMenu("&Вид");
    QDockWidget *filesDock = new QDockWidget("Проводник", this);
    QTreeView *fileTree = new QTreeView(filesDock);
    QFileSystemModel *fileSystem = new QFileSystemModel(fileTree);
    fileTree->setModel(fileSystem);
    fileTree->setRootIndex(fileSystem->setRootPath(QDir::rootPath()));
    fileTree->setHeaderHidden(true);
    for (int column = 1; column < fileSystem->columnCount(); ++column)
        fileTree->hideColumn(column);
    filesDock->setWidget(fileTree);
    addDockWidget(Qt::LeftDockWidgetArea, filesDock);
    QAction *showFiles = filesDock->toggleViewAction();
    showFiles->setText("Показать &проводник");
    showFiles->setShortcut(QKeySequence("Ctrl+Shift+E"));
    view->addAction(showFiles);
    connect(fileTree, &QTreeView::clicked, this, [this, fileSystem](const QModelIndex &index) {
        if (!fileSystem->isDir(index))
            openFile(fileSystem->filePath(index));
    });

    QDockWidget *openDock = new QDockWidget("Открытые документы", this);
    openList = new QListView(openDock);
    openList->setEditTriggers(QAbstractItemView::NoEditTriggers);
    openModel = new QStringListModel(openList);
    openList->setModel(openModel);
    openDock->setWidget(openList);
    addDockWidget(Qt::LeftDockWidgetArea, openDock);
    QAction *showOpen = openDock->toggleViewAction();
    showOpen->setText("Показать &обозреватель открытых документов");
    showOpen->setShortcut(QKeySequence("Ctrl+Shift+D"));
    view->addAction(showOpen);
    connect(openList, &QListView::clicked, this, [this](const QModelIndex &index) {
        tabs->setCurrentIndex(index.row());
        currentDocument()->setFocus();
    });
    filesDock->hide();
    openDock->hide();
}

DocumentEdit *MainWindow::documentAt(int index) const
{
    return static_cast<DocumentEdit *>(tabs->widget(index));
}

DocumentEdit *MainWindow::currentDocument() const
{
    return documentAt(tabs->currentIndex());
}

DocumentEdit *MainWindow::documentForPath(const QString &fileName) const
{
    const QString path = absolutePath(fileName);
    for (int index = 0; index < tabs->count(); ++index) {
        DocumentEdit *editor = documentAt(index);
        if (editor->filePath == path)
            return editor;
    }
    return nullptr;
}

void MainWindow::addDocument(DocumentEdit *editor)
{
    tabs->addTab(editor, editor->name);
    tabs->setCurrentWidget(editor);
    connect(editor->document(), &QTextDocument::modificationChanged,
            this, &MainWindow::updateDocuments);
    connect(editor, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::updatePosition);
    updateDocuments();
    updatePosition();
    editor->setFocus();
}

void MainWindow::newDocument()
{
    DocumentEdit *editor = new DocumentEdit(QString("Новый %1").arg(newNumber++));
    addDocument(editor);
    statusBar()->showMessage(QString("Создан документ «%1»").arg(editor->name), 5000);
}

void MainWindow::openFiles()
{
    const QStringList names = QFileDialog::getOpenFileNames(
        this, "Открыть файлы", QString(), "Все файлы (*)");
    for (const QString &name : names)
        openFile(name);
}

void MainWindow::openFile(const QString &fileName)
{
    DocumentEdit *existing = documentForPath(fileName);
    if (existing) {
        tabs->setCurrentWidget(existing);
        existing->setFocus();
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::critical(this, "Ошибка открытия",
                              QString("«%1»\n%2").arg(fileName, file.errorString()));
        return;
    }
    QByteArray bytes = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        QMessageBox::critical(this, "Ошибка чтения",
                              QString("«%1»\n%2").arg(fileName, file.errorString()));
        return;
    }
    if (bytes.startsWith("\xEF\xBB\xBF"))
        bytes.remove(0, 3);
    const QString text = QString::fromUtf8(bytes);
    if (bytes.contains('\0') || text.toUtf8() != bytes) {
        QMessageBox::critical(this, "Ошибка чтения",
                              QString("«%1» не является текстовым файлом UTF-8.").arg(fileName));
        return;
    }

    DocumentEdit *editor = new DocumentEdit(QFileInfo(fileName).fileName());
    editor->filePath = absolutePath(fileName);
    editor->setPlainText(text);
    editor->document()->setModified(false);
    applySyntax(editor);
    addDocument(editor);
    statusBar()->showMessage(QString("Открыт «%1»").arg(editor->name), 5000);
}

bool MainWindow::saveDocument(DocumentEdit *editor, bool saveAs)
{
    if (!editor)
        return false;

    QString fileName = editor->filePath;
    if (saveAs || fileName.isEmpty()) {
        const QString suggested = fileName.isEmpty() ? editor->name + ".txt" : fileName;
        fileName = QFileDialog::getSaveFileName(this, "Сохранить документ", suggested,
                                                "Все файлы (*)");
        if (fileName.isEmpty())
            return false;
        DocumentEdit *other = documentForPath(fileName);
        if (other && other != editor) {
            QMessageBox::critical(this, "Ошибка сохранения",
                                  "Файл уже открыт в другой вкладке.");
            return false;
        }
        fileName = absolutePath(fileName);
    }

    QSaveFile file(fileName);
    const QByteArray bytes = editor->toPlainText().toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        QMessageBox::critical(this, "Ошибка сохранения",
                              QString("«%1»\n%2").arg(fileName, file.errorString()));
        return false;
    }

    const bool pathChanged = editor->filePath != fileName;
    editor->filePath = fileName;
    editor->name = QFileInfo(fileName).fileName();
    if (pathChanged)
        applySyntax(editor);
    editor->document()->setModified(false);
    updateDocuments();
    statusBar()->showMessage(QString("Документ «%1» сохранён в каталоге %2")
                                 .arg(editor->name, QDir::toNativeSeparators(QFileInfo(fileName).absolutePath())),
                             5000);
    return true;
}

void MainWindow::saveAll()
{
    for (int index = 0; index < tabs->count(); ++index) {
        DocumentEdit *editor = documentAt(index);
        if (editor->document()->isModified() || editor->filePath.isEmpty()) {
            if (!saveDocument(editor)) {
                tabs->setCurrentWidget(editor);
                return;
            }
        }
    }
}

void MainWindow::closeDocument(int index)
{
    DocumentEdit *editor = documentAt(index);
    if (!editor)
        return;
    if (editor->document()->isModified()) {
        const int reply = QMessageBox::warning(
            this, "Закрыть документ", QString("Сохранить изменения в «%1»?").arg(editor->name),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        if (reply == QMessageBox::Cancel || (reply == QMessageBox::Save && !saveDocument(editor)))
            return;
    }
    const QString name = editor->name;
    tabs->removeTab(index);
    delete editor;
    updateDocuments();
    statusBar()->showMessage(QString("Закрыт документ «%1»").arg(name), 5000);
}

bool MainWindow::confirmCloseAll()
{
    QList<DocumentEdit *> changed;
    for (int index = 0; index < tabs->count(); ++index) {
        DocumentEdit *editor = documentAt(index);
        if (editor->document()->isModified())
            changed.append(editor);
    }
    if (changed.isEmpty())
        return true;

    QDialog dialog(this);
    dialog.setWindowTitle("Несохранённые документы");
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("Сохранить изменения в этих документах?", &dialog));
    QTableWidget *table = new QTableWidget(changed.size(), 2, &dialog);
    table->setHorizontalHeaderLabels(QStringList() << "Имя файла" << "Расположение");
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setStretchLastSection(true);
    table->setColumnWidth(0, 180);
    for (int row = 0; row < changed.size(); ++row) {
        const DocumentEdit *editor = changed.at(row);
        QString location = "Ещё не сохранён";
        if (!editor->filePath.isEmpty())
            location = QDir::toNativeSeparators(QFileInfo(editor->filePath).absolutePath());
        table->setItem(row, 0, new QTableWidgetItem(editor->name));
        table->setItem(row, 1, new QTableWidgetItem(location));
    }
    layout->addWidget(table);
    QDialogButtonBox *buttons = new QDialogButtonBox(&dialog);
    QPushButton *save = buttons->addButton("Сохранить все", QDialogButtonBox::AcceptRole);
    QPushButton *discard = buttons->addButton("Не сохранять", QDialogButtonBox::DestructiveRole);
    QPushButton *cancel = buttons->addButton("Отмена", QDialogButtonBox::RejectRole);
    save->setDefault(true);
    connect(save, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(discard, &QPushButton::clicked, &dialog, [&dialog] { dialog.done(QMessageBox::Discard); });
    connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.resize(640, 290);

    const int reply = dialog.exec();
    if (reply == QMessageBox::Discard)
        return true;
    if (reply != QDialog::Accepted)
        return false;
    for (DocumentEdit *editor : changed) {
        if (!saveDocument(editor)) {
            tabs->setCurrentWidget(editor);
            return false;
        }
    }
    return true;
}

void MainWindow::closeAllDocuments()
{
    if (!confirmCloseAll())
        return;
    while (tabs->count() > 0) {
        DocumentEdit *editor = documentAt(tabs->count() - 1);
        tabs->removeTab(tabs->count() - 1);
        delete editor;
    }
    statusBar()->showMessage("Все документы закрыты", 5000);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (confirmCloseAll())
        event->accept();
    else
        event->ignore();
}

void MainWindow::updateDocuments()
{
    QStringList names;
    for (int index = 0; index < tabs->count(); ++index) {
        const DocumentEdit *editor = documentAt(index);
        QString title = editor->name;
        if (editor->document()->isModified())
            title += "*";
        tabs->setTabText(index, title);
        tabs->setTabToolTip(index, QDir::toNativeSeparators(editor->filePath));
        names.append(title);
    }
    openModel->setStringList(names);
    openList->setCurrentIndex(openModel->index(tabs->currentIndex()));

    const bool hasDocument = currentDocument() != nullptr;
    for (QAction *item : documentActions)
        item->setEnabled(hasDocument);
}

void MainWindow::updatePosition()
{
    const DocumentEdit *editor = currentDocument();
    if (!editor) {
        positionLabel->setText("Строка —   Столбец —");
        return;
    }
    const QTextCursor cursor = editor->textCursor();
    positionLabel->setText(QString("Строка %1   Столбец %2")
                               .arg(cursor.blockNumber() + 1).arg(cursor.positionInBlock() + 1));
}

void MainWindow::applySyntax(DocumentEdit *editor)
{
    delete editor->highlighter;
    editor->highlighter = nullptr;
    const QString extension = QFileInfo(editor->filePath).suffix().toLower();
    for (const Syntax &syntax : syntaxes) {
        if (syntax.extensions.contains(extension)) {
            editor->highlighter = new Highlighter(editor->document(), syntax.rules);
            editor->highlighter->rehighlight();
            break;
        }
    }
}
