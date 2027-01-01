/*
 * aylist.h - Los instrumentos del AY y los ornamentos, a la vista (D281): la
 * lista de los de un AY (con un dibujo de su volumen, lo que tiene cada uno
 * y cuántas notas lo usan), el cuadro para elegir los de otra canción, y
 * traerlos a los huecos vacíos.
 */
#ifndef ZXV_TRACKER_AYLIST_H
#define ZXV_TRACKER_AYLIST_H

#include <QDialog>
#include <QListWidget>

#include <vector>

#include "tune.h"

class Editor;

class AyList : public QListWidget
{
    Q_OBJECT

public:
    enum Kind { Samples, Ornaments };
    explicit AyList(Kind kind, QWidget *parent = nullptr);
    Kind kind() const { return kind_; }
    /* Los del AY "chip" de la canción: los instrumentos, del 1 al V; los
     * ornamentos, del 0 al F. Con uses, cuántas notas usa cada uno. */
    void showBank(const trk::Tune &t, int chip, bool uses);
    int first() const { return kind_ == Samples ? 1 : 0; }      /* el número de la primera fila */

    static QPixmap samplePixmap(const trk::Sample &s);
    static QPixmap ornamentPixmap(const trk::Ornament &o);
    static QString sampleSummary(const trk::Sample &s);
    static QString ornamentSummary(const trk::Ornament &o);
    static QString digit(int index);                            /* 1-9 y A-V, como en los patrones */

private:
    Kind kind_;
};

/* Elegir instrumentos (u ornamentos) de otra canción: los que tienen algo,
 * de sus AY, con una casilla cada uno. */
class AyImportDialog : public QDialog
{
    Q_OBJECT

public:
    struct Pick {
        int chip, index;
    };
    AyImportDialog(const trk::Tune &from, AyList::Kind kind, const QString &name, QWidget *parent = nullptr);
    std::vector<Pick> picked() const;
    QListWidget *list() const { return list_; }
    int count() const;                                          /* los que hay para elegir */

private:
    QListWidget *list_;
};

/* Lo que se ha traído: el número que tenía allí y el hueco al que ha ido. */
struct AyBrought {
    int chip, from, to;
};

/* Copia los elegidos de la canción "from" a los huecos vacíos del AY que se
 * edita (los instrumentos, desde el 1; los ornamentos, desde el 1: el 0 es
 * «sin ornamento»), por orden. left: los que no han cabido. Se deshace de
 * una vez. */
std::vector<AyBrought> ayBring(Editor *ed, const trk::Tune &from, AyList::Kind kind,
                               const std::vector<AyImportDialog::Pick> &picks, int *left);

/* El texto del instrumento (o del ornamento) elegido en el editor, y ponerle
 * el que dice un texto (pegar, cargar): 0 si se ha puesto, TEXT_OTHER si el
 * texto es otra cosa, o la línea que está mal (song.h). Se deshace. */
std::string ayText(const Editor *ed, AyList::Kind kind);
int ayPutText(Editor *ed, AyList::Kind kind, const std::string &text);

#endif // ZXV_TRACKER_AYLIST_H
