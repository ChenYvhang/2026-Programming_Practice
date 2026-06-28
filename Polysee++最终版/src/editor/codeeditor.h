#pragma once
#include <QPlainTextEdit>
#include <QTimer>
#include "model/parseddata.h"

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit CodeEditor(QWidget *parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent *event);
    int  lineNumberAreaWidth() const;

    void setParsedHighlights(const QVector<HighlightToken> &tokens);
    void clearParsedHighlights();
    void setDarkMode(bool dark);

    // 逐步执行行高亮
    void setExecutionLine(int lineNumber);  // 从0开始计数，-1表示清除
    int executionLine() const { return m_executionLine; }
    void clearExecutionLine();

    // AI导航高亮
    bool focusAndPulseRange(int startPos, int endPos);
    bool focusAndPulseLine(int lineNumber);
    void clearNavigationPulse();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void updateLineNumberArea(const QRect &rect, int dy);
    void highlightCurrentLine();

private:
    QWidget *m_lineNumberArea;
    bool m_darkMode = true;
    QColor m_lineNumberBg;
    QColor m_lineNumberFg;
    QVector<QTextEdit::ExtraSelection> m_parsedSelections;
    QVector<QTextEdit::ExtraSelection> m_navigationSelections;
    QTimer *m_navigationPulseTimer = nullptr;
    bool m_navigationPulseVisible = true;
    int m_executionLine = -1;  // 从0开始计数，-1表示无执行高亮
    void applyExtraSelections();
};

class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(CodeEditor *editor) : QWidget(editor), m_editor(editor) {}
    QSize sizeHint() const override { return QSize(m_editor->lineNumberAreaWidth(), 0); }
protected:
    void paintEvent(QPaintEvent *event) override { m_editor->lineNumberAreaPaintEvent(event); }
private:
    CodeEditor *m_editor;
};
