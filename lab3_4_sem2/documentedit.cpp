#include "documentedit.h"

#include <QFontDatabase>
#include <QPaintEvent>
#include <QPainter>
#include <QTextBlock>

namespace {

const int numberPadding = 6;

}

class DocumentEdit::LineNumberArea : public QWidget
{
public:
    explicit LineNumberArea(DocumentEdit *editor)
        : QWidget(editor), editor(editor)
    {
    }

protected:
    void paintEvent(QPaintEvent *event) override
    {
        editor->paintLineNumbers(event);
    }

private:
    DocumentEdit *editor;
};

DocumentEdit::DocumentEdit(const QString &name)
    : name(name), highlighter(nullptr), lineNumberArea(new LineNumberArea(this))
{
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    connect(this, &QPlainTextEdit::blockCountChanged,
            this, &DocumentEdit::updateLineNumberLayout);
    connect(this, &QPlainTextEdit::updateRequest,
            this, &DocumentEdit::updateLineNumberArea);
    updateLineNumberLayout();
}

void DocumentEdit::resizeEvent(QResizeEvent *event)
{
    QPlainTextEdit::resizeEvent(event);
    updateLineNumberLayout();
}

void DocumentEdit::updateLineNumberLayout()
{
    const int digits = QString::number(blockCount()).size();
    const int width = fontMetrics().horizontalAdvance(QString(digits, QLatin1Char('9')))
                    + 2 * numberPadding;
    if (viewportMargins().left() != width)
        setViewportMargins(width, 0, 0, 0);

    const QRect textArea = viewport()->geometry();
    lineNumberArea->setGeometry(textArea.left() - width, textArea.top(),
                                width, textArea.height());
}

void DocumentEdit::updateLineNumberArea(const QRect &rect, int verticalOffset)
{
    if (rect.contains(viewport()->rect()))
        updateLineNumberLayout();

    if (verticalOffset != 0)
        lineNumberArea->scroll(0, verticalOffset);
    else
        lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());
}

void DocumentEdit::paintLineNumbers(QPaintEvent *event)
{
    QPainter painter(lineNumberArea);
    painter.fillRect(event->rect(), palette().alternateBase());
    painter.setPen(palette().text().color());
    painter.setFont(font());

    QTextBlock block = firstVisibleBlock();
    if (!block.isValid())
        return;

    qreal top = blockBoundingGeometry(block).translated(contentOffset()).top();
    while (block.isValid() && top <= event->rect().bottom()) {
        const qreal bottom = top + blockBoundingRect(block).height();
        if (block.isVisible() && bottom >= event->rect().top()) {
            painter.drawText(0, qRound(top), lineNumberArea->width() - numberPadding,
                             fontMetrics().height(), Qt::AlignRight | Qt::AlignVCenter,
                             QString::number(block.blockNumber() + 1));
        }
        block = block.next();
        top = bottom;
    }
}
