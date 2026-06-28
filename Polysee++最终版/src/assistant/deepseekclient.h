#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QByteArray>

class DeepSeekClient : public QObject {
    Q_OBJECT
public:
    explicit DeepSeekClient(QObject *parent = nullptr);
    ~DeepSeekClient() override;

    // API key
    bool loadApiKey(); // 密钥加载成功时返回true
    QString apiKeyStatus() const;
    bool hasApiKey() const { return !m_apiKey.isEmpty(); }

    // 消息发送
    void sendMessage(const QString &userMessage,
                     const QString &systemContext);
    void abort();                         // 取消正在进行的请求

    // 访问器
    bool isLoading() const { return m_loading; }

signals:
    // 流式传输中每收到一个内容块时发射
    void streamingChunk(const QString &chunk);

    // 收到完整响应后一次性发射
    void responseFinished(const QString &fullResponse);

    // 发生任何错误时发射
    void errorOccurred(const QString &errorMessage);

    // 加载状态变化时发射
    void loadingChanged(bool loading);

private slots:
    void onReadyRead();
    void onReplyFinished();
    void onNetworkError(QNetworkReply::NetworkError code);

private:
    void setLoading(bool loading);
    void processSSELine(const QByteArray &line);

    QNetworkAccessManager *m_networkManager = nullptr;
    QNetworkReply          *m_activeReply   = nullptr;

    QString    m_apiKey;
    QByteArray m_sseBuffer; // 累积不完整的 SSE 帧
    QString    m_accumulatedResponse;  // 流式传输的完整响应文本
    bool       m_loading = false;

    static const QString API_URL;
    static const QString SYSTEM_PROMPT;
};
