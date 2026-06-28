#include "theme/thememanager.h"


// 深色调色板
static const QColor DARK_BG           = QColor(0x1A, 0x1A, 0x1A);
static const QColor DARK_PANEL        = QColor(0x24, 0x24, 0x24);
static const QColor DARK_ACCENT       = QColor(0xD9, 0x5A, 0x38);
static const QColor DARK_TEXT         = QColor(0xE0, 0xE0, 0xE0);
static const QColor DARK_TEXT_SEC     = QColor(0x90, 0x90, 0x90);
static const QColor DARK_BORDER       = QColor(0x3A, 0x3A, 0x3A);
static const QColor DARK_SURFACE      = QColor(0x2A, 0x2A, 0x2A);
static const QColor DARK_SELECTION    = QColor(0x3D, 0x26, 0x1D);
static const QColor DARK_TOOLBAR      = QColor(0x20, 0x20, 0x20);


// 浅色调色板
static const QColor LIGHT_BG          = QColor(0xF8, 0xF6, 0xF1);
static const QColor LIGHT_PANEL       = QColor(0xFF, 0xFF, 0xFF);
static const QColor LIGHT_ACCENT      = QColor(0xD9, 0x5A, 0x38);
static const QColor LIGHT_TEXT        = QColor(0x2C, 0x2C, 0x2C);
static const QColor LIGHT_TEXT_SEC    = QColor(0x78, 0x78, 0x78);
static const QColor LIGHT_BORDER      = QColor(0xC8, 0xC0, 0xB4);
static const QColor LIGHT_SURFACE     = QColor(0xEA, 0xE8, 0xE3);
static const QColor LIGHT_SELECTION   = QColor(0xD0, 0xD0, 0xD0);
static const QColor LIGHT_TOOLBAR     = QColor(0xEE, 0xEB, 0xE5);



ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent), m_theme(Dark) {}

void ThemeManager::setTheme(Theme theme) {
    if (m_theme != theme) {
        m_theme = theme;
        emit themeChanged(m_theme);
    }
}

void ThemeManager::toggle() {
    setTheme(m_theme == Dark ? Light : Dark);
}


// 颜色访问器
QColor ThemeManager::baseBackground() const {
    return m_theme == Dark ? DARK_BG : LIGHT_BG;
}
QColor ThemeManager::panelBackground() const {
    return m_theme == Dark ? DARK_PANEL : LIGHT_PANEL;
}
QColor ThemeManager::accentColor() const {
    return m_theme == Dark ? DARK_ACCENT : LIGHT_ACCENT;  // 相同
}
QColor ThemeManager::textPrimary() const {
    return m_theme == Dark ? DARK_TEXT : LIGHT_TEXT;
}
QColor ThemeManager::textSecondary() const {
    return m_theme == Dark ? DARK_TEXT_SEC : LIGHT_TEXT_SEC;
}
QColor ThemeManager::borderColor() const {
    return m_theme == Dark ? DARK_BORDER : LIGHT_BORDER;
}
QColor ThemeManager::surfaceColor() const {
    return m_theme == Dark ? DARK_SURFACE : LIGHT_SURFACE;
}
QColor ThemeManager::selectionColor() const {
    return m_theme == Dark ? DARK_SELECTION : LIGHT_SELECTION;
}
QColor ThemeManager::toolbarBg() const {
    return m_theme == Dark ? DARK_TOOLBAR : LIGHT_TOOLBAR;
}


// QSS生成器
QString ThemeManager::globalStyleSheet() const {
    QString bg        = baseBackground().name();
    QString panel     = panelBackground().name();
    QString accent    = accentColor().name();
    QString text      = textPrimary().name();
    QString textSec   = textSecondary().name();
    QString border    = borderColor().name();
    QString surface   = surfaceColor().name();
    QString sel       = selectionColor().name();
    QString tbarBg    = toolbarBg().name();

    // 计算派生悬停/按下色调
    const bool dark = (m_theme == Dark);
    QColor hoverBg  = dark ? QColor(0x30, 0x30, 0x30) : QColor(0xDD, 0xD8, 0xCE);
    QColor pressBg  = dark ? QColor(0x38, 0x38, 0x38) : QColor(0xCE, 0xC8, 0xBC);
    QColor tbHover  = dark ? QColor(0x2E, 0x2E, 0x2E) : QColor(0xDD, 0xD6, 0xC8);
    QColor tbPress  = dark ? QColor(0x35, 0x35, 0x35) : QColor(0xCC, 0xC4, 0xB4);

    return QStringLiteral(
        "QMainWindow { background-color: %1; }"
        "QMenuBar { background-color: %2; color: %3; border-bottom: 1px solid %4; }"
        "QMenuBar::item:selected { background-color: %5; }"
        "QMenu { background-color: %2; color: %3; border: 1px solid %4; }"
        "QMenu::item:selected { background-color: %5; }"
        "QToolBar { background: %6; border: none; border-bottom: 1px solid %4;"
        "  spacing: 8px; padding: 4px 8px; }"
        "QToolBar QToolButton { color: %3; padding: 6px 16px;"
        "  border: 1px solid %4; border-radius: 3px;"
        "  background: %7; font-size: 12px; }"
        "QToolBar QToolButton:hover { background: %8; border-color: %9; }"
        "QToolBar QToolButton:pressed { background: %10; }"
        "QStatusBar { background: %6; color: %3; border-top: 1px solid %4; }"
        "QDockWidget { background-color: %1; titlebar-close-icon: none; }"
        "QSplitter::handle { background-color: %4; }"
        "QSplitter::handle:horizontal { width: 3px; }"
        "QSplitter::handle:vertical { height: 3px; }"
        "QScrollBar:horizontal { background: %1; height: 10px; }"
        "QScrollBar::handle:horizontal { background: %4; min-width: 30px; border-radius: 3px; }"
        "QScrollBar:vertical { background: %1; width: 10px; }"
        "QScrollBar::handle:vertical { background: %4; min-height: 30px; border-radius: 3px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }"
    )
    .arg(bg)
    .arg(panel)
    .arg(text)
    .arg(border)
    .arg(sel)
    .arg(tbarBg)
    .arg(surface)
    .arg(hoverBg.name())
    .arg(dark ? QColor(0x55,0x55,0x55).name() : QColor(0xA0,0x98,0x88).name())
    .arg(pressBg.name());
}

