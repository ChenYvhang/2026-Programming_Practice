#pragma once
#include <QMainWindow>
#include <QSplitter>
#include <QToolBar>
#include <QAction>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QButtonGroup>
#include <QJsonObject>
#include "editor/codeeditor.h"
#include "editor/syntaxhighlighter.h"
#include "parser/cppparser.h"
#include "visualizer/polymorphismview.h"
#include "visualizer/memoryview.h"
#include "theme/thememanager.h"

class QTimer;
class StepController;
class PolySeeAssistant;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onParseAndVisualize();
    void onLoadSample();
    void onPolyModeChanged(int id);
    void onExportImage();
    void onThemeToggled();
    void applyTheme();

    // 步骤控制器槽函数
    void onStepChanged(int stepIndex, const ExecutionStep &step);
    void onTraceLoaded(int totalSteps);
    void onTraceCleared();
    void onPrevStep();
    void onNextStep();
    void onSliderValueChanged(int value);
    void onAutoPlay();

    // PolySee AI
    void onPolySeeUiCommand(const QJsonObject &command);
    void onMemoryElementExplainRequested(const QString &question, const QString &elementContext);
    void onMemoryElementFocused(const QString &selector, const QString &elementContext);
    void onPolySeeWhatIfRequested(const QString &variant);
    void onPolySeeMinefieldRequested();

private:
    void setupUI();
    void setupToolBar();
    void setupStatusBar();

    ThemeManager *m_themeManager; // 主题

    // 编辑器
    CodeEditor           *m_editor;
    CppSyntaxHighlighter  *m_highlighter;
    CppParser              m_parser;

    // 分割器
    QSplitter *m_topLevelSplitter;   // 垂直分割主区域和时间线
    QSplitter *m_mainSplitter;       // 水平分割编辑器和可视化区
    QSplitter *m_vizSplitter;        // 水平分割多态可视化和内存可视化

    // 可视化
    PolymorphismView *m_polyView;
    MemoryView       *m_memView;
    QLabel           *m_polyHeader;
    QLabel           *m_memHeader;

    // 模式工具栏
    QToolBar     *m_modeToolBar;
    QButtonGroup *m_polyModeGroup;

    // 时间线
    QWidget     *m_consolePanel;
    QSlider     *m_timelineSlider;
    QPushButton *m_prevBtn;
    QPushButton *m_nextBtn;
    QLabel      *m_timelineLabel;


    QLabel  *m_statusLabel; // 状态栏

    ParseResult m_lastParseResult; // 缓存的解析结果

    // 步骤控制
    StepController *m_stepController;
    QTimer         *m_playTimer = nullptr;  // 用于自动播放

    // AI
    PolySeeAssistant *m_polySee = nullptr;
    QAction          *m_polySeeAction = nullptr;

    QString buildSystemContext() const;
    void applyPolySeeAction(const QJsonObject &action);
    void showWhatIfSnapshot(const QString &variant, const QString &title = QString(), const QString &note = QString());
    QString buildWhatIfCode(const QString &variant) const;

    // AI 源码导航（MemoryView）
    bool focusCodeForSelector(const QString &selector, QString *why = nullptr);
    bool focusCodeRange(const CodeRange &range);
    CodeRange findIdentifierRangeGlobal(const QString &identifier) const;
    CodeRange findIdentifierRangeInClass(const QString &className, const QString &identifier) const;
    CodeRange classBodyRange(const QString &className) const;

    // 排雷模拟
    QVector<QJsonObject> detectMinefieldIssues(const ParseResult &result) const;
    QString buildMinefieldReport(const ParseResult &result, const QVector<QJsonObject> &issues) const;
    void runMinefieldSimulation();
    void loadMinefieldChallenge();

    // 动作
    QAction *m_parseAction;
    QAction *m_sampleAction;
    QAction *m_exportAction;
    QAction *m_themeToggleAction;
};
