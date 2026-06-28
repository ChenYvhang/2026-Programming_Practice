#include "deepseekclient.h"
#include <QSettings>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QNetworkRequest>
#include <QUrl>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>


// 常量
const QString DeepSeekClient::API_URL =
    QStringLiteral("https://api.deepseek.com/chat/completions");

const QString DeepSeekClient::SYSTEM_PROMPT =
    QStringLiteral(
        "你是 PolyMemoryViz 的专属底层 C++ 助手 PolySee。"
        "你将收到用户的代码、当前执行步骤、内存快照、虚表状态和可视化元素上下文。"
        "请结合这些动态状态，简明扼要地解答用户关于多态、指针或内存布局的问题。"
        "回答时请使用中文，代码术语保留英文。"
        "当答案适合联动 UI 时，可在回答末尾附加一个隐藏控制块："
        "<polysee-ui>{\"actions\":[...]}</polysee-ui>。"
        "支持动作：highlight(selector/view)，jump_step(step 或 step_index)，switch_mode(mode)，what_if(variant/title/note)。highlight 会尽量同时定位内存视图和对应源码。"
        "selector 应尽量使用上下文中的形式，例如 object:dog vptr、object:pet padding、vtable:Dog entry:0。"
        "控制块必须是严格 JSON，且不要在普通正文中解释该控制块。"
    );



// 构造 / 析构
DeepSeekClient::DeepSeekClient(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
}

DeepSeekClient::~DeepSeekClient() {
    abort();
}


// API key管理
bool DeepSeekClient::loadApiKey() {
    // 在应用程序目录中查找 config.ini
    QString configPath = QDir(QCoreApplication::applicationDirPath())
                         .filePath(QStringLiteral("config.ini"));

    if (!QFileInfo::exists(configPath)) {
        m_apiKey.clear();
        return false;
    }

    QSettings settings(configPath, QSettings::IniFormat);
    settings.beginGroup(QStringLiteral("DeepSeek"));
    m_apiKey = settings.value(QStringLiteral("APIKey")).toString().trimmed();
    settings.endGroup();

    return !m_apiKey.isEmpty();
}

QString DeepSeekClient::apiKeyStatus() const {
    if (m_apiKey.isEmpty())
        return QString::fromUtf8("未配置");
    // 为保护隐私，仅显示前 4 位和后 4 位字符
    if (m_apiKey.length() <= 8)
        return QString::fromUtf8("已加载 (***)");
    return QString::fromUtf8("已加载 (%1...%2)")
        .arg(m_apiKey.left(4))
        .arg(m_apiKey.right(4));
}



// 发送消息
void DeepSeekClient::sendMessage(const QString &userMessage,
                                  const QString &systemContext) {
    if (m_apiKey.isEmpty()) {
        emit errorOccurred(QString::fromUtf8(
            "API Key 未配置。请在程序目录下创建 config.ini 文件，"
            "包含 [DeepSeek] 节和 APIKey=你的密钥。"));
        return;
    }

    // 取消任何正在进行的请求
    abort();

    // 重置状态
    m_accumulatedResponse.clear();
    m_sseBuffer.clear();

    // 构建请求体
    QJsonArray messages;

    // 系统消息
    {
        QJsonObject sysMsg;
        sysMsg[QStringLiteral("role")]    = QStringLiteral("system");
        sysMsg[QStringLiteral("content")] = SYSTEM_PROMPT;
        messages.append(sysMsg);
    }

    // 上下文消息
    if (!systemContext.isEmpty()) {
        QJsonObject ctxMsg;
        ctxMsg[QStringLiteral("role")]    = QStringLiteral("user");
        ctxMsg[QStringLiteral("content")] = QStringLiteral(
            "【系统上下文 — 当前编辑器和运行时状态】\n\n") + systemContext;
        messages.append(ctxMsg);
    }

    // 用户消息
    {
        QJsonObject userMsg;
        userMsg[QStringLiteral("role")]    = QStringLiteral("user");
        userMsg[QStringLiteral("content")] = userMessage;
        messages.append(userMsg);
    }

    QJsonObject body;
    body[QStringLiteral("model")]       = QStringLiteral("deepseek-chat");
    body[QStringLiteral("messages")]    = messages;
    body[QStringLiteral("stream")]      = true;
    body[QStringLiteral("temperature")] = 0.3;
    body[QStringLiteral("max_tokens")]  = 4096;

    QJsonDocument doc(body);

    // 构建请求
    QNetworkRequest request{QUrl(API_URL)};
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/json"));
    request.setRawHeader("Authorization",
                         ("Bearer " + m_apiKey).toUtf8());
    request.setRawHeader("Accept", "text/event-stream");
    // 禁用缓冲，以便在数据到达时即时获取分块
    request.setAttribute(QNetworkRequest::HttpPipeliningAllowedAttribute, false);

    // 发送
    m_activeReply = m_networkManager->post(request, doc.toJson(QJsonDocument::Compact));

    connect(m_activeReply, &QNetworkReply::readyRead,
            this, &DeepSeekClient::onReadyRead);
    connect(m_activeReply, &QNetworkReply::finished,
            this, &DeepSeekClient::onReplyFinished);
    connect(m_activeReply, &QNetworkReply::errorOccurred,
            this, &DeepSeekClient::onNetworkError);

    setLoading(true);
}

