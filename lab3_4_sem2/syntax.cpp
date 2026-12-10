#include "syntax.h"

#include <QColor>
#include <QDomDocument>
#include <QFile>

bool XmlSettingsReader::read(const QString &fileName, QList<Syntax> &syntaxes,
                             QString &error) const
{
    error.clear();
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }

    QDomDocument document;
    QString message;
    int line = 0;
    int column = 0;
    if (!document.setContent(&file, &message, &line, &column)) {
        error = QString("Строка %1, столбец %2.\n%3").arg(line).arg(column).arg(message);
        return false;
    }

    const QDomElement root = document.documentElement();
    const QDomElement list = root.firstChildElement("syntaxes");
    if (root.tagName() != "settings" || list.isNull()) {
        error = "Не найден раздел settings/syntaxes.";
        return false;
    }

    QList<Syntax> loaded;
    for (QDomElement entry = list.firstChildElement("syntax"); !entry.isNull();
         entry = entry.nextSiblingElement("syntax")) {
        Syntax syntax;
        const QString id = entry.attribute("id");
        syntax.extensions = entry.attribute("ext_list").toLower().split(
            QRegularExpression("[\\s,;]+"), Qt::SkipEmptyParts);

        for (QDomElement item = entry.firstChildElement("rule"); !item.isNull();
             item = item.nextSiblingElement("rule")) {
            const QDomElement pattern = item.firstChildElement("pattern");
            const QDomElement format = item.firstChildElement("format");
            HighlightRule rule;
            rule.pattern = QRegularExpression(pattern.attribute("value"));
            rule.end = QRegularExpression(pattern.attribute("end"));
            const QColor color(format.attribute("foreground"));
            bool weightOk = true;
            int weight = format.attribute("font_weight", "50").toInt(&weightOk);
            if (rule.pattern.pattern().isEmpty() || !rule.pattern.isValid()
                || !rule.end.isValid() || !color.isValid()
                || !weightOk || weight < 0 || weight > 99) {
                error = QString("Некорректное правило %1 в синтаксисе «%2».")
                            .arg(syntax.rules.size() + 1).arg(id);
                return false;
            }
            rule.format.setForeground(color);
            rule.format.setFontWeight(weight);
            syntax.rules.append(rule);
        }

        if (syntax.extensions.isEmpty() || syntax.rules.isEmpty()) {
            error = QString("У синтаксиса «%1» нет расширений или правил.").arg(id);
            return false;
        }
        loaded.append(syntax);
    }
    if (loaded.isEmpty()) {
        error = "В настройках нет ни одного синтаксиса.";
        return false;
    }
    syntaxes = loaded;
    return true;
}

Highlighter::Highlighter(QTextDocument *document, const QList<HighlightRule> &rules)
    : QSyntaxHighlighter(document), rules(rules)
{
}

void Highlighter::highlightBlock(const QString &text)
{
    setCurrentBlockState(0);
    int position = 0;
    if (previousBlockState() > 0)
        position = highlightRange(text, previousBlockState() - 1, 0, 0);

    while (position < text.size()) {
        QRegularExpressionMatch first;
        int firstRule = -1;
        // Берём первое совпадение слева. Если позиции равны, важен порядок в XML.
        for (int i = 0; i < rules.size(); ++i) {
            const QRegularExpressionMatch match = rules.at(i).pattern.match(text, position);
            if (match.hasMatch()
                && (firstRule < 0 || match.capturedStart() < first.capturedStart())) {
                first = match;
                firstRule = i;
            }
        }
        if (firstRule < 0)
            break;

        if (rules.at(firstRule).end.pattern().isEmpty()) {
            setFormat(first.capturedStart(), first.capturedLength(), rules.at(firstRule).format);
            position = first.capturedStart() + qMax(1, first.capturedLength());
        } else {
            position = highlightRange(text, firstRule, first.capturedStart(),
                                      first.capturedStart() + qMax(1, first.capturedLength()));
        }
    }
}

int Highlighter::highlightRange(const QString &text, int ruleIndex, int start, int endSearch)
{
    const HighlightRule &rule = rules.at(ruleIndex);
    const QRegularExpressionMatch end = rule.end.match(text, endSearch);
    int next = text.size();
    if (end.hasMatch())
        next = qMin(text.size(), end.capturedStart() + qMax(1, end.capturedLength()));
    else
        setCurrentBlockState(ruleIndex + 1);
    setFormat(start, next - start, rule.format);
    return next;
}
