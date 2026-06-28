#include "polyseeassistant.h"
#include "deepseekclient.h"
#include <QApplication>
#include <QScrollBar>
#include <QDateTime>
#include <QKeyEvent>
#include <QEvent>
#include <QRegularExpression>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonParseError>


// 样式常量
static const char *kDockWidgetQss = R"(
    QDockWidget {
        color: #d4d4d4;
        font-family: "Microsoft YaHei", "Segoe UI", sans-serif;
    }
)";

static const char *kChatDisplayQss = R"(
    QTextBrowser {
        background-color: #1a1a2e;
        color: #e0e0e0;
        border: 1px solid #2a2a4a;
        border-radius: 6px;
        padding: 10px;
        font-size: 13px;
        line-height: 1.5;
        selection-background-color: #3a3a6a;
    }
)";

static const char *kInputEditQss = R"(
    QTextEdit {
        background-color: #12122a;
        color: #e0e0e0;
        border: 1px solid #2a2a4a;
        border-radius: 6px;
        padding: 8px;
        font-size: 13px;
        max-height: 80px;
        selection-background-color: #3a3a6a;
    }
    QTextEdit:focus {
        border-color: #4a6cf7;
    }
)";

static const char *kSendBtnQss = R"(
    QPushButton {
        background-color: #4a6cf7;
        color: #ffffff;
        border: none;
        border-radius: 6px;
        padding: 8px 20px;
        font-size: 13px;
        font-weight: bold;
        min-height: 36px;
    }
    QPushButton:hover {
        background-color: #5b7df8;
    }
    QPushButton:pressed {
        background-color: #3a5ce5;
    }
    QPushButton:disabled {
        background-color: #2a2a4a;
        color: #666688;
    }
)";

static const char *kStatusLabelQss = R"(
    QLabel {
        color: #8888aa;
        font-size: 11px;
        padding: 2px 4px;
    }
)";

static const char *kApiWarningQss = R"(
    QLabel {
        color: #ff8c42;
        background-color: #2a1a0a;
        border: 1px solid #5a3a1a;
        border-radius: 4px;
        padding: 6px 10px;
        font-size: 12px;
    }
)";

static const char *kLoadingLabelQss = R"(
    QLabel {
        color: #4a6cf7;
        font-size: 12px;
        font-style: italic;
        padding: 4px 8px;
    }
)";


// 构造
PolySeeAssistant::PolySeeAssistant(QWidget *parent)
    : QDockWidget(QString::fromUtf8("PolySee AI 助手"), parent)
{
    setObjectName(QStringLiteral("PolySeeAssistant"));
    setAllowedAreas(Qt::RightDockWidgetArea | Qt::BottomDockWidgetArea);
    setFeatures(QDockWidget::DockWidgetClosable |
                QDockWidget::DockWidgetMovable |
                QDockWidget::DockWidgetFloatable);

    // 最小尺寸约束
    setMinimumSize(320, 400);

    m_client = new DeepSeekClient(this);

    // 在setupUI之前加载APIkey，以便警告标签看到正确的状态
    m_apiKeyOk = m_client->loadApiKey();

    setupUI();

    // 连接客户端信号
    connect(m_client, &DeepSeekClient::streamingChunk,
            this, &PolySeeAssistant::onStreamingChunk);
    connect(m_client, &DeepSeekClient::responseFinished,
            this, &PolySeeAssistant::onResponseFinished);
    connect(m_client, &DeepSeekClient::errorOccurred,
            this, &PolySeeAssistant::onErrorOccurred);
    connect(m_client, &DeepSeekClient::loadingChanged,
            this, &PolySeeAssistant::onLoadingChanged);

    // 显示欢迎消息
    appendMessage(QString::fromUtf8("PolySee"),
                  formatWelcomeMessage(),
                  QStringLiteral("#4a6cf7"),
                  true);  // isHtml = true — 不转义 HTML 标签
}

PolySeeAssistant::~PolySeeAssistant() = default;



// 上下文提供者
void PolySeeAssistant::setContextProvider(ContextProvider provider) {
    m_contextProvider = std::move(provider);
}



// API Key
bool PolySeeAssistant::checkApiKey() {
    m_apiKeyOk = m_client->loadApiKey();
    if (m_apiKeyWarning) {
        m_apiKeyWarning->setVisible(!m_apiKeyOk);
    }
    return m_apiKeyOk;
}