void DeepSeekClient::abort() {
    if (m_activeReply) {
        m_activeReply->abort();
        m_activeReply->deleteLater();
        m_activeReply = nullptr;
    }
    m_sseBuffer.clear();
    setLoading(false);
}


// SSE 解析
void DeepSeekClient::onReadyRead() {
    if (!m_activeReply)
        return;

    m_sseBuffer.append(m_activeReply->readAll());

    // 处理完整的 SSE 帧，以双换行符分隔。
    while (true) {
        int idx = m_sseBuffer.indexOf("\n\n");
        if (idx < 0)
            break;

        QByteArray frame = m_sseBuffer.left(idx).trimmed();
        m_sseBuffer.remove(0, idx + 2);

        if (frame.isEmpty())
            continue;

        // 只关心以 "data:" 为前缀的行，每个帧可能包含多个
        const QList<QByteArray> lines = frame.split('\n');
        for (const QByteArray &line : lines) {
            QByteArray trimmed = line.trimmed();
            if (trimmed.startsWith("data:")) {
                processSSELine(trimmed.mid(5).trimmed());
            }
        }
    }
}

void DeepSeekClient::processSSELine(const QByteArray &line) {
    // "[DONE]" 表示流结束
    if (line == "[DONE]")
        return;

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError)
        return;  // 静默跳过格式错误的 JSON

    QJsonObject root = doc.object();
    QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
    if (choices.isEmpty())
        return;

    QJsonObject choice = choices.first().toObject();
    QJsonObject delta  = choice.value(QStringLiteral("delta")).toObject();

    // 检查结束原因
    if (choice.contains(QStringLiteral("finish_reason"))) {
        QString reason = choice.value(QStringLiteral("finish_reason")).toString();
        if (!reason.isEmpty() && reason != QStringLiteral("stop")) {
            // 非 stop 的结束原因 — 可能表示 token 限制或内容过滤
        }
    }

    QString content = delta.value(QStringLiteral("content")).toString();
    if (!content.isEmpty()) {
        m_accumulatedResponse += content;
        emit streamingChunk(content);
    }
}


// 回复完成
void DeepSeekClient::onReplyFinished() {
    if (!m_activeReply)
        return;

    // 消费缓冲区中剩余的字节
    onReadyRead();

    int httpStatus = m_activeReply->attribute(
        QNetworkRequest::HttpStatusCodeAttribute).toInt();

    m_activeReply->deleteLater();
    m_activeReply = nullptr;

    setLoading(false);

    if (httpStatus == 0) {
        // 请求被中止或发生网络错误
        return;
    }

    if (httpStatus >= 400) {
        emit errorOccurred(QString::fromUtf8(
            "API 返回错误 (HTTP %1)。请检查 API Key 是否有效。")
            .arg(httpStatus));
        return;
    }

    // 成功 — 发射最终响应文本
    emit responseFinished(m_accumulatedResponse);
}


// 网络错误
void DeepSeekClient::onNetworkError(QNetworkReply::NetworkError code) {
    Q_UNUSED(code);
    if (!m_activeReply)
        return;

    QString errorStr = m_activeReply->errorString();
    m_activeReply->deleteLater();
    m_activeReply = nullptr;

    setLoading(false);

    if (errorStr.isEmpty())
        errorStr = QString::fromUtf8("未知网络错误");
    emit errorOccurred(QString::fromUtf8("网络请求失败: %1").arg(errorStr));
}


// 辅助函数
void DeepSeekClient::setLoading(bool loading) {
    if (m_loading != loading) {
        m_loading = loading;
        emit loadingChanged(m_loading);
    }
}
