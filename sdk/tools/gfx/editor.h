/*
 * editor.h - Lo que se edita en zxv-gfx: el documento, el objeto elegido,
 * los colores y la herramienta, deshacer y rehacer, y el fichero.
 *
 * Cada cambio empieza con begin() (guarda cómo estaba el documento para
 * deshacerlo) y acaba con changed().
 *
 * Las animaciones (D265) son del editor, no del fichero .gfx: cada una es un
 * grupo de sprites seguidos y lo que dura cada fotograma. La máquina no sabe
 * nada de ellas (un programa enseña el sprite que quiere); sirven para pasar
 * de un fotograma a otro, calcar el anterior y verla en marcha.
 */
#ifndef ZXV_GFX_EDITOR_H
#define ZXV_GFX_EDITOR_H

#include <QByteArray>
#include <QObject>
#include <QRect>
#include <QSize>
#include <QHash>
#include <QString>
#include <QStringList>
#include <array>
#include <deque>
#include <vector>

#include "doc.h"

/* Las clases de objeto, como las pestañas. */
enum class Section { Sprites, Tiles8, Tiles16, Maps, Textures, Screens };
constexpr int SECTIONS = 6;

enum class Tool { Pen, Line, Rect, FilledRect, Ellipse, FilledEllipse, Fill, Pick, Select };

/* Una animación: count sprites desde first, cada uno delay sesentavos de segundo. */
struct Animation {
    int first = 0, count = 1, delay = 8;
    bool has(int sprite) const { return sprite >= first && sprite < first + count; }
    bool operator==(const Animation &o) const { return first == o.first && count == o.count && delay == o.delay; }
};

/* Un trozo de mapa (D266): celdas con sus atributos. Es el sello con el que
 * se pinta, lo copiado y lo que se mueve con la herramienta de selección. */
struct Cells {
    int w = 0, h = 0;
    std::vector<uint16_t> v;

    Cells() = default;
    Cells(int w_, int h_, uint16_t fill = 0) : w(w_), h(h_), v(size_t(w_) * h_, fill) {}
    bool empty() const { return w <= 0 || h <= 0; }
    uint16_t at(int x, int y) const { return v[size_t(y) * w + x]; }
    /* Repetido en las dos direcciones: la celda (x, y) contando desde su
     * esquina, también con números negativos. */
    uint16_t tiled(int x, int y) const { return v[size_t(((y % h) + h) % h) * w + ((x % w) + w) % w]; }
    bool operator==(const Cells &o) const { return w == o.w && h == o.h && v == o.v; }
};
/* El trozo r (en celdas) de un mapa; lo que cae fuera, a 0. */
Cells cellsOf(const gfx::Map &m, const QRect &r);
/* Pone el trozo en el mapa con su esquina en (x, y); lo que cae fuera, no. */
void putCells(gfx::Map &m, const Cells &c, int x, int y);
/* Espejado: las celdas cambian de sitio y cada una, de espejo. */
Cells flippedCells(const Cells &c, bool horizontal);
/* Para el portapapeles: el lado de sus tiles (1 byte), ancho y alto (2 + 2)
 * y las celdas (2 cada una). Lo que no es eso da un trozo vacío. */
QByteArray cellsToBytes(const Cells &c, int tileSide);
Cells cellsFromBytes(const QByteArray &raw, int *tileSide);

class Editor : public QObject
{
    Q_OBJECT

public:
    explicit Editor(QObject *parent = nullptr);

    gfx::Document &doc() { return doc_; }
    const gfx::Document &doc() const { return doc_; }

    Section section() const { return section_; }
    int index() const { return index_[int(section_)]; }
    int index(Section s) const { return index_[int(s)]; }
    void select(Section s, int index);
    void select(int index) { select(section_, index); }
    /* Cuántos hay de la clase actual (los huecos de sprites, mapas,
     * texturas y pantallas, o los tiles que hay). */
    int count(Section s) const;
    int tileSide() const { return section_ == Section::Tiles16 ? 16 : 8; }
    bool isTiles() const { return section_ == Section::Tiles8 || section_ == Section::Tiles16; }

