#include "editor/syntaxhighlighter.h"

CppSyntaxHighlighter::CppSyntaxHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent) {

    // 关键字 - 淡蓝灰色
    m_keywordFmt.setForeground(QColor(90, 110, 130));
    m_keywordFmt.setFontWeight(QFont::Bold);
    QStringList keywords = {
        "alignas","alignof","and","and_eq","asm","auto","bitand","bitor",
        "bool","break","case","catch","char","char8_t","char16_t","char32_t",
        "class","compl","concept","const","consteval","constexpr","constinit",
        "const_cast","continue","co_await","co_return","co_yield","decltype",
        "default","delete","do","double","dynamic_cast","else","enum","explicit",
        "export","extern","false","float","for","friend","goto","if","inline",
        "int","long","mutable","namespace","new","noexcept","not","not_eq",
        "nullptr","operator","or","or_eq","private","protected","public",
        "register","reinterpret_cast","requires","return","short","signed",
        "sizeof","static","static_assert","static_cast","struct","switch",
        "template","this","thread_local","throw","true","try","typedef",
        "typeid","typename","union","unsigned","using","virtual","void",
        "volatile","wchar_t","while","xor","xor_eq","override","final"
    };
    for (const auto &kw : keywords) {
        Rule r;
        r.pattern = QRegularExpression(QString("\\b%1\\b").arg(kw));
        r.format = m_keywordFmt;
        m_rules.append(r);
    }

    // 内建类型 - 淡青色
    m_builtinTypeFmt.setForeground(QColor(80, 130, 120));
    m_builtinTypeFmt.setFontWeight(QFont::Bold);
    QStringList builtinTypes = {
        "int","float","double","char","void","bool","long","short",
        "unsigned","signed","wchar_t","size_t","uint8_t","uint16_t",
        "uint32_t","uint64_t","int8_t","int16_t","int32_t","int64_t"
    };
    for (const auto &t : builtinTypes) {
        Rule r;
        r.pattern = QRegularExpression(QString("\\b%1\\b").arg(t));
        r.format = m_builtinTypeFmt;
        m_rules.append(r);
    }

    // 数字 - 淡橄榄绿
    m_numberFmt.setForeground(QColor(130, 140, 100));
    m_rules.append({QRegularExpression("\\b0[xX][0-9a-fA-F]+\\b"), m_numberFmt});
    m_rules.append({QRegularExpression("\\b\\d+\\.?\\d*(?:[eE][+-]?\\d+)?[fFlL]?\\b"), m_numberFmt});

    // 字符串 - 淡暖棕色
    m_stringFmt.setForeground(QColor(170, 130, 90));
    m_rules.append({QRegularExpression("\"[^\"]*\""), m_stringFmt});
    m_rules.append({QRegularExpression("'[^']*'"), m_stringFmt});

    // 预处理器指令 - 淡灰色
    m_preprocessorFmt.setForeground(QColor(140, 130, 120));
    m_rules.append({QRegularExpression("^\\s*#\\s*\\w+.*"), m_preprocessorFmt});

    // 函数名 - 淡金色
    m_functionFmt.setForeground(QColor(160, 135, 80));
    m_rules.append({QRegularExpression("\\b[a-zA-Z_]\\w*(?=\\s*\\()"), m_functionFmt});

    // 多行注释分隔符
    m_multiLineCommentStart = QRegularExpression("/\\*");
    m_multiLineCommentEnd   = QRegularExpression("\\*/");

    m_commentFmt.setForeground(QColor(120, 130, 100));
    m_commentFmt.setFontItalic(true);
}

void CppSyntaxHighlighter::highlightBlock(const QString &text) {
    // 应用单行规则
    for (const auto &rule : m_rules) {
        auto it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            auto match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    // 单行注释
    {
        QRegularExpression singleLine("//[^\n]*");
        auto it = singleLine.globalMatch(text);
        while (it.hasNext()) {
            auto match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), m_commentFmt);
        }
    }

    // 多行注释
    setCurrentBlockState(0);
    int startIndex = 0;
    if (previousBlockState() != 1)
        startIndex = text.indexOf(m_multiLineCommentStart);

    while (startIndex >= 0) {
        auto endMatch = m_multiLineCommentEnd.match(text, startIndex + 2);
        int endIndex = endMatch.hasMatch() ? endMatch.capturedStart() : -1;
        int commentLength;
        if (endIndex == -1) {
            setCurrentBlockState(1);
            commentLength = text.length() - startIndex;
        } else {
            commentLength = endIndex - startIndex + endMatch.capturedLength();
        }
        setFormat(startIndex, commentLength, m_commentFmt);
        startIndex = text.indexOf(m_multiLineCommentStart, startIndex + commentLength);
    }
}