// 界面构建
void PolySeeAssistant::setupUI() {
    auto *container = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(container);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(8);

    // API 密钥警告
    m_apiKeyWarning = new QLabel(container);
    m_apiKeyWarning->setWordWrap(true);
    m_apiKeyWarning->setStyleSheet(kApiWarningQss);
    m_apiKeyWarning->setText(QString::fromUtf8(
        "API Key 未配置<br><br>"
        "在 PolyMemoryViz.exe 所在文件夹中创建 <b>config.ini</b> 文件，"
        "输入 API Key，例如：<br>"
        "<code>[DeepSeek]<br>APIKey=sk-xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx</code>"));
    m_apiKeyWarning->setVisible(!m_apiKeyOk);
    mainLayout->addWidget(m_apiKeyWarning);

    // 加载标签
    m_loadingLabel = new QLabel(container);
    m_loadingLabel->setStyleSheet(kLoadingLabelQss);
    m_loadingLabel->setVisible(false);
    mainLayout->addWidget(m_loadingLabel);

    // 聊天显示区
    m_chatDisplay = new QTextBrowser(container);
    m_chatDisplay->setObjectName(QStringLiteral("polySeeChatDisplay"));
    m_chatDisplay->setOpenExternalLinks(true);
    m_chatDisplay->setReadOnly(true);
    m_chatDisplay->setStyleSheet(kChatDisplayQss);
    mainLayout->addWidget(m_chatDisplay, 1);  // 拉伸因子 1

    // 教学快捷操作
    auto *quickRow = new QHBoxLayout();
    quickRow->setSpacing(6);
    m_whatIfBtn = new QPushButton(QString::fromUtf8("What-If 推演"), container);
    m_whatIfBtn->setStyleSheet(kSendBtnQss);
    m_whatIfBtn->setCursor(Qt::PointingHandCursor);
    connect(m_whatIfBtn, &QPushButton::clicked,
            this, &PolySeeAssistant::onWhatIfClicked);
    quickRow->addWidget(m_whatIfBtn);

    m_minefieldBtn = new QPushButton(QString::fromUtf8("排雷模拟"), container);
    m_minefieldBtn->setStyleSheet(kSendBtnQss);
    m_minefieldBtn->setCursor(Qt::PointingHandCursor);
    connect(m_minefieldBtn, &QPushButton::clicked,
            this, &PolySeeAssistant::onMinefieldClicked);
    quickRow->addWidget(m_minefieldBtn);
    mainLayout->addLayout(quickRow);

    // 输入区域
    auto *inputLayout = new QHBoxLayout();
    inputLayout->setSpacing(8);

    m_inputEdit = new QTextEdit(container);
    m_inputEdit->setObjectName(QStringLiteral("polySeeInput"));
    m_inputEdit->setPlaceholderText(
        QString::fromUtf8("输入你的问题，按 Enter 发送..."));
    m_inputEdit->setStyleSheet(kInputEditQss);
    m_inputEdit->setAcceptRichText(false);
    // 安装快捷键：Enter发送，Shift+Enter插入换行
    m_inputEdit->installEventFilter(this);
    inputLayout->addWidget(m_inputEdit, 1);

    m_sendBtn = new QPushButton(QString::fromUtf8("发送"), container);
    m_sendBtn->setStyleSheet(kSendBtnQss);
    m_sendBtn->setCursor(Qt::PointingHandCursor);
    connect(m_sendBtn, &QPushButton::clicked,
            this, &PolySeeAssistant::onSendClicked);
    inputLayout->addWidget(m_sendBtn);

    mainLayout->addLayout(inputLayout);

    // 状态栏
    m_statusLabel = new QLabel(container);
    m_statusLabel->setStyleSheet(kStatusLabelQss);
    m_statusLabel->setText(QString::fromUtf8(
        "API Key: %1  |  Enter 发送  |  Shift+Enter 换行")
        .arg(m_client->apiKeyStatus()));
    mainLayout->addWidget(m_statusLabel);

    container->setStyleSheet(kDockWidgetQss);
    setWidget(container);
}



// 切换可见性
void PolySeeAssistant::showAssistant() {
    show();
    raise();
    m_inputEdit->setFocus();
}

