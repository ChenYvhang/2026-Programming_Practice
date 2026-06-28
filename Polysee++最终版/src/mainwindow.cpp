#include "mainwindow.h"
#include "stepcontroller.h"
#include "assistant/polyseeassistant.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMessageBox>
#include <QFileDialog>
#include <QApplication>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QTextStream>
#include <QSet>
#include <QMap>
#include <QJsonArray>
#include <QJsonValue>
#include <QRegularExpression>


namespace {
int sourceLineForPosition(const QString &text, int pos)
{
    pos = qBound(0, pos, text.size());
    return text.left(pos).count(QLatin1Char('\n'));
}

QString selectorValue(const QString &selector, const QString &key)
{
    QRegularExpression re(QStringLiteral("(?:^|\\s)%1:([^\\s]+)").arg(QRegularExpression::escape(key)));
    auto m = re.match(selector);
    return m.hasMatch() ? m.captured(1).trimmed() : QString();
}

bool classHasVirtualDestructor(const ClassInfo &ci)
{
    for (const auto &vf : ci.virtualFuncs) {
        if (vf.isDestructor)
            return true;
    }
    return false;
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    m_themeManager = new ThemeManager(this);
    setupUI();
    setupToolBar();
    setupStatusBar();

    connect(m_themeManager, &ThemeManager::themeChanged,
            this, &MainWindow::applyTheme);

    // 步骤控制器
    m_stepController = new StepController(this);
    connect(m_stepController, &StepController::stepChanged,
            this, &MainWindow::onStepChanged);
    connect(m_stepController, &StepController::traceLoaded,
            this, &MainWindow::onTraceLoaded);
    connect(m_stepController, &StepController::traceCleared,
            this, &MainWindow::onTraceCleared);

    // 自动播放定时器
    m_playTimer = new QTimer(this);
    m_playTimer->setInterval(1200);
    connect(m_playTimer, &QTimer::timeout, this, &MainWindow::onAutoPlay);

    // PolySee AI
    m_polySee = new PolySeeAssistant(this);
    m_polySee->setContextProvider([this]() { return buildSystemContext(); });
    addDockWidget(Qt::RightDockWidgetArea, m_polySee);
    m_polySee->hide();  // 默认隐藏

    connect(m_polySee, &PolySeeAssistant::uiCommandReceived,
            this, &MainWindow::onPolySeeUiCommand);
    connect(m_polySee, &PolySeeAssistant::whatIfRequested,
            this, &MainWindow::onPolySeeWhatIfRequested);
    connect(m_polySee, &PolySeeAssistant::minefieldRequested,
            this, &MainWindow::onPolySeeMinefieldRequested);
    connect(m_memView, &MemoryView::explainElementRequested,
            this, &MainWindow::onMemoryElementExplainRequested);
    connect(m_memView, &MemoryView::focusElementRequested,
            this, &MainWindow::onMemoryElementFocused);

    // 连接时间线控件
    connect(m_prevBtn, &QPushButton::clicked, this, &MainWindow::onPrevStep);
    connect(m_nextBtn, &QPushButton::clicked, this, &MainWindow::onNextStep);
    connect(m_timelineSlider, &QSlider::valueChanged, this, &MainWindow::onSliderValueChanged);

    applyTheme();  // 初始绘制
    onLoadSample();
    resize(1600, 900);
}


// 布局设置
void MainWindow::setupUI() {
    // 编辑器
    m_editor = new CodeEditor(this);
    m_highlighter = new CppSyntaxHighlighter(m_editor->document());
    m_editor->setPlainText("// Enter C++ code here...\n");

    // 多态视图
    auto *polyWrapper = new QWidget(this);
    auto *polyLayout  = new QVBoxLayout(polyWrapper);
    polyLayout->setContentsMargins(0, 0, 0, 0);
    polyLayout->setSpacing(0);

    m_polyHeader = new QLabel(QString::fromUtf8("POLYMORPHISM  多态拓扑"), polyWrapper);
    m_polyHeader->setObjectName(QStringLiteral("vizHeader"));
    m_polyHeader->setAlignment(Qt::AlignCenter);
    polyLayout->addWidget(m_polyHeader);

    m_polyView = new PolymorphismView(polyWrapper);
    polyLayout->addWidget(m_polyView);

    // 多态模式栏
    m_modeToolBar = new QToolBar(polyWrapper);
    m_modeToolBar->setMovable(false);
    m_modeToolBar->setIconSize(QSize(1, 1));
    polyLayout->addWidget(m_modeToolBar);

    // 内存视图
    auto *memWrapper = new QWidget(this);
    auto *memLayout  = new QVBoxLayout(memWrapper);
    memLayout->setContentsMargins(0, 0, 0, 0);
    memLayout->setSpacing(0);

    m_memHeader = new QLabel(QString::fromUtf8("MEMORY  堆栈内存"), memWrapper);
    m_memHeader->setObjectName(QStringLiteral("vizHeader"));
    m_memHeader->setAlignment(Qt::AlignCenter);
    memLayout->addWidget(m_memHeader);

    m_memView = new MemoryView(memWrapper);
    memLayout->addWidget(m_memView);

    // 可视化区分割器
    m_vizSplitter = new QSplitter(Qt::Horizontal, this);
    m_vizSplitter->setChildrenCollapsible(false);
    m_vizSplitter->addWidget(polyWrapper);
    m_vizSplitter->addWidget(memWrapper);
    m_vizSplitter->setStretchFactor(0, 1);
    m_vizSplitter->setStretchFactor(1, 1);

    // 主分割器
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->setChildrenCollapsible(false);
    m_mainSplitter->addWidget(m_editor);
    m_mainSplitter->addWidget(m_vizSplitter);
    m_mainSplitter->setStretchFactor(0, 4);
    m_mainSplitter->setStretchFactor(1, 6);

    // 时间线栏
    m_consolePanel = new QWidget(this);
    m_consolePanel->setObjectName(QStringLiteral("consolePanel"));
    m_consolePanel->setMinimumHeight(60);
    m_consolePanel->setMaximumHeight(120);

    auto *consoleLayout = new QVBoxLayout(m_consolePanel);
    consoleLayout->setContentsMargins(12, 6, 12, 6);
    consoleLayout->setSpacing(4);

    // 上边栏
    auto *consoleTopRow = new QHBoxLayout();
    m_timelineLabel = new QLabel(QString::fromUtf8("◆ Timeline  —  步进执行"), m_consolePanel);
    m_timelineLabel->setObjectName(QStringLiteral("sectionTitle"));
    consoleTopRow->addWidget(m_timelineLabel);
    consoleTopRow->addStretch();

    m_prevBtn = new QPushButton(QString::fromUtf8("◀  Prev"), m_consolePanel);
    m_prevBtn->setEnabled(false);
    consoleTopRow->addWidget(m_prevBtn);

    m_nextBtn = new QPushButton(QString::fromUtf8("Next  ▶"), m_consolePanel);
    m_nextBtn->setEnabled(false);
    consoleTopRow->addWidget(m_nextBtn);

    consoleLayout->addLayout(consoleTopRow);

    // 滑块行
    m_timelineSlider = new QSlider(Qt::Horizontal, m_consolePanel);
    m_timelineSlider->setMinimum(0);
    m_timelineSlider->setMaximum(0);
    m_timelineSlider->setValue(0);
    m_timelineSlider->setEnabled(false);
    m_timelineSlider->setTickPosition(QSlider::NoTicks);
    consoleLayout->addWidget(m_timelineSlider);

    // 顶层分割器
    m_topLevelSplitter = new QSplitter(Qt::Vertical, this);
    m_topLevelSplitter->setChildrenCollapsible(false);
    m_topLevelSplitter->addWidget(m_mainSplitter);
    m_topLevelSplitter->addWidget(m_consolePanel);
    m_topLevelSplitter->setStretchFactor(0, 8);
    m_topLevelSplitter->setStretchFactor(1, 2);

    setCentralWidget(m_topLevelSplitter);

    // 多态模式按钮
    m_polyModeGroup = new QButtonGroup(this);
    m_polyModeGroup->setExclusive(true);

    auto createModeBtn = [&](const QString &text, int id) {
        auto *btn = new QPushButton(text, m_modeToolBar);
        btn->setCheckable(true);
        m_polyModeGroup->addButton(btn, id);
        m_modeToolBar->addWidget(btn);
        return btn;
    };

    auto *treeBtn = createModeBtn(QString::fromUtf8("继承树"),
                                  PolymorphismView::InheritanceTree);
    createModeBtn(QString::fromUtf8("编译期"),
                  PolymorphismView::StaticBinding);
    createModeBtn(QString::fromUtf8("运行期"),
                  PolymorphismView::DynamicBinding);
    treeBtn->setChecked(true);

    connect(m_polyModeGroup, &QButtonGroup::idClicked,
            this, &MainWindow::onPolyModeChanged);

    // 设置合理的初始分割器位置
    m_mainSplitter->setSizes({520, 1080});
    m_vizSplitter->setSizes({540, 540});
}



// 工具栏
void MainWindow::setupToolBar() {
    auto *toolbar = addToolBar(QString::fromUtf8("工具栏"));
    toolbar->setMovable(false);

    m_parseAction = toolbar->addAction(
        QString::fromUtf8("解析与可视化"));
    connect(m_parseAction, &QAction::triggered,
            this, &MainWindow::onParseAndVisualize);

    m_exportAction = toolbar->addAction(
        QString::fromUtf8("导出图片"));
    connect(m_exportAction, &QAction::triggered,
            this, &MainWindow::onExportImage);

    m_sampleAction = toolbar->addAction(
        QString::fromUtf8("加载示例代码"));
    connect(m_sampleAction, &QAction::triggered,
            this, &MainWindow::onLoadSample);

    toolbar->addSeparator();

    // PolySee AI助手
    m_polySeeAction = toolbar->addAction(
        QString::fromUtf8("PolySee AI"));
    m_polySeeAction->setShortcut(QKeySequence(Qt::Key_F1));
    m_polySeeAction->setShortcutContext(Qt::WindowShortcut);
    connect(m_polySeeAction, &QAction::triggered, this, [this]() {
        m_polySee->toggleAssistant();
    });

    auto *whatIfAction = toolbar->addAction(QString::fromUtf8("What-If"));
    whatIfAction->setToolTip(QString::fromUtf8("生成一份不修改原代码的平行时空内存快照"));
    connect(whatIfAction, &QAction::triggered, this, [this]() {
        onPolySeeWhatIfRequested(QStringLiteral("auto"));
    });

    auto *minefieldAction = toolbar->addAction(QString::fromUtf8("排雷模拟"));
    minefieldAction->setToolTip(QString::fromUtf8("对当前编辑器中的实际代码运行排雷模拟；若没有有效代码则加载教学示例"));
    connect(minefieldAction, &QAction::triggered, this, &MainWindow::onPolySeeMinefieldRequested);

    toolbar->addSeparator();

    m_themeToggleAction = toolbar->addAction(
        QString::fromUtf8("☾  主题  /  ☀  Theme"));
    connect(m_themeToggleAction, &QAction::triggered,
            this, &MainWindow::onThemeToggled);
}



// 状态栏
void MainWindow::setupStatusBar() {
    m_statusLabel = new QLabel(
        QString::fromUtf8(" 就绪 - 点击「解析与可视化」开始"));
    statusBar()->addWidget(m_statusLabel);
}



// 主题
void MainWindow::onThemeToggled() {
    m_themeManager->toggle();
}

void MainWindow::applyTheme() {
    // 全局样式表
    setStyleSheet(m_themeManager->globalStyleSheet());
    if (statusBar())
        statusBar()->setStyleSheet(QString());  // 已由全局样式覆盖

    // 编辑器
    m_editor->setStyleSheet(m_themeManager->editorStyleSheet());
    bool dark = (m_themeManager->currentTheme() == ThemeManager::Dark);
    m_editor->setDarkMode(dark);
    // 使用更新后的颜色重新应用语义高亮
    if (!m_lastParseResult.highlightTokens.isEmpty())
        m_editor->setParsedHighlights(m_lastParseResult.highlightTokens);

    // 控制台面板
    m_consolePanel->setStyleSheet(m_themeManager->consoleStyleSheet());

    // 可视化标题
    QString headerQss = m_themeManager->vizHeaderStyle();
    m_polyHeader->setStyleSheet(headerQss);
    m_memHeader->setStyleSheet(headerQss);

    // 模式工具栏按钮
    QString btnQss = m_themeManager->toolbarStyleSheet();
    for (auto *btn : m_polyModeGroup->buttons())
        btn->setStyleSheet(btnQss);

    // 传播到可视化视图
    m_polyView->setThemeColors(
        m_themeManager->baseBackground(),
        m_themeManager->panelBackground(),
        m_themeManager->accentColor(),
        m_themeManager->textPrimary(),
        m_themeManager->textSecondary());

    m_memView->setThemeColors(
        m_themeManager->baseBackground(),
        m_themeManager->panelBackground(),
        m_themeManager->accentColor(),
        m_themeManager->textPrimary(),
        m_themeManager->textSecondary());

    // 如果有活跃步骤，重新应用执行行高亮
    if (m_stepController && m_stepController->hasTrace() && m_stepController->currentStepData()) {
        m_editor->setExecutionLine(m_stepController->currentLineNumber());
    }
}


// 系统上下文构建器
QString MainWindow::buildSystemContext() const {
    QString ctx;
    QTextStream s(&ctx);

    // UI控制协议
    s << "=== POLYSEE UI CONTROL PROTOCOL ===\n";
    s << "When useful, append exactly one hidden block to your answer:\n";
    s << "<polysee-ui>{\"actions\":[{\"type\":\"highlight\",\"view\":\"memory\",\"selector\":\"object:dog vptr\"}]}</polysee-ui>\n";
    s << "Supported action types: highlight, jump_step, switch_mode, what_if. Highlight automatically mirrors memory focus back to the source line/range when possible.\n";
    s << "Selectors are matched against semantic tags in the visualizer: object:<name>, class:<Class>, vptr, padding, member:<field>, vtable:<Class>, entry:<index>.\n";
    s << "For object slicing or destructor/leak explanations, use jump_step with step/step_index and optionally what_if.\n";
    s << "Do not mention the hidden block in the visible answer.\n\n";

    // 源代码
    s << "=== SOURCE CODE ===\n";
    QString code = m_editor->toPlainText();
    if (code.trimmed().isEmpty()) {
        s << "(no code in editor)\n";
    } else {
        // 包含带行号的完整代码
        QStringList lines = code.split('\n');
        for (int i = 0; i < lines.size(); ++i) {
            s << QString::number(i + 1).rightJustified(4) << "| " << lines[i] << "\n";
        }
    }

    // 执行状态
    s << "\n=== EXECUTION STATE ===\n";

    if (m_stepController && m_stepController->hasTrace()) {
        int curStep = m_stepController->currentStep();
        int total   = m_stepController->totalSteps();
        const ExecutionStep *stepPtr = m_stepController->currentStepData();

        s << "Step: " << (curStep + 1) << " / " << total << "\n";

        if (stepPtr) {
            s << "Description: " << stepPtr->description << "\n";
            s << "Line: " << (stepPtr->lineNumber + 1) << "\n";
            s << "Code Snippet: " << stepPtr->codeSnippet.trimmed() << "\n";

            // 活跃对象名称
            if (!stepPtr->activeObjectNames.isEmpty()) {
                s << "Active Objects: ";
                for (int i = 0; i < stepPtr->activeObjectNames.size(); ++i) {
                    if (i > 0) s << ", ";
                    s << stepPtr->activeObjectNames[i];
                }
                s << "\n";
            }

            // 本步骤中新创建的对象
            if (!stepPtr->newlyCreatedObjects.isEmpty()) {
                s << "Newly Created: ";
                for (int i = 0; i < stepPtr->newlyCreatedObjects.size(); ++i) {
                    if (i > 0) s << ", ";
                    s << stepPtr->newlyCreatedObjects[i];
                }
                s << "\n";
            }
        }
    } else {
        s << "(no execution trace — code not yet parsed)\n";
    }

    // 内存状态
    s << "\n=== MEMORY LAYOUT ===\n";

    if (m_lastParseResult.classes.isEmpty() && m_lastParseResult.objects.isEmpty()) {
        s << "(not yet parsed)\n";
    } else {
        // 构建类查找映射
        QMap<QString, const ClassInfo*> classMap;
        for (const auto &ci : m_lastParseResult.classes)
            classMap[ci.name] = &ci;

        // 确定当前步骤中的活跃对象
        QSet<QString> activeSet;
        if (m_stepController && m_stepController->hasTrace()) {
            const ExecutionStep *stepPtr = m_stepController->currentStepData();
            if (stepPtr) {
                for (const QString &name : stepPtr->activeObjectNames)
                    activeSet.insert(name);
            }
        } else {
            // 无步骤跟踪时显示所有对象
            for (const auto &obj : m_lastParseResult.objects)
                activeSet.insert(obj.name);
        }

        // 按分配类型分组对象
        QVector<const ObjectInstance*> stackObjs, heapObjs;
        for (const auto &obj : m_lastParseResult.objects) {
            if (!activeSet.contains(obj.name) && m_stepController && m_stepController->hasTrace())
                continue;
            if (obj.allocType == AllocType::Stack)
                stackObjs.append(&obj);
            else
                heapObjs.append(&obj);
        }

        auto writeObject = [&](const ObjectInstance &obj) {
            const ClassInfo *ci = classMap.value(obj.className, nullptr);

            s << "  [" << (obj.allocType == AllocType::Stack ? "Stack" : "Heap")
              << "] " << obj.name << " : " << obj.className;

            if (ci) {
                s << " (size=" << ci->objectSize
                  << ", align=" << ci->alignment
                  << ", hasVptr=" << (ci->hasOwnVptr ? "yes" : "no") << ")";

                // 虚表信息
                if (!ci->vtables.isEmpty()) {
                    s << "\n    VPtr -> ";
                    for (int vi = 0; vi < ci->vtables.size(); ++vi) {
                        const auto &vt = ci->vtables[vi];
                        if (vi > 0) s << " | ";
                        s << "vtable[" << vt.introClass << "] @offset=" << vt.vptrOffset;
                        s << " (" << vt.entries.size() << " entries)";
                        // 列出前几个条目
                        int show = qMin(vt.entries.size(), 6);
                        for (int ei = 0; ei < show; ++ei) {
                            s << "\n      [" << vt.entries[ei].index << "] "
                              << vt.entries[ei].className << "::" << vt.entries[ei].funcName;
                            if (vt.entries[ei].isThunk)
                                s << " (thunk)";
                        }
                        if (vt.entries.size() > show)
                            s << "\n      ... (" << (vt.entries.size() - show) << " more)";
                    }
                }
            } else {
                s << " (class info not found)";
            }
            s << "\n";

            // viewer（指针/引用）
            if (!obj.viewers.isEmpty()) {
                for (const auto &v : obj.viewers) {
                    s << "    Viewer: " << v.ptrType
                      << (v.isReference ? "& " : "* ")
                      << v.ptrName;
                    s << " (views " << obj.className << " as " << v.ptrType << ")\n";
                }
            }
        };

        if (!stackObjs.isEmpty()) {
            s << "--- Stack ---\n";
            for (const auto *obj : stackObjs)
                writeObject(*obj);
        }
        if (!heapObjs.isEmpty()) {
            s << "--- Heap ---\n";
            for (const auto *obj : heapObjs)
                writeObject(*obj);
        }
        if (stackObjs.isEmpty() && heapObjs.isEmpty()) {
            s << "(no active objects at this step)\n";
        }
    }

    // 多态位置
    s << "\n=== POLYMORPHIC SITES ===\n";

    if (m_stepController && m_stepController->hasTrace()) {
        const ExecutionStep *stepPtr = m_stepController->currentStepData();
        if (stepPtr && !stepPtr->polySites.isEmpty()) {
            for (int i = 0; i < stepPtr->polySites.size(); ++i) {
                const auto &ps = stepPtr->polySites[i];
                s << "  " << (i + 1) << ". [" << ps.mechanism << "] "
                  << ps.baseType << " -> " << ps.derivedType
                  << "  (" << ps.description << ")\n";
            }
        } else if (!m_lastParseResult.polySites.isEmpty()) {
            // 没有特定步骤时显示所有检测到的位置
            for (int i = 0; i < m_lastParseResult.polySites.size(); ++i) {
                const auto &ps = m_lastParseResult.polySites[i];
                s << "  " << (i + 1) << ". [" << ps.mechanism << "] "
                  << ps.baseType << " -> " << ps.derivedType
                  << "  (" << ps.description << ")\n";
            }
        } else {
            s << "(no polymorphic sites detected)\n";
        }
    } else if (!m_lastParseResult.polySites.isEmpty()) {
        for (int i = 0; i < m_lastParseResult.polySites.size(); ++i) {
            const auto &ps = m_lastParseResult.polySites[i];
            s << "  " << (i + 1) << ". [" << ps.mechanism << "] "
              << ps.baseType << " -> " << ps.derivedType
              << "  (" << ps.description << ")\n";
        }
    } else {
        s << "(no polymorphic sites)\n";
    }

    // 虚表摘要
    s << "\n=== VTABLE SUMMARY ===\n";

    if (!m_lastParseResult.classes.isEmpty()) {
        for (const auto &ci : m_lastParseResult.classes) {
            if (!ci.hasVirtual || ci.vtables.isEmpty())
                continue;

            s << "Class: " << ci.name;
            if (!ci.baseClasses.isEmpty()) {
                s << " (bases: ";
                for (int bi = 0; bi < ci.baseClasses.size(); ++bi) {
                    if (bi > 0) s << ", ";
                    s << ci.baseClasses[bi].baseName;
                }
                s << ")";
            }
            s << "\n";

            for (const auto &vt : ci.vtables) {
                s << "  VTable[" << vt.introClass << "] @vptr_offset=" << vt.vptrOffset << "\n";
                for (const auto &entry : vt.entries) {
                    s << "    [" << entry.index << "] " << entry.funcName
                      << "  (owner: " << entry.className;
                    if (entry.isThunk)
                        s << ", thunk adjust=" << entry.thunkOffset;
                    s << ")\n";
                }
            }
        }
    } else {
        s << "(not yet parsed)\n";
    }

    // 解析警告
    if (!m_lastParseResult.errors.isEmpty()) {
        s << "\n=== PARSE WARNINGS ===\n";
        for (const auto &err : m_lastParseResult.errors)
            s << "  - " << err << "\n";
    }

    return ctx;
}



// PolySee UI命令协议/教学模式
void MainWindow::onPolySeeUiCommand(const QJsonObject &command) {
    if (command.contains(QStringLiteral("actions")) && command.value(QStringLiteral("actions")).isArray()) {
        QJsonArray actions = command.value(QStringLiteral("actions")).toArray();
        for (const QJsonValue &v : actions) {
            if (v.isObject())
                applyPolySeeAction(v.toObject());
        }
        return;
    }
    applyPolySeeAction(command);
}

void MainWindow::applyPolySeeAction(const QJsonObject &action) {
    QString type = action.value(QStringLiteral("type")).toString().toLower().trimmed();
    if (type.isEmpty())
        type = action.value(QStringLiteral("action")).toString().toLower().trimmed();

    if (type == QStringLiteral("highlight") || type == QStringLiteral("focus")) {
        QString selector = action.value(QStringLiteral("selector")).toString();
        if (selector.isEmpty()) selector = action.value(QStringLiteral("target")).toString();
        if (selector.isEmpty()) selector = action.value(QStringLiteral("id")).toString();
        bool memOk = m_memView->focusAndPulse(selector);
        QString codeWhy;
        bool codeOk = focusCodeForSelector(selector, &codeWhy);
        if (memOk && codeOk) {
            m_statusLabel->setText(QString::fromUtf8(" PolySee 已定位内存并联动源码: %1").arg(selector));
        } else if (memOk) {
            m_statusLabel->setText(QString::fromUtf8(" PolySee 已定位内存: %1；源码未精确匹配%2")
                .arg(selector, codeWhy.isEmpty() ? QString() : QStringLiteral("（%1）").arg(codeWhy)));
        } else if (codeOk) {
            m_statusLabel->setText(QString::fromUtf8(" PolySee 已定位源码: %1").arg(selector));
        } else {
            m_statusLabel->setText(QString::fromUtf8(" PolySee 未找到可定位元素: %1").arg(selector));
        }
        return;
    }

    if (type == QStringLiteral("jump_step") || type == QStringLiteral("goto_step")) {
        if (!m_stepController || !m_stepController->hasTrace()) {
            m_statusLabel->setText(QString::fromUtf8(" 当前没有可跳转的执行轨迹。"));
            return;
        }
        int stepIndex = -1;
        if (action.contains(QStringLiteral("step_index")))
            stepIndex = action.value(QStringLiteral("step_index")).toInt(-1);
        else if (action.contains(QStringLiteral("step")))
            stepIndex = action.value(QStringLiteral("step")).toInt(1) - 1; // 用户侧步骤编号从 1 开始
        if (stepIndex < 0) stepIndex = 0;
        if (stepIndex >= m_stepController->totalSteps())
            stepIndex = m_stepController->totalSteps() - 1;
        m_stepController->stepTo(stepIndex);
        m_statusLabel->setText(QString::fromUtf8(" PolySee 已跳转到 Step %1。")
            .arg(stepIndex + 1));
        return;
    }

    if (type == QStringLiteral("switch_mode")) {
        QString mode = action.value(QStringLiteral("mode")).toString().toLower();
        int id = PolymorphismView::InheritanceTree;
        if (mode.contains(QStringLiteral("static")) || mode.contains(QString::fromUtf8("编译")))
            id = PolymorphismView::StaticBinding;
        else if (mode.contains(QStringLiteral("dynamic")) || mode.contains(QStringLiteral("runtime")) || mode.contains(QString::fromUtf8("运行")))
            id = PolymorphismView::DynamicBinding;
        if (auto *btn = m_polyModeGroup->button(id))
            btn->setChecked(true);
        onPolyModeChanged(id);
        return;
    }

    if (type == QStringLiteral("what_if") || type == QStringLiteral("sandbox")) {
        QString variant = action.value(QStringLiteral("variant")).toString(QStringLiteral("auto"));
        QString title = action.value(QStringLiteral("title")).toString();
        QString note = action.value(QStringLiteral("note")).toString();
        showWhatIfSnapshot(variant, title, note);
        return;
    }
}

void MainWindow::onMemoryElementExplainRequested(const QString &question, const QString &elementContext) {
    if (m_polySee)
        m_polySee->askWithContext(question, elementContext);
}

void MainWindow::onMemoryElementFocused(const QString &selector, const QString &elementContext) {
    QString why;
    bool ok = focusCodeForSelector(selector, &why);
    if (ok) {
        m_statusLabel->setText(QString::fromUtf8(" 已联动源码定位: %1").arg(selector));
    } else if (!elementContext.isEmpty()) {
        m_statusLabel->setText(QString::fromUtf8(" 已高亮内存块；该区块没有直接源码 token，可右键呼叫 PolySee 解释。"));
    }
}

void MainWindow::onPolySeeWhatIfRequested(const QString &variant) {
    showWhatIfSnapshot(variant,
        QString::fromUtf8("What-If 平行时空快照"),
        QString::fromUtf8("该快照由 PolySee 按当前代码生成，不会修改左侧原代码。"));
}

void MainWindow::onPolySeeMinefieldRequested() {
    runMinefieldSimulation();
}

bool MainWindow::focusCodeRange(const CodeRange &range)
{
    if (!range.isValid()) return false;
    return m_editor->focusAndPulseRange(range.startPos, range.endPos);
}

CodeRange MainWindow::classBodyRange(const QString &className) const
{
    CodeRange out;
    QString code = m_editor->toPlainText();
    const ClassInfo *ci = nullptr;
    for (const auto &c : m_lastParseResult.classes) {
        if (c.name == className) { ci = &c; break; }
    }
    if (!ci || !ci->classNameRange.isValid()) return out;

    int braceStart = code.indexOf(QLatin1Char('{'), ci->classNameRange.endPos);
    if (braceStart < 0) return out;
    int depth = 0;
    for (int i = braceStart; i < code.size(); ++i) {
        QChar ch = code.at(i);
        if (ch == QLatin1Char('{')) ++depth;
        else if (ch == QLatin1Char('}')) {
            --depth;
            if (depth == 0) {
                out.startPos = braceStart;
                out.endPos = i + 1;
                out.line = sourceLineForPosition(code, braceStart);
                return out;
            }
        }
    }
    return out;
}

CodeRange MainWindow::findIdentifierRangeInClass(const QString &className, const QString &identifier) const
{
    CodeRange body = classBodyRange(className);
    if (!body.isValid() || identifier.isEmpty()) return {};

    QString code = m_editor->toPlainText();
    QString slice = code.mid(body.startPos, body.endPos - body.startPos);
    QRegularExpression re;
    if (identifier.startsWith(QLatin1Char('~'))) {
        QString cls = QRegularExpression::escape(identifier.mid(1));
        re = QRegularExpression(QStringLiteral("~\\s*%1\\b").arg(cls));
    } else {
        re = QRegularExpression(QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(identifier)));
    }
    auto m = re.match(slice);
    if (!m.hasMatch()) return {};

