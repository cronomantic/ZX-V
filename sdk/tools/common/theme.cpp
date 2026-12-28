/*
 * theme.cpp - El aspecto de los editores de ZX-V para el PC (ver theme.h).
 */
#include "theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyle>
#include <QStyleFactory>

static const ThemeColors LIGHT = { QColor(0x50, 0x50, 0x50), QColor(0xC0, 0xC0, 0xC0), QColor(0xE8, 0xE8, 0xE8),
                                   QColor(0xE0, 0xE0, 0xE0), QColor(0x90, 0x90, 0x90), QColor(0x20, 0x20, 0x20) };
static const ThemeColors DARK = { QColor(0x3A, 0x3D, 0x44), QColor(0x4A, 0x4C, 0x52), QColor(0x5C, 0x5E, 0x65),
                                  QColor(0xD0, 0xD0, 0xD0), QColor(0x6A, 0x6D, 0x75), QColor(0xE4, 0xE4, 0xE4) };

static Theme current = Theme::Light;    /* hasta applyTheme: los colores de siempre */

Theme currentTheme() { return current; }
const ThemeColors &themeColors() { return current == Theme::Dark ? DARK : LIGHT; }
QString themeName(Theme t) { return t == Theme::Light ? QStringLiteral("light") : QStringLiteral("dark"); }
Theme themeFromName(const QString &name) { return name == QLatin1String("light") ? Theme::Light : Theme::Dark; }

static QPalette darkPalette()
{
    const QColor window(0x2B, 0x2D, 0x31), base(0x1E, 0x1F, 0x22), text(0xE4, 0xE4, 0xE4), button(0x3A, 0x3D, 0x44),
        off(0x7C, 0x7F, 0x85), accent(0x3D, 0x6F, 0xB4);
    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, QColor(0x23, 0x24, 0x28));
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, button);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, QColor(0xFF, 0x60, 0x60));
    p.setColor(QPalette::ToolTipBase, button);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, off);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, QColor(0x6A, 0xA5, 0xF0));
    /* Los relieves de Fusion: de más claro a más oscuro. */
    p.setColor(QPalette::Light, QColor(0x4A, 0x4D, 0x55));
    p.setColor(QPalette::Midlight, QColor(0x3F, 0x42, 0x48));
    p.setColor(QPalette::Mid, QColor(0x26, 0x28, 0x2C));
    p.setColor(QPalette::Dark, QColor(0x1B, 0x1C, 0x1F));       /* el fondo de los lienzos (su QScrollArea) */
    p.setColor(QPalette::Shadow, QColor(0x10, 0x10, 0x12));
    for (QPalette::ColorRole r : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText })
        p.setColor(QPalette::Disabled, r, off);
    p.setColor(QPalette::Disabled, QPalette::Highlight, QColor(0x45, 0x48, 0x4F));
    return p;
}

/* Lo que la paleta no alcanza: los botones de la barra (planos, redondeados,
 * con el elegido marcado), las pestañas y el título de los paneles. */
static QString sheet(Theme t)
{
    bool dark = t == Theme::Dark;
    QString hover = dark ? "#3a3d44" : "#dfe3ea", checked = dark ? "#3d6fb4" : "#b9d4f5",
            edge = dark ? "#6aa5f0" : "#5a94dc", title = dark ? "#1e1f22" : "#dcdfe4",
            tab = dark ? "#1e1f22" : "#dcdfe4", page = dark ? "#2b2d31" : "#f0f0f0", off = dark ? "#7c7f85" : "#8a8a8a";
    return QStringLiteral(
               "QToolBar { spacing: 4px; padding: 4px; border: none; }"
               "QToolBar QToolButton { border: 1px solid transparent; border-radius: 5px; padding: 3px; }"
               "QToolBar QToolButton:hover { background: %1; }"
               "QToolBar QToolButton:checked { background: %2; border: 1px solid %3; }"
               "QToolBar QToolButton:disabled { color: %7; }"
               "QDockWidget::title { background: %4; padding: 6px 8px; }"
               "QTabBar::tab { background: %5; padding: 7px 16px; border: none; border-bottom: 2px solid %5; }"
               "QTabBar::tab:selected { background: %6; border-bottom: 2px solid %3; }"
               "QTabBar::tab:hover:!selected { background: %1; }"
               "QTabWidget::pane { border: none; border-top: 1px solid %5; }")
               .arg(hover, checked, edge, title, tab, page, off) +
           /* En oscuro, Fusion dibuja el marco de las casillas más oscuro que
            * el fondo y no se ven: aquí, con su borde, y llenas cuando están
            * marcadas. */
           (dark ? QStringLiteral(
                       "QCheckBox::indicator, QRadioButton::indicator { width: 13px; height: 13px;"
                       " border: 1px solid #8a8d93; background: #1e1f22; }"
                       "QCheckBox::indicator { border-radius: 3px; }"
                       "QRadioButton::indicator { border-radius: 7px; }"
                       "QCheckBox::indicator:checked, QRadioButton::indicator:checked { background: #4d8fe0;"
                       " border: 1px solid #cfe2fb; }"
                       "QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border: 1px solid #50535a; }")
                 : QString());
}

void applyTheme(Theme t)
{
    current = t;
    static bool fusion = false;
    if (!fusion) {                      /* una vez: el mismo estilo en todos los sistemas */
        QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
        fusion = true;
    }
    QApplication::setPalette(t == Theme::Dark ? darkPalette() : QApplication::style()->standardPalette());
    qApp->setStyleSheet(sheet(t));
}