    /* La imagen elegida (un sprite, un tile, una textura o una pantalla), o
     * nullptr. */
    gfx::Image *image();
    gfx::Map *map();
    gfx::Screen *screen();
    /* Si la imagen es de las que tienen el 8 transparente. */
    bool transparentImage() const { return section_ == Section::Sprites; }
    /* El color con el que se vacía y se amplía la imagen actual. */
    int background() const { return section_ == Section::Sprites ? gfx::TRANSP : 0; }

    int color(int button) const { return color_[button]; }   /* 0 izquierdo, 1 derecho */
    void setColor(int button, int c);
    Tool tool() const { return tool_; }
    void setTool(Tool t);
    /* Con lo que se pintan los mapas: el tile y sus atributos (CELL_...). */
    int mapTile() const { return mapTile_; }
    int mapFlags() const { return mapFlags_; }
    void setMapTile(int t);
    void setMapFlags(int f);
    /* El sello: un trozo de mapa con el que pintan el lápiz, la caja y el
     * relleno, repitiéndolo. De una celda es lo mismo que el tile y sus
     * atributos; elegir un tile lo quita. */
    bool hasStamp() const { return !stamp_.empty(); }
    Cells stamp() const;                /* el sello, o el tile como sello de 1 x 1 */
    void setStamp(const Cells &c);
    void clearStamp();
    /* Cuántas celdas usan cada tile de ese lado, entre todos los mapas. */
    std::vector<int> tileUses(int side) const;
    /* Cambia un tile por otro (cada celda conserva sus atributos), en el
     * mapa elegido o en todos los de sus tiles. Dice cuántas celdas. */
    int replaceTile(int from, int to, bool allMaps);

    /* La guía de pantallas: líneas cada tantas celdas, una medida por mapa.
     * Es del editor (no va en el .gfx); la de salida es la pantalla de la
     * máquina, 256 x 192. */
    bool guides() const { return guides_; }
    void setGuides(bool on);
    QSize guide(int map) const;
    static QSize defaultGuide(int tileSide) { return QSize(256 / tileSide, 192 / tileSide); }
    void setGuide(int map, QSize cells);
    /* Las que no son la de salida, como texto: "mapa:ancho,alto;..." */
    QString guidesText() const;
    void setGuidesText(const QString &text);

    /* Deshacer y rehacer (el documento entero). */
    void begin();
    void changed();
    /* Deshace lo empezado con begin() si al final no se cambió nada. */
    void cancel();
    /* Acaba lo empezado con begin(): changed() si cambió algo y cancel() si no. */
    void end();
    bool canUndo() const { return !undo_.empty(); }
    bool canRedo() const { return !redo_.empty(); }
    void undo();
    void redo();

    QString path() const { return path_; }
    bool modified() const { return modified_; }
    void setDocument(const gfx::Document &doc, const QString &path);
    void setSaved(const QString &path);

    /* --- El dibujo (D268) --- */
    /* El lado del pincel, de 1 a MAX_BRUSH píxeles: el lápiz, la línea y las
     * figuras vacías pintan con un cuadrado de ese lado. */
    enum { MAX_BRUSH = 8 };
    int brush() const { return brush_; }
    void setBrush(int side);
    /* La simetría: lo que se pinta a un lado del eje se pinta espejado al
     * otro. SYM_H, de izquierda a derecha (el eje, vertical, en el centro de
     * la imagen); SYM_V, de arriba abajo. Las dos a la vez, en cuatro. */
    enum { SYM_H = 1, SYM_V = 2 };
    int symmetry() const { return symmetry_; }
    void setSymmetry(int bits);
    /* La imagen de referencia del objeto elegido: un fichero de imagen que
     * se ve encima, tenue, para calcar. Es del editor (no va en el .gfx);
     * una por objeto. Vacío, ninguna. */
    QString reference() const;
    void setReference(const QString &path);
    bool showReference() const { return showReference_; }
    void setShowReference(bool on);
    /* Todas, para recordarlas: "pestaña,objeto,ruta" cada una. */
    QStringList referencesList() const;
    void setReferencesList(const QStringList &list);