    CodeRange out;
    out.startPos = body.startPos + m.capturedStart(0);
    out.endPos = body.startPos + m.capturedEnd(0);
    out.line = sourceLineForPosition(code, out.startPos);
    return out;
}

CodeRange MainWindow::findIdentifierRangeGlobal(const QString &identifier) const
{
    CodeRange out;
    if (identifier.isEmpty()) return out;
    QString code = m_editor->toPlainText();
    QRegularExpression re(QStringLiteral("\\b%1\\b").arg(QRegularExpression::escape(identifier)));
    auto m = re.match(code);
    if (!m.hasMatch()) return out;
    out.startPos = m.capturedStart(0);
    out.endPos = m.capturedEnd(0);
    out.line = sourceLineForPosition(code, out.startPos);
    return out;
}

bool MainWindow::focusCodeForSelector(const QString &selector, QString *why)
{
    if (selector.trimmed().isEmpty()) {
        if (why) *why = QStringLiteral("empty selector");
        return false;
    }

    QString objectName = selectorValue(selector, QStringLiteral("object"));
    QString className = selectorValue(selector, QStringLiteral("class"));
    QString vtableClass = selectorValue(selector, QStringLiteral("vtable"));
    QString fieldName = selectorValue(selector, QStringLiteral("field"));
    QString memberName = selectorValue(selector, QStringLiteral("member"));
    QString funcName = selectorValue(selector, QStringLiteral("func"));
    QString baseName = selectorValue(selector, QStringLiteral("base_class"));
    if (baseName.isEmpty()) baseName = selectorValue(selector, QStringLiteral("base"));

    const ObjectInstance *obj = nullptr;
    if (!objectName.isEmpty()) {
        for (const auto &o : m_lastParseResult.objects) {
            if (o.name.compare(objectName, Qt::CaseInsensitive) == 0) {
                obj = &o;
                if (className.isEmpty()) className = o.className;
                break;
            }
        }
    }
    if (className.isEmpty() && !vtableClass.isEmpty()) className = vtableClass;

    // 虚表条目最佳映射到源码中声明的虚函数。
    if (!funcName.isEmpty()) {
        CodeRange r;
        if (!className.isEmpty()) r = findIdentifierRangeInClass(className, funcName);
        if (!r.isValid()) r = findIdentifierRangeGlobal(funcName);
        if (focusCodeRange(r)) return true;
    }

    // 成员行映射到成员声明
    QString candidateMember = !fieldName.isEmpty() ? fieldName : memberName;
    if (!candidateMember.isEmpty()) {
        candidateMember = candidateMember.section(QLatin1Char(' '), -1).trimmed();
        while (candidateMember.startsWith(QLatin1Char('*')) || candidateMember.startsWith(QLatin1Char('&')))
            candidateMember.remove(0, 1);
        CodeRange r;
        if (!className.isEmpty()) r = findIdentifierRangeInClass(className, candidateMember);
        if (!r.isValid()) r = findIdentifierRangeGlobal(candidateMember);
        if (focusCodeRange(r)) return true;
    }

    // vptr和虚函数表
    QString lower = selector.toLower();
    if ((lower.contains(QStringLiteral("vptr")) || lower.contains(QStringLiteral("vtable"))) && !className.isEmpty()) {
        for (const auto &ci : m_lastParseResult.classes) {
            if (ci.name == className) {
                for (const auto &vf : ci.virtualFuncs) {
                    CodeRange r = findIdentifierRangeInClass(className, vf.name);
                    if (focusCodeRange(r)) return true;
                }
                if (focusCodeRange(ci.classNameRange)) return true;
            }
        }
    }

    if (!baseName.isEmpty()) {
        QString normalized = baseName;
        if (normalized.startsWith(QStringLiteral("Base:"), Qt::CaseInsensitive))
            normalized = normalized.mid(5).trimmed();
        for (const auto &ci : m_lastParseResult.classes) {
            if (ci.name.compare(normalized, Qt::CaseInsensitive) == 0 && focusCodeRange(ci.classNameRange))
                return true;
        }
    }

    if (lower.contains(QStringLiteral("padding")) && !className.isEmpty()) {
        CodeRange r = classBodyRange(className);
        if (r.isValid()) {
            m_editor->focusAndPulseLine(r.line);
            if (why) *why = QString::fromUtf8("padding 是布局结果，源码中没有单独 token，已定位到相关类定义");
            return true;
        }
    }

    if (obj && focusCodeRange(obj->objectNameRange)) return true;

    if (!className.isEmpty()) {
        for (const auto &ci : m_lastParseResult.classes) {
            if (ci.name.compare(className, Qt::CaseInsensitive) == 0 && focusCodeRange(ci.classNameRange))
                return true;
        }
    }

    if (why) *why = QString::fromUtf8("selector 无法映射到当前源码中的类、对象、成员或虚函数");
    return false;
}