void PolySeeAssistant::hideAssistant() {
    hide();
}

void PolySeeAssistant::toggleAssistant() {
    if (isVisible())
        hideAssistant();
    else
        showAssistant();
}



// 事件过滤器
bool PolySeeAssistant::eventFilter(QObject *obj, QEvent *event) {
    if (obj == m_inputEdit && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
            if (keyEvent->modifiers() & Qt::ShiftModifier) {
                // Shift+Enter不发送
                return false;
            } else {
                // 单独Enter发送消息
                onSendClicked();
                return true;  // 事件已处理
            }
        }
    }
    return QDockWidget::eventFilter(obj, event);
}


// 发送
void PolySeeAssistant::onSendClicked() {
    if (m_waitingForResponse)
        return;

    QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty())
        return;

    m_inputEdit->clear();
    sendUserMessage(text);
}

void PolySeeAssistant::askWithContext(const QString &question, const QString &extraContext) {
    showAssistant();
    sendUserMessage(question, extraContext);
}

void PolySeeAssistant::sendUserMessage(const QString &text, const QString &extraContext) {
    if (m_waitingForResponse || text.trimmed().isEmpty())
        return;

    // 重新检查 APIkey
    if (!m_apiKeyOk) {
        m_apiKeyOk = m_client->loadApiKey();
        if (m_apiKeyWarning)
            m_apiKeyWarning->setVisible(!m_apiKeyOk);
        if (!m_apiKeyOk) {
            appendMessage(QString::fromUtf8("系统"),
                          QString::fromUtf8("❌ 无法发送：API Key 未配置。"),
                          QStringLiteral("#ff4444"));
            return;
        }
    }

    appendMessage(QString::fromUtf8("你"), text, QStringLiteral("#4ecdc4"));

    QString ctx;
    if (m_contextProvider)
        ctx = m_contextProvider();
    if (!extraContext.trimmed().isEmpty()) {
        ctx += QStringLiteral("\n\n=== VISUAL ELEMENT QUERY CONTEXT ===\n");
        ctx += extraContext;
    }

    m_streamingBuffer.clear();
    m_waitingForResponse = true;
    m_client->sendMessage(text, ctx);
}

void PolySeeAssistant::onWhatIfClicked() {
    emit whatIfRequested(QStringLiteral("auto"));
    askWithContext(
        QString::fromUtf8("基于当前代码，提出一个最值得展示的 What-If 推演，并说明右侧平行快照应关注哪些内存变化。"),
        QString::fromUtf8("用户点击了【What-If 推演】。如果适合，请在回答末尾附加 <polysee-ui>{\"actions\":[{\"type\":\"what_if\",\"variant\":\"auto\"}]}</polysee-ui>。"));
}

void PolySeeAssistant::onMinefieldClicked() {
    emit minefieldRequested();
}



// 流式响应槽函数
void PolySeeAssistant::onStreamingChunk(const QString &chunk) {
    // 缓冲流数据而不是直接插入原始分块
    // 命令块会在最终消息渲染前被移除
    m_streamingBuffer += chunk;
}

void PolySeeAssistant::onResponseFinished(const QString &fullResponse) {
    QString response = fullResponse.isEmpty() ? m_streamingBuffer : fullResponse;
    parseAndEmitUiCommands(response);
    QString visible = stripUiCommandBlocks(response).trimmed();
    if (visible.isEmpty()) {
        visible = QString::fromUtf8("已执行可视化联动指令。");
    }
    appendMessage(QString::fromUtf8("PolySee"), visible, QStringLiteral("#4a6cf7"));
    m_streamingBuffer.clear();
    m_waitingForResponse = false;
}

void PolySeeAssistant::onErrorOccurred(const QString &errorMessage) {
    m_waitingForResponse = false;
    m_streamingBuffer.clear();

    appendMessage(QString::fromUtf8("系统"),
                  QString::fromUtf8("❌ %1").arg(errorMessage),
                  QStringLiteral("#ff6b6b"));
}

