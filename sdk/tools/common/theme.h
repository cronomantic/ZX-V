/*
 * theme.h - El aspecto de las herramientas de ZX-V para el PC con ventana,
 * zxv-gfx (D269), zxv-tracker (D270) y zxv-link-gui (D272): un tema oscuro
 * (el de salida) y uno claro, con el
 * estilo Fusion de Qt, que es el mismo en todos los sistemas. El tema es de
 * toda la aplicación: la paleta de los controles, una hoja de estilo corta
 * para la barra, las pestañas y los títulos de los paneles, y los colores
 * que un editor pinta por su cuenta (el fondo de los lienzos, los cuadros de
 * lo transparente y el trazo de los iconos).
 *
 * Sin llamar a applyTheme (las pruebas de los lienzos), los colores propios
 * son los del tema claro, que son los de siempre.
 *
 * MIT, como el resto del SDK.
 */
#ifndef ZXV_TOOLS_THEME_H
#define ZXV_TOOLS_THEME_H

#include <QColor>
#include <QString>

enum class Theme { Dark, Light };

/* Los colores que un editor pinta por su cuenta. */
struct ThemeColors {
    QColor back;                /* alrededor de la imagen, en los lienzos y en la vista previa */
    QColor checkA, checkB;      /* los cuadros de lo transparente */
    QColor emptyText;           /* lo que dice un lienzo vacío */
    QColor emptyFrame;          /* el marco de un hueco sin objeto, en las listas */
    QColor icon;                /* el trazo de los iconos */
};

Theme currentTheme();
const ThemeColors &themeColors();
/* A toda la aplicación: el estilo, la paleta y la hoja de estilo. */
void applyTheme(Theme t);
/* Para los ajustes: "dark" o "light" (lo que no se conoce, el oscuro). */
QString themeName(Theme t);
Theme themeFromName(const QString &name);

#endif // ZXV_TOOLS_THEME_H