QVector<QJsonObject> MainWindow::detectMinefieldIssues(const ParseResult &result) const
{
    QVector<QJsonObject> issues;
    QString code = m_editor->toPlainText();
    QStringList lines = code.split(QLatin1Char('\n'));

    auto addIssue = [&](const QString &category, const QString &severity,
                        int line, int stepIndex, const QString &selector,
                        const QString &message, const QString &snippet) {
        QJsonObject obj;
        obj.insert(QStringLiteral("category"), category);
        obj.insert(QStringLiteral("severity"), severity);
        obj.insert(QStringLiteral("line"), line);
        obj.insert(QStringLiteral("step_index"), stepIndex);
        obj.insert(QStringLiteral("selector"), selector);
        obj.insert(QStringLiteral("message"), message);
        obj.insert(QStringLiteral("code"), snippet.trimmed());
        issues.append(obj);
    };

    // 1) 时间线衍生问题：对象切片和不安全 delete 的精确步骤。
    for (const auto &step : result.executionTrace.steps) {
        QString desc = step.description;
        if (desc.contains(QString::fromUtf8("对象切片"))) {
            QString selector;
            QRegularExpression re(QStringLiteral(R"(^\s*(\w+)\s+(\w+)\s*[=(])"));
            auto m = re.match(step.codeSnippet);
            if (m.hasMatch()) selector = QStringLiteral("object:%1").arg(m.captured(2));
            addIssue(QStringLiteral("object_slicing"), QStringLiteral("high"),
                     step.lineNumber + 1, step.stepIndex, selector, desc, step.codeSnippet);
        }
        if (desc.contains(QString::fromUtf8("无虚析构")) || desc.contains(QString::fromUtf8("派生类析构可能被跳过"))) {
            QString selector;
            QRegularExpression re(QStringLiteral(R"(delete\s+(\w+))"));
            auto m = re.match(step.codeSnippet);
            if (m.hasMatch()) selector = QStringLiteral("object:%1").arg(m.captured(1));
            addIssue(QStringLiteral("non_virtual_destructor_delete"), QStringLiteral("critical"),
                     step.lineNumber + 1, step.stepIndex, selector, desc, step.codeSnippet);
        }
    }

    // 2) 类级潜在问题：有派生类的多态基类缺少虚析构函数。
    for (const auto &ci : result.classes) {
        bool hasDerived = false;
        for (const auto &d : result.classes) {
            for (const auto &b : d.baseClasses) {
                if (b.baseName == ci.name) { hasDerived = true; break; }
            }
            if (hasDerived) break;
        }
        if (ci.hasVirtual && hasDerived && !classHasVirtualDestructor(ci)) {
            addIssue(QStringLiteral("missing_virtual_destructor"), QStringLiteral("high"),
                     ci.classNameRange.line + 1, -1,
                     QStringLiteral("class:%1").arg(ci.name),
                     QString::fromUtf8("类 %1 有 virtual 函数且被继承，但析构函数不是 virtual；经 %1* 删除派生对象时会跳过派生类析构。").arg(ci.name),
                     QStringLiteral("class %1").arg(ci.name));
        }
    }

    // 3) Use-after-delete / 悬空指针启发式检测。
    QMap<QString, int> deletedLine;
    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i];
        QRegularExpression delRe(QStringLiteral(R"(\bdelete\s+(\w+)\s*;)"));
        auto dm = delRe.match(line);
        if (dm.hasMatch()) {
            deletedLine[dm.captured(1)] = i + 1;
            continue;
        }
        for (auto it = deletedLine.constBegin(); it != deletedLine.constEnd(); ++it) {
            QString ptr = it.key();
            QRegularExpression useRe(QStringLiteral(R"(\b%1\s*(?:->|\[|\.))").arg(QRegularExpression::escape(ptr)));
            if (useRe.match(line).hasMatch()) {
                addIssue(QStringLiteral("use_after_delete"), QStringLiteral("critical"),
                         i + 1, -1, QStringLiteral("object:%1").arg(ptr),
                         QString::fromUtf8("指针 %1 在第 %2 行 delete 后又被使用，形成悬空指针 / use-after-free。")
                            .arg(ptr).arg(it.value()),
                         line);
            }
        }
    }

    // 4) 无虚继承的菱形继承。
    auto collectAncestors = [&](const QString &cls, auto &&collectAncestorsRef) -> QSet<QString> {
        QSet<QString> out;
        for (const auto &ci : result.classes) {
            if (ci.name != cls) continue;
            for (const auto &b : ci.baseClasses) {
                out.insert(b.baseName);
                out.unite(collectAncestorsRef(b.baseName, collectAncestorsRef));
            }
            break;
        }
        return out;
    };
    for (const auto &ci : result.classes) {
        if (ci.baseClasses.size() < 2) continue;
        QSet<QString> seen;
        QSet<QString> repeated;
        bool hasVirtualBase = false;
        for (const auto &b : ci.baseClasses) {
            if (b.isVirtual) hasVirtualBase = true;
            QSet<QString> branch = collectAncestors(b.baseName, collectAncestors);
            branch.insert(b.baseName);
            for (const QString &a : branch) {
                if (seen.contains(a)) repeated.insert(a);
                seen.insert(a);
            }
        }
        if (!repeated.isEmpty() && !hasVirtualBase) {
            QStringList repeatedList;
            for (const QString &name : repeated) repeatedList << name;
            addIssue(QStringLiteral("diamond_inheritance"), QStringLiteral("medium"),
                     ci.classNameRange.line + 1, -1,
                     QStringLiteral("class:%1").arg(ci.name),
                     QString::fromUtf8("类 %1 出现菱形继承路径，公共祖先 %2 可能被重复嵌入；可考虑 virtual inheritance。")
                        .arg(ci.name, repeatedList.join(QStringLiteral(", "))),
                     QStringLiteral("class %1").arg(ci.name));
        }
    }

    return issues;
}

