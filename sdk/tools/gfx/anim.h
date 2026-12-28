/*
 * anim.h - La tira de la animación de zxv-gfx (D265), debajo del lienzo de
 * los sprites: los fotogramas de la animación del sprite elegido, ir al
 * anterior y al siguiente, verla en marcha en el lienzo, el papel cebolla y
 * duplicar un fotograma. Las animaciones son del editor (editor.h).
 */
#ifndef ZXV_GFX_ANIM_H
#define ZXV_GFX_ANIM_H

#include <QWidget>

#include "editor.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTimer;
class QToolButton;

class AnimStrip : public QWidget
{
    Q_OBJECT

public:
    explicit AnimStrip(Editor *ed, QWidget *parent = nullptr);

    /* Lo que hacen también los menús. */
    bool playing() const;
    void setPlaying(bool on);
    /* Duplica el fotograma elegido en el siguiente; si está ocupado,
     * pregunta antes de abrir hueco (los sprites de detrás cambian de
     * número). Dice por qué no, si no puede. */
    void duplicate();
    void retheme();                     /* los iconos y las miniaturas, con los colores del tema (D269) */

signals:
    void message(const QString &text);

private:
    void rebuild();
    void refresh();
    Editor *ed_;
    QLabel *title_;
    QToolButton *prev_, *next_, *play_, *dup_;
    QPushButton *create_;
    QCheckBox *onion_;
    QListWidget *frames_;
    QTimer *timer_;
    int shownFirst_ = -1, shownCount_ = 0;
    int step_ = 0;
};

#endif // ZXV_GFX_ANIM_H
