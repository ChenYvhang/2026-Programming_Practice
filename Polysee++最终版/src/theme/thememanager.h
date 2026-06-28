#pragma once
#include <QObject>
#include <QString>
#include <QColor>

class ThemeManager : public QObject {
    Q_OBJECT
public:
    enum Theme { Dark, Light };

    explicit ThemeManager(QObject *parent = nullptr);

    Theme currentTheme() const { return m_theme; }

    void setTheme(Theme theme);
    void toggle();

    // 每个控件类别的QSS样式表
    QString globalStyleSheet()   const;
    QString editorStyleSheet()   const;
    QString toolbarStyleSheet()  const;
    QString consoleStyleSheet()  const;
    QString vizHeaderStyle()     const;

    // 调色板访问器
    QColor baseBackground()  const;
    QColor panelBackground() const;
    QColor accentColor()     const;
    QColor textPrimary()     const;
    QColor textSecondary()   const;
    QColor borderColor()     const;
    QColor surfaceColor()    const;
    QColor selectionColor()  const;
    QColor toolbarBg()       const;

signals:
    void themeChanged(ThemeManager::Theme theme);

private:
    Theme m_theme = Dark;
};
