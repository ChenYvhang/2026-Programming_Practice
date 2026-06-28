#include "editor/codeeditor.h"
#include <QPainter>
#include <QTextBlock>

CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent) {
    m_lineNumberArea = new LineNumberArea(this);

    m_lineNumberBg = QColor(50, 48, 42);
    m_lineNumberFg = QColor(140, 132, 120);

    connect(this, &CodeEditor::blockCountChanged,
            this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest,
            this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged,
            this, &CodeEditor::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();

    QFont font("Consolas", 13);
    font.setStyleHint(QFont::Monospace);
    setFont(font);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);

    setLineWrapMode(QPlainTextEdit::NoWrap);

    setStyleSheet(
        "QPlainTextEdit { background-color: #1E1E1E; color: #d8d0c0; "
        "  border: 1px solid #c8c0b0; selection-background-color: #5a4a3a; }"
    );
}

int CodeEditor::lineNumberAreaWidth() const {
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) { max /= 10; ++digits; }
    return 10 + fontMetrics().horizontalAdvance('9') * digits;
}

void CodeEditor::updateLineNumberAreaWidth(int) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy) {
    if (dy)
        m_lineNumberArea->scroll(0, dy);
    else
        m_lineNumberArea->update(0, rect.y(), m_lineNumberArea->width(), rect.height());

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent *event) {
    QPlainTextEdit::resizeEvent(event);
    QRect cr = contentsRect();
    m_lineNumberArea->setGeometry(
        QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}



// 逐步执行行高亮
void CodeEditor::setExecutionLine(int lineNumber)
{
    m_executionLine = lineNumber;
    highlightCurrentLine();
}

void CodeEditor::clearExecutionLine()
{
    m_executionLine = -1;
    highlightCurrentLine();
}


bool CodeEditor::focusAndPulseRange(int startPos, int endPos)
{
    if (!document()) return false;
    int docLen = document()->characterCount() - 1;
    if (docLen <= 0) return false;
    startPos = qBound(0, startPos, docLen);
    endPos = qBound(0, endPos, docLen);
    if (endPos <= startPos) return false;

    if (m_navigationPulseTimer) {
        m_navigationPulseTimer->stop();
        m_navigationPulseTimer->deleteLater();
        m_navigationPulseTimer = nullptr;
    }

    QTextCursor cursor(document());
    cursor.setPosition(startPos);
    cursor.setPosition(endPos, QTextCursor::KeepAnchor);
    setTextCursor(cursor);
    centerCursor();

    QTextEdit::ExtraSelection sel;
    sel.cursor = cursor;
    sel.format.setBackground(m_darkMode
        ? QColor(220, 45, 35, 120)
        : QColor(255, 80, 60, 140));
    sel.format.setForeground(m_darkMode ? QColor("#fff0e8") : QColor("#3a0804"));
    sel.format.setFontWeight(QFont::Bold);

    m_navigationSelections.clear();
    m_navigationSelections.append(sel);
    m_navigationPulseVisible = true;
    applyExtraSelections();

    m_navigationPulseTimer = new QTimer(this);
    m_navigationPulseTimer->setInterval(180);
    int *ticks = new int(0);
    connect(m_navigationPulseTimer, &QTimer::timeout, this, [this, ticks]() {
        ++(*ticks);
        m_navigationPulseVisible = ((*ticks) % 2) == 0;
        applyExtraSelections();
        if (*ticks >= 12) {
            m_navigationPulseVisible = true;
            applyExtraSelections();
            if (m_navigationPulseTimer) {
                m_navigationPulseTimer->stop();
                m_navigationPulseTimer->deleteLater();
                m_navigationPulseTimer = nullptr;
            }
            delete ticks;
        }
    });
    m_navigationPulseTimer->start();
    return true;
}

bool CodeEditor::focusAndPulseLine(int lineNumber)
{
    QTextBlock block = document()->findBlockByNumber(lineNumber);
    if (!block.isValid()) return false;

    if (m_navigationPulseTimer) {
        m_navigationPulseTimer->stop();
        m_navigationPulseTimer->deleteLater();
        m_navigationPulseTimer = nullptr;
    }

    QTextCursor cursor(document());
    cursor.setPosition(block.position());
    cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    setTextCursor(cursor);
    centerCursor();

    QTextEdit::ExtraSelection sel;
    sel.cursor = cursor;
    sel.format.setBackground(m_darkMode
        ? QColor(220, 45, 35, 90)
        : QColor(255, 80, 60, 120));
    sel.format.setProperty(QTextFormat::FullWidthSelection, true);

    m_navigationSelections.clear();
    m_navigationSelections.append(sel);
    m_navigationPulseVisible = true;
    applyExtraSelections();

    m_navigationPulseTimer = new QTimer(this);
    m_navigationPulseTimer->setInterval(180);
    int *ticks = new int(0);
    connect(m_navigationPulseTimer, &QTimer::timeout, this, [this, ticks]() {
        ++(*ticks);
        m_navigationPulseVisible = ((*ticks) % 2) == 0;
        applyExtraSelections();
        if (*ticks >= 12) {
            m_navigationPulseVisible = true;
            applyExtraSelections();
            if (m_navigationPulseTimer) {
                m_navigationPulseTimer->stop();
                m_navigationPulseTimer->deleteLater();
                m_navigationPulseTimer = nullptr;
            }
            delete ticks;
        }
    });
    m_navigationPulseTimer->start();
    return true;
}

void CodeEditor::clearNavigationPulse()
{
    if (m_navigationPulseTimer) {
        m_navigationPulseTimer->stop();
        m_navigationPulseTimer->deleteLater();
        m_navigationPulseTimer = nullptr;
    }
    m_navigationSelections.clear();
    m_navigationPulseVisible = true;
    applyExtraSelections();
}



// 解析高亮
void CodeEditor::setParsedHighlights(const QVector<HighlightToken> &tokens)
{
    m_parsedSelections.clear();

    for (const auto &token : tokens) {
        if (!token.range.isValid())
            continue;

        QTextEdit::ExtraSelection sel;
        QTextCursor cursor(document());
        cursor.setPosition(token.range.startPos);
        cursor.setPosition(token.range.endPos, QTextCursor::KeepAnchor);
        sel.cursor = cursor;

        switch (token.kind) {
        case HighlightKind::ClassName:
            sel.format.setBackground(m_darkMode
                ? QColor(70, 160, 140, 140) : QColor(40, 130, 110, 120));
            sel.format.setForeground(m_darkMode
                ? QColor("#90e0d0") : QColor("#1a5040"));
            sel.format.setFontUnderline(true);
            sel.format.setUnderlineColor(m_darkMode
                ? QColor("#40c0a8") : QColor("#208060"));
            sel.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
            break;
        case HighlightKind::ObjectName:
            sel.format.setBackground(m_darkMode
                ? QColor(200, 140, 60, 140) : QColor(180, 120, 50, 120));
            sel.format.setForeground(m_darkMode
                ? QColor("#ffd080") : QColor("#704010"));
            sel.format.setFontUnderline(true);
            sel.format.setUnderlineColor(m_darkMode
                ? QColor("#e0a030") : QColor("#a06010"));
            sel.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
            break;
        case HighlightKind::VirtualFunc:
            sel.format.setBackground(m_darkMode
                ? QColor(180, 70, 70, 140) : QColor(160, 60, 60, 120));
            sel.format.setForeground(m_darkMode
                ? QColor("#ffa0a0") : QColor("#801010"));
            sel.format.setFontUnderline(true);
            sel.format.setUnderlineColor(m_darkMode
                ? QColor("#e06060") : QColor("#a02020"));
            sel.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
            break;
        case HighlightKind::Inheritance:
            sel.format.setBackground(m_darkMode
                ? QColor(100, 120, 200, 140) : QColor(80, 100, 180, 120));
            sel.format.setForeground(m_darkMode
                ? QColor("#a8c0ff") : QColor("#102060"));
            sel.format.setFontUnderline(true);
            sel.format.setUnderlineColor(m_darkMode
                ? QColor("#80a0e0") : QColor("#3040a0"));
            sel.format.setUnderlineStyle(QTextCharFormat::SingleUnderline);
            break;
        }

        m_parsedSelections.append(sel);
    }

    applyExtraSelections();
}

void CodeEditor::clearParsedHighlights()
{
    m_parsedSelections.clear();
    applyExtraSelections();
}

void CodeEditor::setDarkMode(bool dark)
{
    if (m_darkMode == dark) return;
    m_darkMode = dark;

    if (m_darkMode) {
        m_lineNumberBg = QColor(50, 48, 42);
        m_lineNumberFg = QColor(140, 132, 120);
    } else {
        m_lineNumberBg = QColor(250, 246, 240);
        m_lineNumberFg = QColor(160, 150, 135);
    }
    m_lineNumberArea->update();

    // 使用新颜色重新应用高亮
    highlightCurrentLine();
}

void CodeEditor::applyExtraSelections()
{
    QList<QTextEdit::ExtraSelection> extra;

    // 解析高亮（语义着色）
    for (const auto &sel : m_parsedSelections)
        extra.append(sel);

    // 当前行高亮
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection sel;
        sel.format.setBackground(m_darkMode
            ? QColor(180, 140, 80, 20) : QColor(180, 140, 80, 15));
        sel.format.setProperty(QTextFormat::FullWidthSelection, true);
        sel.cursor = textCursor();
        sel.cursor.clearSelection();
        extra.append(sel);
    }

    // 执行行高亮
    if (m_executionLine >= 0) {
        QTextBlock block = document()->findBlockByNumber(m_executionLine);
        if (block.isValid()) {
            QTextEdit::ExtraSelection sel;
            sel.format.setBackground(m_darkMode
                ? QColor(0x2D, 0x5A, 0x27, 80) : QColor(0xD4, 0xED, 0xDA, 120));
            sel.format.setForeground(m_darkMode
                ? QColor("#90ee90") : QColor("#1a5c1a"));
            sel.format.setProperty(QTextFormat::FullWidthSelection, true);

            QTextCursor cursor(document());
            cursor.setPosition(block.position());
            sel.cursor = cursor;
            sel.cursor.clearSelection();

            extra.append(sel);
        }
    }

    // AI导航高亮
    if (m_navigationPulseVisible) {
        for (const auto &sel : m_navigationSelections)
            extra.append(sel);
    }

    setExtraSelections(extra);
}

void CodeEditor::highlightCurrentLine()
{
    applyExtraSelections();
}



// 行号区域绘制
void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event) {
    QPainter painter(m_lineNumberArea);
    painter.fillRect(event->rect(), m_lineNumberBg);

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            painter.setPen(m_lineNumberFg);
            painter.drawText(0, top, m_lineNumberArea->width() - 4,
                             fontMetrics().height(), Qt::AlignRight, number);
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}