QString MainWindow::buildMinefieldReport(const ParseResult &result, const QVector<QJsonObject> &issues) const
{
    QString report;
    QTextStream s(&report);
    s << "=== MINEFIELD SIMULATION: CURRENT USER CODE ===\n";
    s << "This report is generated from the current editor contents, not from the built-in preset.\n";
    s << "Classes: " << result.classes.size() << ", Objects: " << result.objects.size()
      << ", Execution steps: " << result.executionTrace.totalSteps() << "\n";
    s << "Detected issues: " << issues.size() << "\n\n";

    if (issues.isEmpty()) {
        s << "No high-confidence minefield was found by local static heuristics. Ask the model to still review subtle C++ lifetime, slicing, virtual dispatch, alignment, and ownership risks.\n";
    } else {
        for (int i = 0; i < issues.size(); ++i) {
            const QJsonObject &is = issues[i];
            s << "Issue " << (i + 1) << "\n";
            s << "  category: " << is.value(QStringLiteral("category")).toString() << "\n";
            s << "  severity: " << is.value(QStringLiteral("severity")).toString() << "\n";
            s << "  line: " << is.value(QStringLiteral("line")).toInt(-1) << "\n";
            s << "  step_index: " << is.value(QStringLiteral("step_index")).toInt(-1) << "\n";
            s << "  selector: " << is.value(QStringLiteral("selector")).toString() << "\n";
            s << "  code: " << is.value(QStringLiteral("code")).toString() << "\n";
            s << "  message: " << is.value(QStringLiteral("message")).toString() << "\n\n";
        }
    }

    // 为最重要的问题提供建议的隐藏 UI 控制块
    s << "Suggested hidden UI block for the most important issue, if appropriate:\n";
    s << "<polysee-ui>{\"actions\":[{\"type\":\"jump_step\",\"step_index\":0},{\"type\":\"highlight\",\"selector\":\"object:...\"}]}</polysee-ui>\n";
    // 由于 MainWindow 现在会将内存选择器镜像回源码，当 selector 映射到对象/类/成员/函数时，highlight 动作也会导航编辑器。
    s << "Because MainWindow now mirrors memory selectors back to source code, a highlight action should also navigate the editor when selector maps to an object/class/member/function.\n";
    return report;
}