    /* --- Las animaciones --- */
    const std::vector<Animation> &animations() const { return anims_; }
    /* La del sprite, o -1. */
    int animationAt(int sprite) const;
    /* La del sprite elegido (en la pestaña de los sprites), o nullptr. */
    const Animation *animation() const;
    /* Una nueva desde ese sprite, con los que le siguen hasta el primer
     * hueco o hasta la siguiente animación (uno al menos). No hace nada si
     * el sprite ya está en una. */
    void addAnimation(int first);
    /* Cuántos fotogramas puede tener como mucho la animación i (hasta la
     * siguiente o hasta el último sprite). */
    int maxFrames(int i) const;
    void setAnimation(int i, int count, int delay);
    void removeAnimation(int i);
    /* Todas a la vez (al abrir un fichero): las que no caben o se pisan, fuera. */
    void setAnimations(const std::vector<Animation> &list);
    /* Como texto, para recordarlas: "first,count,delay;..." */
    QString animationsText() const;
    static std::vector<Animation> animationsFromText(const QString &text);

    /* El fotograma anterior (-1) o el siguiente (+1): dentro de la
     * animación da la vuelta; fuera, el sprite de al lado. */
    void stepFrame(int dir);
    /* Para duplicar el sprite elegido en el siguiente: el primer hueco
     * libre después de él, o -1 si no lo hay (o no hay nada que duplicar).
     * Si no es el siguiente, hay que abrir hueco: los que hay en medio
     * cambian de número. */
    int duplicateGap() const;
    /* Lo duplica (abriendo hueco si hace falta) y elige la copia. Un solo
     * paso de deshacer. */
    bool duplicateFrame();

    /* El papel cebolla: el fotograma anterior (y el siguiente) calcado
     * debajo del que se dibuja. */
    bool onion() const { return onion_; }
    bool onionNext() const { return onionNext_; }
    void setOnion(bool on, bool next);
    /* Los sprites que se calcan debajo del elegido: {anterior, siguiente},
     * -1 el que no. Solo dentro de una animación de más de un fotograma. */
    void onionFrames(int &prev, int &next) const;
    /* El sprite que se enseña en lugar del elegido mientras la animación
     * se ve en marcha, o -1. */
    int playing() const { return playing_; }
    void setPlaying(int sprite);

signals:
    void documentChanged();
    void selectionChanged();
    /* Se va a elegir otro objeto o a cambiar de documento: lo que esté a
     * medias (lo pegado sin dejar) se queda en el suyo. */
    void leaving();
    void colorsChanged();
    void toolChanged();
    void brushChanged();                /* el tile o los atributos de los mapas */
    void stateChanged();                /* el fichero, modificado, deshacer */
    void animationsChanged();
    void guidesChanged();               /* la medida de la guía de un mapa */
    void drawingChanged();              /* el pincel o la simetría */
    void referencesChanged();           /* la imagen de referencia de algún objeto */
    void viewChanged();                 /* el papel cebolla, el fotograma que se enseña */

private:
    gfx::Document doc_;
    Section section_ = Section::Sprites;
    int index_[SECTIONS] = {};
    int color_[2] = { 0, gfx::TRANSP };
    Tool tool_ = Tool::Pen;
    int mapTile_ = 0, mapFlags_ = 0;
    /* Lo que se deshace: el documento y, con él, las animaciones (duplicar
     * un fotograma cambia las dos cosas). */
    struct State {
        gfx::Document doc;
        std::vector<Animation> anims;
    };
    void normalize();                   /* las animaciones, en orden y sin pisarse */
    std::deque<State> undo_, redo_;
    QString path_;
    bool modified_ = false;
    std::vector<Animation> anims_;
    Cells stamp_;
    bool guides_ = false;
    int brush_ = 1, symmetry_ = 0;
    bool showReference_ = true;
    QHash<int, QString> refs_;          /* por pestaña * 4096 + objeto */
    std::array<QSize, gfx::MAPS> guide_;    /* sin valor: la de salida */
    bool onion_ = false, onionNext_ = false;
    int playing_ = -1;
};

#endif // ZXV_GFX_EDITOR_H
