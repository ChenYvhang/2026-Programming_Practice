#pragma once
#include <QDockWidget>
#include <QTextBrowser>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QJsonObject>
#include <functional>

class DeepSeekClient;

class PolySeeAssistant : public QDockWidget {
    Q_OBJECT
public:
    // 返回当前系统上下文字符串的可调用对象
    // 由 MainWindow 在构造后设置
    using ContextProvider = std::function<QString()>;

    explicit PolySeeAssistant(QWidget *parent = nullptr);
    ~PolySeeAssistant() override;

    void setContextProvider(ContextProvider provider);

    // 检查 API key
    bool checkApiKey();

    // 从可视化元素反向查询。
    void askWithContext(const QString &question, const QString &extraContext);

signals:
    void uiCommandReceived(const QJsonObject &command);
    void whatIfRequested(const QString &variant);
    void minefieldRequested();

public slots:
    void showAssistant();
    void hideAssistant();
    void toggleAssistant();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onSendClicked();
    void onStreamingChunk(const QString &chunk);
    void onResponseFinished(const QString &fullResponse);
    void onErrorOccurred(const QString &errorMessage);
    void onLoadingChanged(bool loading);
    void onWhatIfClicked();
    void onMinefieldClicked();

private:
    void setupUI();
    void appendMessage(const QString &sender,
                       const QString &message,
                       const QString &color,
                       bool isHtml = false);
    void sendUserMessage(const QString &text, const QString &extraContext = QString());
    QString stripUiCommandBlocks(const QString &message) const;
    void parseAndEmitUiCommands(const QString &message);
    QString formatWelcomeMessage() const;

    DeepSeekClient    *m_client = nullptr;
    ContextProvider    m_contextProvider;

    // UI
    QTextBrowser *m_chatDisplay  = nullptr;
    QTextEdit    *m_inputEdit    = nullptr;
    QPushButton  *m_sendBtn      = nullptr;
    QPushButton  *m_whatIfBtn    = nullptr;
    QPushButton  *m_minefieldBtn = nullptr;
    QLabel       *m_statusLabel  = nullptr;
    QLabel       *m_apiKeyWarning = nullptr;
    QLabel       *m_loadingLabel = nullptr;

    // 状态
    QString m_streamingBuffer;
    bool m_waitingForResponse = false;
    bool m_apiKeyOk           = false;
};