void MainWindow::runMinefieldSimulation()
{
    QString code = m_editor->toPlainText().trimmed();
    if (code.isEmpty() || code == QStringLiteral("// Enter C++ code here...")) {
        loadMinefieldChallenge();
        return;
    }

    ParseResult result = m_parser.parse(code);
    m_lastParseResult = result;
    m_editor->setParsedHighlights(result.highlightTokens);
    m_polyView->visualize(result);
    m_memView->visualize(result);

    if (result.executionTrace.isValid())
        m_stepController->loadTrace(result.executionTrace);
    else
        m_stepController->clear();

    QVector<QJsonObject> issues = detectMinefieldIssues(result);
    QString report = buildMinefieldReport(result, issues);

    if (!issues.isEmpty()) {
        const QJsonObject &first = issues.first();
        int stepIndex = first.value(QStringLiteral("step_index")).toInt(-1);
        QString selector = first.value(QStringLiteral("selector")).toString();
        if (stepIndex >= 0 && m_stepController && m_stepController->hasTrace())
            m_stepController->stepTo(stepIndex);
        if (!selector.isEmpty()) {
            m_memView->focusAndPulse(selector);
            focusCodeForSelector(selector);
        } else {
            int line = first.value(QStringLiteral("line")).toInt(-1);
            if (line > 0) m_editor->focusAndPulseLine(line - 1);
        }
    }

    if (m_polySee) {
        m_polySee->showAssistant();
        QString prompt = QString::fromUtf8(
            "对当前编辑器中的实际 C++ 代码进行排雷模拟。请不要加载或引用预设关卡。"
            "请扮演考官：按风险等级列出内存/多态/生命周期雷点，说明学生应该在右侧内存视图观察什么；"
            "如果报告中有 step_index 和 selector，请在回答末尾追加一个隐藏 <polysee-ui> 控制块，先跳到最关键步骤，再高亮对应内存区块。"
            "可覆盖 object slicing、非虚析构、use-after-delete、padding/alignment 误解、菱形继承。"
        );
        m_polySee->askWithContext(prompt, report);
    }

    m_statusLabel->setText(QString::fromUtf8(" 已基于当前代码运行排雷模拟：发现 %1 个候选风险。")
        .arg(issues.size()));
}

