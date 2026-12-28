/*
 * canvas.h - Los lienzos de zxv-gfx: PixelCanvas para los sprites, los tiles,
 * las texturas y las pantallas, y MapCanvas para los mapas. Van dentro de un QScrollArea;
 * la rueda con Ctrl cambia el zoom y el botón central arrastra la vista.
 */
#ifndef ZXV_GFX_CANVAS_H
#define ZXV_GFX_CANVAS_H

#include <QImage>
#include <QWidget>

#include "editor.h"

class QScrollArea;

/* Lo común: el zoom, arrastrar la vista y el fondo a cuadros. */
class Canvas : public QWidget
{
    Q_OBJECT

public:
    Canvas(Editor *ed, QWidget *parent = nullptr);
    int zoom() const { return zoom_; }
    /* Cambia el zoom dejando quieto el punto at (del widget). */
    void setZoom(int zoom, QPoint at = QPoint(-1, -1));
    void zoomBy(int steps);
    /* El zoom con el que se ve entero en el sitio que hay. */
    void fit();
    bool grid() const { return grid_; }
    void setGrid(bool on);
    /* Lo que hay alrededor de la imagen en el widget, con el zoom actual. */
    int margin() const { return marginAt(zoom_); }

signals:
    void zoomChanged(int zoom);
    /* Bajo el puntero: el punto (en píxeles o en celdas) y qué hay. */
    void hover(const QString &text);

protected:
    virtual QSize contentSize() const = 0;  /* en píxeles o en celdas por su lado */
    /* Lo que se dice cuando no hay nada que editar. */
    virtual QString emptyText() const = 0;
    void paintEmpty(QPainter &p);
    virtual int minZoom() const { return 1; }
    virtual int maxZoom() const { return 64; }
    virtual int marginAt(int zoom) const;
    QRect contentRect() const;               /* en el widget */
    QScrollArea *scrollArea() const;
    void updateSize();
    static void checker(QPainter &p, const QRect &r);
    void wheelEvent(QWheelEvent *e) override;
    void pan(QMouseEvent *e);               /* el botón central */
    void leaveEvent(QEvent *e) override;

    Editor *ed_;
    int zoom_ = 8;
    bool grid_ = true;
    QPoint panFrom_;
};

class PixelCanvas : public Canvas
{
    Q_OBJECT

public:
    PixelCanvas(Editor *ed, QWidget *parent = nullptr);

    /* La selección (en píxeles de la imagen) y lo flotante (lo pegado o lo
     * que se mueve, aún sin poner en la imagen). */
    bool hasSelection() const { return !sel_.isEmpty() || floating_; }
    QRect selection() const;
    void selectAll();
    void clearSelection();
    /* Lo seleccionado (o lo flotante, o toda la imagen). */
    gfx::Image selected() const;
    /* Vacía lo seleccionado (con el color de fondo). */
    void erase();
    /* Lo pega flotante, para moverlo con la herramienta de selección. */
    void paste(const gfx::Image &img);
    /* Pone lo flotante en la imagen, o lo tira. */
    void commit();
    void discard();
    /* Lo de la imagen entera que, con una selección, se hace solo con ella. */
    void transform(gfx::Image (*fn)(const gfx::Image &));
    /* Cambia un color por otro en lo seleccionado (o en lo flotante, o en
     * toda la imagen): dice cuántos píxeles (D268). */
    int replaceColor(int from, int to);

protected:
    QSize contentSize() const override;
    QString emptyText() const override;
    /* Las pantallas, con su borde alrededor. */
    int marginAt(int zoom) const override;
    void paintEvent(QPaintEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;

private:
    QPoint pixelAt(QPoint p) const;
    void apply(gfx::Image &im, QPoint a, QPoint b, int c) const;   /* la figura de la herramienta */
    /* Los píxeles que pinta una herramienta de a a b en una imagen de ese
     * tamaño (1 los que sí): su figura, con el grosor del pincel si es un
     * trazo o una figura vacía, y con sus espejos si hay simetría. */
    gfx::Image figure(const gfx::Image &im, Tool tool, QPoint a, QPoint b) const;
    void stroke(gfx::Image &im, QPoint a, QPoint b, int c) const;  /* el lápiz, de a a b */
    /* Con Mayús: la línea, a 0, 45 o 90 grados; las figuras, regulares. */
    QPoint constrained(QPoint a, QPoint b, Qt::KeyboardModifiers mods) const;
    void showHover(QPoint p);
    void leaveEvent(QEvent *e) override;

    int button_ = -1;                   /* el botón que pinta (0 o 1), o -1 */
    QPoint start_, last_;
    gfx::Image preview_;                /* la imagen con la figura a medio trazar */
    QRect sel_;
    bool selecting_ = false;
    bool floating_ = false, moving_ = false;
    bool lifted_ = false;               /* lo flotante salió de la imagen (y no de pegar) */
    gfx::Image float_;
    QPoint floatPos_, grab_, liftFrom_;
    QPoint hover_ = QPoint(-1, -1);     /* el píxel bajo el puntero */
    QPoint penLast_ = QPoint(-1, -1);   /* donde acabó el último trazo del lápiz (Mayús lo une con el clic) */
    QString refPath_;                   /* la imagen de referencia, ya leída */
    QImage refImage_;
};

class MapCanvas : public Canvas
{
    Q_OBJECT

public:
    MapCanvas(Editor *ed, QWidget *parent = nullptr);
    bool showFront() const { return front_; }
    void setShowFront(bool on);

    /* La selección (en celdas) y lo flotante (lo pegado o lo que se mueve,
     * aún sin poner en el mapa), como en PixelCanvas. */
    bool hasSelection() const { return !sel_.isEmpty() || floating_; }
    QRect selection() const;
    void selectAll();
    void clearSelection();
    /* Lo seleccionado (o lo flotante, o el mapa entero). */
    Cells selected() const;
    /* Pone a 0 lo seleccionado (o el mapa entero). */
    void erase();
    void paste(const Cells &c);
    void commit();
    void discard();
    /* Espeja lo seleccionado (o el mapa entero). */
    void flip(bool horizontal);

protected:
    QSize contentSize() const override;
    QString emptyText() const override;
    int maxZoom() const override { return 8; }
    void paintEvent(QPaintEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    QPoint cellAt(QPoint p) const;
    void showHover(QPoint p);
    /* El sello con su esquina en c, repetido desde donde empezó el trazo. */
    void stampAt(gfx::Map &m, QPoint c) const;
    void lift(gfx::Map &m);             /* la selección pasa a flotante */

    bool front_ = true;                 /* marcar las celdas de delante */
    int button_ = -1;
    QPoint start_, last_;
    QPoint hover_ = QPoint(-1, -1);     /* la celda bajo el puntero */
    QRect sel_;
    bool selecting_ = false;
    bool floating_ = false, moving_ = false;
    bool lifted_ = false;               /* lo flotante salió del mapa (y no de pegar) */
    Cells float_;
    QPoint floatPos_, grab_, liftFrom_;
};

/* Un tile con sus atributos, ya en colores del PC. */
QImage tileImage(const gfx::Document &doc, int side, uint16_t cell);

#endif // ZXV_GFX_CANVAS_H