QString ThemeManager::editorStyleSheet() const {
    QString bg      = (m_theme == Dark) ? QStringLiteral("#1E1E1E") : QStringLiteral("#FFFFFF");
    QString text    = textPrimary().name();
    QString selBg   = selectionColor().name();
    QString border  = borderColor().name();

    return QStringLiteral(
        "QPlainTextEdit { background-color: %1; color: %2;"
        "  selection-background-color: %3; selection-color: %2;"
        "  border: 1px solid %4;"
        "  font-family: 'Consolas', 'Courier New', monospace; }"
    )
    .arg(bg)
    .arg(text)
    .arg(selBg)
    .arg(border);
}

QString ThemeManager::toolbarStyleSheet() const {
    QString accent    = accentColor().name();
    QString text      = textPrimary().name();
    QString border    = borderColor().name();
    QString surface   = surfaceColor().name();
    QString tbarBg    = toolbarBg().name();

    const bool dark = (m_theme == Dark);
    QColor hoverBg  = dark ? QColor(0x35, 0x35, 0x35) : QColor(0xDD, 0xD8, 0xCE);
    QColor checkBg  = dark ? QColor(0x4D, 0x2A, 0x1A) : QColor(0xDD, 0xC8, 0xB4);

    return QStringLiteral(
        "QPushButton { color: %1; padding: 5px 14px;"
        "  border: 1px solid %2; border-radius: 3px;"
        "  background: %3; font-size: 12px; }"
        "QPushButton:hover { background: %4; border-color: %5; }"
        "QPushButton:checked { background: %6; color: %7;"
        "  font-weight: bold; border-color: %5; }"
    )
    .arg(text)
    .arg(border)
    .arg(surface)
    .arg(hoverBg.name())
    .arg(accent)
    .arg(checkBg.name())
    .arg(text);
}

QString ThemeManager::consoleStyleSheet() const {
    QString bg      = panelBackground().name();
    QString text    = textPrimary().name();
    QString textSec = textSecondary().name();
    QString border  = borderColor().name();
    QString accent  = accentColor().name();
    QString surface = surfaceColor().name();

    return QStringLiteral(
        "QWidget#consolePanel { background-color: %1; border-top: 1px solid %2; }"
        "QWidget#consolePanel QLabel { color: %3; font-size: 11px; }"
        "QWidget#consolePanel QLabel#sectionTitle { color: %4; font-weight: bold; font-size: 10px; }"
        "QWidget#consolePanel QPushButton { color: %3; padding: 5px 14px;"
        "  border: 1px solid %2; border-radius: 3px; background: %5; font-size: 11px; }"
        "QWidget#consolePanel QPushButton:hover { border-color: %4; }"
        "QSlider::groove:horizontal { background: %2; height: 4px; border-radius: 2px; }"
        "QSlider::handle:horizontal { background: %4; width: 14px; height: 14px;"
        "  margin: -5px 0; border-radius: 7px; }"
    )
    .arg(bg)
    .arg(border)
    .arg(text)
    .arg(accent)
    .arg(surface);
}

QString ThemeManager::vizHeaderStyle() const {
    QString accent  = accentColor().name();
    QString text    = textPrimary().name();
    QString bg      = panelBackground().name();
    QString border  = borderColor().name();

    return QStringLiteral(
        "QLabel#vizHeader { background-color: %1; color: %2;"
        "  font-size: 11px; font-weight: bold; padding: 4px 10px;"
        "  border-bottom: 2px solid %3; }"
    )
    .arg(bg)
    .arg(text)
    .arg(accent);
}