QString MainWindow::buildWhatIfCode(const QString &variant) const {
    QString code = m_editor->toPlainText();
    QString v = variant.toLower().trimmed();

    if (v == QStringLiteral("missing_virtual_destructor")) {
        QString changed = code;
        changed.replace(QRegularExpression(QStringLiteral(R"(virtual\s+(~\w+\s*\())")), QStringLiteral("\\1"));
        if (changed != code) return changed;
        v = QStringLiteral("remove_virtual");
    }

    if (v == QStringLiteral("remove_virtual") || v == QStringLiteral("no_virtual")) {
        QString changed = code;
        changed.replace(QRegularExpression(QStringLiteral(R"(\bvirtual\s+)")), QString());
        changed.replace(QRegularExpression(QStringLiteral(R"(\s+override\b)")), QString());
        changed.replace(QRegularExpression(QStringLiteral(R"(\s+final\b)")), QString());
        return changed;
    }

    if (v == QStringLiteral("slicing") || v == QStringLiteral("object_slicing")) {
        QString base, derived, derivedObj;
        for (const auto &ci : m_lastParseResult.classes) {
            if (!ci.baseClasses.isEmpty()) {
                derived = ci.name;
                base = ci.baseClasses.first().baseName;
                break;
            }
        }
        if (!derived.isEmpty()) {
            for (const auto &obj : m_lastParseResult.objects) {
                if (obj.className == derived && obj.allocType == AllocType::Stack) {
                    derivedObj = obj.name;
                    break;
                }
            }
            QString insertLine = QStringLiteral("\n    %1 slicedCopy = %2; // What-If: object slicing\n")
                .arg(base, derivedObj.isEmpty() ? QStringLiteral("%1{}").arg(derived) : derivedObj);
            int retPos = code.lastIndexOf(QRegularExpression(QStringLiteral(R"(\breturn\s+0\s*;)")));
            if (retPos >= 0) {
                QString changed = code;
                changed.insert(retPos, insertLine);
                return changed;
            }
        }
    }

    // 自动：如果存在则优先选择析构函数变更；否则移除 virtual；否则展示切片。
    if (code.contains(QRegularExpression(QStringLiteral(R"(virtual\s+~\w+\s*\()"))))
        return buildWhatIfCode(QStringLiteral("missing_virtual_destructor"));
    if (code.contains(QRegularExpression(QStringLiteral(R"(\bvirtual\b)"))))
        return buildWhatIfCode(QStringLiteral("remove_virtual"));
    return buildWhatIfCode(QStringLiteral("slicing"));
}