void PolySeeAssistant::onLoadingChanged(bool loading) {
    if (m_loadingLabel) {
        if (loading) {
            m_loadingLabel->setText(
                QString::fromUtf8("⏳ PolySee 正在思考..."));
        }
        m_loadingLabel->setVisible(loading);
    }
    if (m_sendBtn) {
        m_sendBtn->setEnabled(!loading);
        m_sendBtn->setText(loading
            ? QString::fromUtf8("思考中...")
            : QString::fromUtf8("发送"));
    }
    if (m_whatIfBtn) m_whatIfBtn->setEnabled(!loading);
    if (m_minefieldBtn) m_minefieldBtn->setEnabled(!loading);
}



// 辅助函数
void PolySeeAssistant::appendMessage(const QString &sender,
                                      const QString &message,
                                      const QString &color,
                                      bool isHtml) {
    QString timestamp = QDateTime::currentDateTime()
                            .toString(QStringLiteral("hh:mm:ss"));

    // 当isHtml为 true 时，消息已包含 HTML 格式
    QString formattedMessage;
    if (isHtml) {
        // 已经是html — 直接插入，仅转换裸换行符
        formattedMessage = QString(message).replace(
            QStringLiteral("\n"), QStringLiteral("<br>"));
    } else {
        // 纯文本 — 转义html实体并将换行符转换为 <br>
        formattedMessage = message.toHtmlEscaped().replace(
            QStringLiteral("\n"), QStringLiteral("<br>"));
    }

    QString html = QStringLiteral(
        "<p style='margin:12px 0 2px 0;'>"
        "<span style='color:%1;font-weight:bold;'>%2</span>"
        "<span style='color:#666688;font-size:11px;margin-left:8px;'>%3</span>"
        "</p>"
        "<div style='margin:0 0 12px 12px;padding-left:8px;"
        "border-left:2px solid %1;color:#e0e0e0;'>"
        "%4</div>")
        .arg(color)
        .arg(sender.toHtmlEscaped())
        .arg(timestamp)
        .arg(formattedMessage);

    m_chatDisplay->insertHtml(html);

    // 自动滚动
    QScrollBar *sb = m_chatDisplay->verticalScrollBar();
    if (sb)
        sb->setValue(sb->maximum());
}


QString PolySeeAssistant::stripUiCommandBlocks(const QString &message) const {
    QString cleaned = message;
    cleaned.remove(QRegularExpression(
        QStringLiteral(R"(<polysee-ui>\s*[\s\S]*?\s*</polysee-ui>)"),
        QRegularExpression::CaseInsensitiveOption));
    cleaned.remove(QRegularExpression(
        QStringLiteral(R"(```polysee-ui\s*[\s\S]*?\s*```)") ,
        QRegularExpression::CaseInsensitiveOption));
    return cleaned;
}

void PolySeeAssistant::parseAndEmitUiCommands(const QString &message) {
    QVector<QString> jsonBlocks;

    QRegularExpression tagRe(
        QStringLiteral(R"(<polysee-ui>\s*([\s\S]*?)\s*</polysee-ui>)"),
        QRegularExpression::CaseInsensitiveOption);
    auto it = tagRe.globalMatch(message);
    while (it.hasNext())
        jsonBlocks.append(it.next().captured(1).trimmed());

    QRegularExpression fenceRe(
        QStringLiteral(R"(```polysee-ui\s*([\s\S]*?)\s*```)") ,
        QRegularExpression::CaseInsensitiveOption);
    auto fit = fenceRe.globalMatch(message);
    while (fit.hasNext())
        jsonBlocks.append(fit.next().captured(1).trimmed());

    for (const QString &block : jsonBlocks) {
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(block.toUtf8(), &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject())
            continue;
        emit uiCommandReceived(doc.object());
    }
}

QString PolySeeAssistant::formatWelcomeMessage() const {
    return QString::fromUtf8(
        "欢迎使用 <b>PolySee</b> — PolyMemoryViz 专属 AI 助手。<br><br>"
        "我可以帮助你理解：<br>"
        "• C++ 多态与虚函数分派机制<br>"
        "• 对象内存布局与虚表结构<br>"
        "• 指针/引用类型与静态/动态绑定<br>"
        "• 继承体系中的对象构造<br>"
        "• AI 控制右侧视图高亮、跳转时间线、生成 What-If 快照<br><br>"
        "你也可以右键内存块，选择 <b>呼叫 PolySee 解释此区块</b>。<br>"
        "<i>发送消息时，我会自动读取左侧编辑器中的代码和右侧面板中的运行时状态，"
        "结合这些信息为你提供精准解答。</i>");
}
