#ifndef DOCUMENTEDIT_H
#define DOCUMENTEDIT_H

#include <QPlainTextEdit>

class Highlighter;

class DocumentEdit : public QPlainTextEdit
{
public:
    explicit DocumentEdit(const QString &name);

    QString name;
    QString filePath;
    Highlighter *highlighter;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    class LineNumberArea;

    void updateLineNumberLayout();
    void updateLineNumberArea(const QRect &rect, int verticalOffset);
    void paintLineNumbers(QPaintEvent *event);

    LineNumberArea *lineNumberArea;
};

#endif