void MainWindow::showWhatIfSnapshot(const QString &variant, const QString &title, const QString &note) {
    QString altered = buildWhatIfCode(variant);
    if (altered.trimmed().isEmpty() || altered == m_editor->toPlainText()) {
        m_statusLabel->setText(QString::fromUtf8(" 当前代码暂未生成有效的 What-If 变体。"));
        return;
    }

    CppParser parser;
    ParseResult hypothetical = parser.parse(altered);
    QString bannerTitle = title.isEmpty()
        ? QString::fromUtf8("What-If 平行时空快照：%1").arg(variant.isEmpty() ? QStringLiteral("auto") : variant)
        : title;
    QString bannerNote = note.isEmpty()
        ? QString::fromUtf8("右侧展示临时代码变体的内存结果；左侧原代码未被修改。再次点击「解析与可视化」可回到原始视图。")
        : note;
    m_memView->visualizeWhatIf(hypothetical, bannerTitle, bannerNote);
    m_statusLabel->setText(QString::fromUtf8(" 已生成 What-If 快照（原代码未修改）。"));
}

void MainWindow::loadMinefieldChallenge() {
    QString challenge = R"(#include <iostream>

class Animal {
public:
    virtual void speak() { }
    // 雷 1：析构函数没有 virtual，通过基类指针 delete 会泄漏派生类资源
    ~Animal() { }
    int age;
};

class Dog : public Animal {
public:
    void speak() override { }
    int *buffer = new int[8];
    ~Dog() { delete[] buffer; }
    int barkCount;
};

int main() {
    Dog dog;

    // 雷 2：Object Slicing，只保留 Animal 子对象，Dog::barkCount 与 buffer 语义丢失
    Animal sliced = dog;

    // 雷 3：多态对象经非虚析构基类指针释放
    Animal *pet = new Dog();
    pet->speak();
    delete pet;

    // 雷 4：悬空指针示意，pet 已经被 delete
    pet->speak();

    return 0;
})";
    m_editor->setPlainText(challenge);
    onParseAndVisualize();
    m_polySee->showAssistant();
    m_statusLabel->setText(QString::fromUtf8(" 已加载排雷关卡：请在内存面板中找出 slicing、非虚析构和悬空指针。"));
}



