#pragma once
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QTextCharFormat>

class CppSyntaxHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit CppSyntaxHighlighter(QTextDocument *parent = nullptr);

protected:
    void highlightBlock(const QString &text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };
    QVector<Rule> m_rules;

    QTextCharFormat m_keywordFmt;
    QTextCharFormat m_builtinTypeFmt;
    QTextCharFormat m_numberFmt;
    QTextCharFormat m_stringFmt;
    QTextCharFormat m_commentFmt;
    QTextCharFormat m_preprocessorFmt;
    QTextCharFormat m_functionFmt;

    QRegularExpression m_multiLineCommentStart;
    QRegularExpression m_multiLineCommentEnd;
};
