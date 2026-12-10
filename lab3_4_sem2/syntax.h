#ifndef SYNTAX_H
#define SYNTAX_H

#include <QList>
#include <QRegularExpression>
#include <QStringList>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>

struct HighlightRule
{
    QRegularExpression pattern;
    QRegularExpression end;
    QTextCharFormat format;
};

struct Syntax
{
    QStringList extensions;
    QList<HighlightRule> rules;
};

class SettingsReader
{
public:
    virtual ~SettingsReader() {}
    virtual bool read(const QString &fileName, QList<Syntax> &syntaxes,
                      QString &error) const = 0;
};

class XmlSettingsReader : public SettingsReader
{
public:
    bool read(const QString &fileName, QList<Syntax> &syntaxes,
              QString &error) const override;
};

class Highlighter : public QSyntaxHighlighter
{
public:
    Highlighter(QTextDocument *document, const QList<HighlightRule> &rules);

protected:
    void highlightBlock(const QString &text) override;

private:
    int highlightRange(const QString &text, int ruleIndex, int start, int endSearch);
    QList<HighlightRule> rules;
};

#endif