// 解析与可视化
void MainWindow::onParseAndVisualize() {
    QString code = m_editor->toPlainText().trimmed();
    if (code.isEmpty()) {
        QMessageBox::information(this,
            QString::fromUtf8("提示"),
            QString::fromUtf8("请先输入C++代码。"));
        return;
    }

    ParseResult result = m_parser.parse(code);
    m_lastParseResult = result;  // 缓存以供主题重新应用

    m_editor->setParsedHighlights(result.highlightTokens);

    m_polyView->visualize(result);
    m_memView->visualize(result);

    QString status = QString::fromUtf8(" 解析完成: %1个类, %2个对象")
                         .arg(result.classes.size())
                         .arg(result.objects.size());
    if (result.polymorphicDetected)
        status += QString::fromUtf8(" | 检测到多态");
    if (!result.errors.isEmpty())
        status += QString::fromUtf8(" | %1个警告").arg(result.errors.size());

    m_statusLabel->setText(status);

    // 加载执行轨迹
    if (result.executionTrace.isValid()) {
        m_stepController->loadTrace(result.executionTrace);
        m_statusLabel->setText(m_statusLabel->text() +
            QString::fromUtf8(" | 执行步骤: %1").arg(result.executionTrace.totalSteps()));
    } else {
        m_stepController->clear();
        m_prevBtn->setEnabled(false);
        m_nextBtn->setEnabled(false);
        m_timelineSlider->setEnabled(false);
        m_timelineSlider->setMaximum(0);
    }
}



// 步骤控制器槽函数
void MainWindow::onStepChanged(int stepIndex, const ExecutionStep &step) {
    // 在编辑器中高亮当前执行行
    m_editor->setExecutionLine(step.lineNumber);

    // 更新可视化视图
    m_polyView->visualizeStep(step, m_lastParseResult);
    m_memView->visualizeStep(step, m_lastParseResult);

    // 更新滑块但不触发 valueChanged 信号
    m_timelineSlider->blockSignals(true);
    m_timelineSlider->setValue(stepIndex);
    m_timelineSlider->blockSignals(false);

    // 使用当前步骤信息更新时间线标签
    m_timelineLabel->setText(
        QString::fromUtf8("◆ Step %1 / %2  —  %3")
            .arg(stepIndex + 1)
            .arg(m_stepController->totalSteps())
            .arg(step.description));

    // 更新按钮状态
    m_prevBtn->setEnabled(m_stepController->canStepBackward());
    m_nextBtn->setEnabled(m_stepController->canStepForward());

    // 更新状态栏
    m_statusLabel->setText(
        QString::fromUtf8(" 执行步骤 %1: %2")
            .arg(stepIndex + 1)
            .arg(step.description));
}

void MainWindow::onTraceLoaded(int totalSteps) {
    // 阻止信号以防止滑块钳位触发虚假的stepTo
    m_timelineSlider->blockSignals(true);
    m_timelineSlider->setValue(0);
    m_timelineSlider->setMaximum(totalSteps - 1);
    m_timelineSlider->blockSignals(false);
    m_timelineSlider->setEnabled(true);
    m_prevBtn->setEnabled(false);  // 在步骤 0，无法后退
    m_nextBtn->setEnabled(totalSteps > 1);

    m_timelineLabel->setText(
        QString::fromUtf8("◆ Timeline  —  %1 个执行步骤").arg(totalSteps));
}

void MainWindow::onTraceCleared() {
    m_timelineSlider->setEnabled(false);
    m_timelineSlider->setMaximum(0);
    m_timelineSlider->setValue(0);
    m_prevBtn->setEnabled(false);
    m_nextBtn->setEnabled(false);

    m_timelineLabel->setText(QString::fromUtf8("◆ Timeline  —  步进执行"));

    // 清除编辑器高亮
    m_editor->clearExecutionLine();

    // 从上次解析结果恢复默认视图
    if (!m_lastParseResult.classes.isEmpty()) {
        m_polyView->visualize(m_lastParseResult);
        m_memView->visualize(m_lastParseResult);
    }
}

void MainWindow::onPrevStep() {
    m_stepController->stepBackward();
}

void MainWindow::onNextStep() {
    m_stepController->stepForward();
}

void MainWindow::onSliderValueChanged(int value) {
    m_stepController->stepTo(value);
}

void MainWindow::onAutoPlay() {
    if (m_stepController->isAtEnd()) {
        m_playTimer->stop();
    } else {
        m_stepController->stepForward();
    }
}


// 多态模式
void MainWindow::onPolyModeChanged(int id) {
    auto mode = static_cast<PolymorphismView::ViewMode>(id);
    m_polyView->setViewMode(mode);
    switch (mode) {
    case PolymorphismView::InheritanceTree:
        m_statusLabel->setText(QString::fromUtf8(" 显示模式：继承树"));
        break;
    case PolymorphismView::StaticBinding:
        m_statusLabel->setText(QString::fromUtf8(" 显示模式：编译期（静态绑定）"));
        break;
    case PolymorphismView::DynamicBinding:
        m_statusLabel->setText(QString::fromUtf8(" 显示模式：动态绑定（运行期）"));
        break;
    }
}


// 导出
void MainWindow::onExportImage() {
    // 导出当前聚焦视图（或让用户自行决定）
    QString polyPath = QFileDialog::getSaveFileName(this,
        QString::fromUtf8("导出 Polymorphism 图片"),
        "polymorphism.png",
        QString::fromUtf8("PNG 图片 (*.png)"));
    if (!polyPath.isEmpty()) {
        m_polyView->exportToImage(polyPath);
        m_statusLabel->setText(QString::fromUtf8(" Polymorphism 图片已导出: %1").arg(polyPath));
        return;
    }

    QString memPath = QFileDialog::getSaveFileName(this,
        QString::fromUtf8("导出 Memory 图片"),
        "memory.png",
        QString::fromUtf8("PNG 图片 (*.png)"));
    if (!memPath.isEmpty()) {
        m_memView->exportToImage(memPath);
        m_statusLabel->setText(QString::fromUtf8(" Memory 图片已导出: %1").arg(memPath));
    }
}


// 加载示例
void MainWindow::onLoadSample() {
    QString sample = R"(#include <iostream>
#include <vector>
#include <memory>

// Base class with virtual functions and virtual destructor
class Animal {
public:
    virtual void speak() { }
    virtual void move() { }
    void eat() { }
    virtual ~Animal() { }
    int age;
    double weight;
};

// Struct: default public inheritance and access
struct Traits {
    int lifespan;
    bool nocturnal;
};

// Derived class: single inheritance
class Dog : public Animal {
public:
    void speak() override { }
    void move() override { }
    void wagTail() { }
    void eat() { }
    int barkCount;
};

// Derived: with multiple inheritance
class Cat : public Animal, public Traits {
public:
    void speak() override { }
    int jumpHeight;
};

// Pure virtual (abstract) class
class Flyable {
public:
    virtual void fly() = 0;
    virtual ~Flyable() = default;
};

int main() {
    // Stack allocation
    Dog dog;
    Cat cat;

    // Heap allocation + polymorphism
    Animal *pet = new Dog();

    // Polymorphic reference
    Animal &ref = dog;

    // Container-based polymorphism
    std::vector<Animal*> zoo;
    zoo.push_back(new Dog());
    zoo.push_back(new Cat());
    for (auto* animal : zoo) {
        animal->speak();
    }

    // Smart pointer polymorphism
    std::unique_ptr<Animal> p = std::make_unique<Dog>();
    p->move();

    delete pet;

    return 0;
})";

    m_editor->setPlainText(sample);
    m_editor->clearParsedHighlights();
    m_statusLabel->setText(
        QString::fromUtf8(" 已加载示例代码 - 点击「解析与可视化」开始分析"));
}
