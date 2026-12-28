/*
 * canvas_test.cpp - Los lienzos de zxv-gfx con el ratón de QTest (sin
 * pantalla): las herramientas de dibujo, seleccionar y mover, pegar,
 * deshacer y rehacer, las pantallas (con su borde y con su paleta) y pintar
 * los mapas (y, D266, el sello, la selección, la guía de pantallas y los
 * tiles); el dibujo (D268: el pincel, la simetría, Mayús, cambiar un color y
 * la imagen de referencia); y las animaciones (D265): los grupos de sprites, duplicar un
 * fotograma, el papel cebolla y la animación en marcha.
 */
#include <QScrollArea>
#include <array>
#include <QtTest>

#include "../canvas.h"
#include "theme.h"

class CanvasTest : public QObject
{
    Q_OBJECT

    Editor ed;
    QScrollArea area;
    PixelCanvas *pixel = nullptr;

    /* El centro del píxel (x, y) en el lienzo (zoom 8, margen 8). */
    static QPoint at(int x, int y) { return QPoint(8 + x * 8 + 4, 8 + y * 8 + 4); }

    void drag(QWidget *w, QPoint a, QPoint b, Qt::MouseButton button = Qt::LeftButton,
              Qt::KeyboardModifiers mods = Qt::NoModifier)
    {
        QTest::mousePress(w, button, mods, a);
        QMouseEvent move(QEvent::MouseMove, b, w->mapToGlobal(b), Qt::NoButton, button, mods);
        QApplication::sendEvent(w, &move);
        QTest::mouseRelease(w, button, mods, b);
    }

    void fresh()
    {
        gfx::Document doc;
        doc.sprites[0] = gfx::Image(16, 16, gfx::TRANSP);
        ed.setDocument(doc, QString());
        ed.select(Section::Sprites, 0);
        pixel->setZoom(8);
        ed.setColor(0, 2);
        ed.setColor(1, 4);
        ed.setBrush(1);
        ed.setSymmetry(0);
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(pixel, &leave);
    }
    /* Cuántos píxeles de la imagen son de ese color. */
    static int count(const gfx::Image &im, int c)
    {
        int n = 0;
        for (uint8_t p : im.px)
            n += p == c;
        return n;
    }

private slots:
    void initTestCase()
    {
        /* Sin tema puesto (theme.h), los colores del lienzo son los de siempre. */
        QCOMPARE(currentTheme(), Theme::Light);
        QCOMPARE(themeColors().back, QColor(0x50, 0x50, 0x50));
        pixel = new PixelCanvas(&ed);
        area.setWidget(pixel);
        area.resize(400, 400);
        area.show();
    }

    void tools()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        ed.setTool(Tool::Pen);
        drag(pixel, at(1, 1), at(5, 1));
        QCOMPARE(im.at(1, 1), 2);
        QCOMPARE(im.at(3, 1), 2);           /* el trazo, sin huecos */
        QCOMPARE(im.at(5, 1), 2);
        ed.setTool(Tool::FilledRect);
        drag(pixel, at(2, 4), at(4, 6), Qt::RightButton);
        QCOMPARE(im.at(3, 5), 4);
        QCOMPARE(im.at(5, 5), gfx::TRANSP);
        ed.setTool(Tool::Line);
        drag(pixel, at(0, 10), at(9, 10));
        QCOMPARE(im.at(9, 10), 2);
        ed.setTool(Tool::Fill);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(3, 5));
        QCOMPARE(im.at(2, 4), 2);           /* la caja, de otro color */
        ed.setTool(Tool::Pick);
        QTest::mouseClick(pixel, Qt::RightButton, Qt::NoModifier, at(15, 15));
        QCOMPARE(ed.color(1), gfx::TRANSP);

        /* Cada trazo, un paso de deshacer. */
        ed.undo();
        QCOMPARE(im.at(2, 4), 4);
        ed.undo();
        QCOMPARE(im.at(9, 10), gfx::TRANSP);
        ed.redo();
        QCOMPARE(im.at(9, 10), 2);
    }

    void selectAndMove()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        im.set(2, 2, 5);
        im.set(3, 2, 6);
        ed.setTool(Tool::Select);
        /* Defecto corregido: arrastrando hacia atrás, la selección salía
         * con una fila y una columna menos por cada lado. */
        drag(pixel, at(6, 5), at(2, 2));
        QCOMPARE(pixel->selection(), QRect(2, 2, 5, 4));
        drag(pixel, at(0, 0), at(0, 0));    /* un clic la quita */
        QVERIFY(!pixel->hasSelection());
        drag(pixel, at(2, 2), at(3, 2));    /* selecciona los dos */
        QCOMPARE(pixel->selection(), QRect(2, 2, 2, 1));
        drag(pixel, at(2, 2), at(7, 9));    /* y los lleva 5 a la derecha y 7 abajo */
        pixel->commit();
        QCOMPARE(im.at(2, 2), gfx::TRANSP);
        QCOMPARE(im.at(7, 9), 5);
        QCOMPARE(im.at(8, 9), 6);
        ed.undo();                          /* mover es un paso */
        QCOMPARE(im.at(2, 2), 5);
        QCOMPARE(im.at(7, 9), gfx::TRANSP);

        /* Esc deja lo levantado donde estaba. */
        drag(pixel, at(2, 2), at(3, 2));
        drag(pixel, at(2, 2), at(10, 10));
        pixel->discard();
        QCOMPARE(im.at(2, 2), 5);
        QCOMPARE(im.at(10, 10), gfx::TRANSP);
        QVERIFY(!ed.canUndo() || ed.doc().sprites[0] == im);

        /* Girar solo lo seleccionado. */
        pixel->clearSelection();
        drag(pixel, at(2, 2), at(3, 2));
        pixel->transform(gfx::rotatedRight);
        pixel->commit();
        QCOMPARE(im.at(2, 2), 5);
        QCOMPARE(im.at(2, 3), 6);
        QCOMPARE(im.at(3, 2), gfx::TRANSP);
    }

    void pasteFloating()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        gfx::Image stamp(2, 2, 9);
        stamp.set(1, 1, gfx::TRANSP);
        pixel->paste(stamp);
        QCOMPARE(ed.tool(), Tool::Select);
        drag(pixel, at(0, 0), at(4, 4));
        pixel->commit();
        QCOMPARE(im.at(4, 4), 9);
        QCOMPARE(im.at(5, 5), gfx::TRANSP); /* el 8 de lo pegado no tapa */
        /* Pegar y tirarlo no cambia nada (ni deja nada que deshacer). */
        gfx::Image before = im;
        bool couldUndo = ed.canUndo();
        pixel->paste(stamp);
        pixel->discard();
        QVERIFY(im == before);
        QCOMPARE(ed.canUndo(), couldUndo);
    }

    void screens()
    {
        gfx::Document doc;
        doc.screens[3] = gfx::newScreen(0, 2);
        ed.setDocument(doc, QString());
        ed.select(Section::Screens, 3);
        pixel->setZoom(2);
        /* Con el borde alrededor: la imagen empieza más lejos. */
        int m = pixel->margin();
        QVERIFY(m > 8);
        auto px = [m](int x, int y) { return QPoint(m + x * 2 + 1, m + y * 2 + 1); };
        gfx::Image &im = ed.doc().screens[3].img;
        ed.setColor(0, 8);
        ed.setTool(Tool::Pen);
        drag(pixel, px(10, 10), px(20, 10));
        QCOMPARE(im.at(15, 10), 8);         /* el 8 es un color más */
        QCOMPARE(im.at(9, 10), 0);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, QPoint(m - 4, m - 4));
        QCOMPARE(im.at(0, 0), 0);           /* en el borde no se pinta */
        ed.setColor(0, 5);
        ed.setTool(Tool::Fill);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, px(100, 100));
        QCOMPARE(im.at(0, 0), 5);
        QCOMPARE(im.at(15, 10), 8);
        /* No cambia de tamaño al girarla entera. */
        pixel->transform(gfx::rotatedRight);
        QCOMPARE(im.w, 256);
        QCOMPARE(im.h, 192);
        ed.undo();
        QCOMPARE(im.at(0, 0), 0);
        QCOMPARE(ed.doc().screens[3].border, 2);
        /* Sin pantalla, el margen de siempre. */
        ed.select(Section::Screens, 4);
        QCOMPARE(pixel->margin(), 8);
    }

    /* Una pantalla con paleta (D90) se ve con sus colores, el borde también. */
    void screenPalette()
    {
        gfx::Document doc;
        doc.screens[0] = gfx::newScreen(0, 2);
        doc.screens[0].hasPalette = true;
        doc.screens[0].palette[0] = 0x1234;
        doc.screens[0].palette[2] = 0x8410;
        ed.setDocument(doc, QString());
        ed.select(Section::Screens, 0);
        pixel->setZoom(2);
        int m = pixel->margin();
        QImage shot = pixel->grab().toImage();
        QCOMPARE(shot.pixel(m + 5, m + 5) & 0xFFFFFFu, 0x10449Fu);
        QCOMPARE(shot.pixel(m - 4, m - 4) & 0xFFFFFFu, 0x7F7F7Fu);
        /* Sin paleta, los de siempre. */
        ed.doc().screens[0].removePalette();
        shot = pixel->grab().toImage();
        QCOMPARE(shot.pixel(m + 5, m + 5) & 0xFFFFFFu, 0x000000u);
        QCOMPARE(shot.pixel(m - 4, m - 4) & 0xFFFFFFu, 0xD70000u);
    }

    void maps()
    {
        gfx::Document doc;
        doc.tiles8 = { gfx::Image(8, 8, 0), gfx::Image(8, 8, 2), gfx::Image(8, 8, 4) };
        doc.maps[1].w = 10;
        doc.maps[1].h = 6;
        doc.maps[1].cells.assign(60, 0);
        ed.setDocument(doc, QString());
        ed.select(Section::Maps, 1);
        QScrollArea a2;
        auto *map = new MapCanvas(&ed);
        a2.setWidget(map);
        a2.resize(400, 300);
        a2.show();
        map->setZoom(2);
        auto cell = [](int x, int y) { return QPoint(8 + x * 16 + 8, 8 + y * 16 + 8); };
        gfx::Map &m = ed.doc().maps[1];

        ed.setTool(Tool::Pen);
        ed.setMapTile(2);
        ed.setMapFlags(gfx::CELL_FLIP_H);
        drag(map, cell(1, 1), cell(4, 1));
        QCOMPARE(m.at(2, 1), uint16_t(2 | gfx::CELL_FLIP_H));
        QCOMPARE(m.at(4, 1), uint16_t(2 | gfx::CELL_FLIP_H));
        drag(map, cell(2, 1), cell(2, 1), Qt::RightButton);
        QCOMPARE(m.at(2, 1), uint16_t(0));
        ed.setTool(Tool::FilledRect);
        ed.setMapTile(1);
        ed.setMapFlags(0);
        drag(map, cell(6, 2), cell(8, 4));
        QCOMPARE(m.at(7, 3), uint16_t(1));
        QCOMPARE(m.at(5, 3), uint16_t(0));
        ed.setTool(Tool::Fill);
        ed.setMapTile(2);
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(0, 5));
        QCOMPARE(m.at(9, 0), uint16_t(2));
        QCOMPARE(m.at(7, 3), uint16_t(1));  /* la caja, de otro tile, no */
        ed.setTool(Tool::Pick);
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(3, 1));
        QCOMPARE(ed.mapTile(), 2);
        QCOMPARE(ed.mapFlags(), int(gfx::CELL_FLIP_H));
        ed.undo();
        QCOMPARE(m.at(9, 0), uint16_t(0));
    }

    /* --- El dibujo (D268) --- */

    /* El pincel: el lápiz, la línea y las figuras vacías pintan con un
     * cuadrado de su lado; las llenas, no. */
    void brush()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        const int T = gfx::TRANSP;
        ed.setTool(Tool::Pen);
        ed.setBrush(3);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(5, 5));
        QCOMPARE(count(im, 2), 9);
        QCOMPARE(im.at(4, 4), 2);
        QCOMPARE(im.at(6, 6), 2);
        QCOMPARE(im.at(7, 5), T);
        ed.undo();
        QCOMPARE(count(im, 2), 0);              /* un clic, un paso */
        /* De lado par: uno más hacia la derecha y hacia abajo. */
        ed.setBrush(2);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(5, 5));
        QCOMPARE(count(im, 2), 4);
        QCOMPARE(im.at(5, 5), 2);
        QCOMPARE(im.at(6, 6), 2);
        QCOMPARE(im.at(4, 5), T);
        ed.undo();
        /* En el borde, lo que no cabe no se pinta; en la esquina de fuera, nada raro. */
        ed.setBrush(3);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(0, 0));
        QCOMPARE(count(im, 2), 4);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(15, 15));
        QCOMPARE(count(im, 2), 8);
        ed.undo();
        ed.undo();
        /* El botón derecho, con el otro color y el mismo pincel. */
        QTest::mouseClick(pixel, Qt::RightButton, Qt::NoModifier, at(8, 8));
        QCOMPARE(count(im, 4), 9);
        ed.undo();
        /* Arrastrando, un trazo de ese grosor, sin huecos. */
        ed.setBrush(2);
        drag(pixel, at(2, 2), at(9, 2));
        QCOMPARE(count(im, 2), 9 * 2);          /* de x 2 a x 10, dos filas */
        QCOMPARE(im.at(10, 3), 2);
        QCOMPARE(im.at(11, 2), T);
        ed.undo();
        /* La línea. */
        ed.setTool(Tool::Line);
        drag(pixel, at(2, 6), at(6, 6));
        QCOMPARE(count(im, 2), 6 * 2);
        ed.undo();
        /* La caja vacía: el marco, de ese grosor, y el centro sin tocar. */
        ed.setTool(Tool::Rect);
        drag(pixel, at(2, 2), at(9, 9));
        QCOMPARE(im.at(2, 2), 2);
        QCOMPARE(im.at(3, 3), 2);
        QCOMPARE(im.at(10, 10), 2);
        QCOMPARE(im.at(4, 4), T);
        QCOMPARE(im.at(8, 8), T);
        QCOMPARE(count(im, 2), 9 * 9 - 5 * 5);
        ed.undo();
        /* La elipse vacía engorda también; las llenas no cambian con el pincel. */
        ed.setBrush(1);
        ed.setTool(Tool::Ellipse);
        drag(pixel, at(2, 2), at(11, 9));
        int thin = count(im, 2);
        ed.undo();
        ed.setBrush(3);
        drag(pixel, at(2, 2), at(11, 9));
        QVERIFY(count(im, 2) > 2 * thin);
        ed.undo();
        ed.setTool(Tool::FilledRect);
        drag(pixel, at(2, 2), at(4, 4));
        QCOMPARE(count(im, 2), 9);
        ed.undo();
        ed.setTool(Tool::FilledEllipse);
        drag(pixel, at(2, 2), at(8, 8));
        int filled = count(im, 2);
        ed.undo();
        ed.setBrush(1);
        drag(pixel, at(2, 2), at(8, 8));
        QCOMPARE(count(im, 2), filled);
        ed.undo();
        /* De 1 a 8. */
        ed.setBrush(99);
        QCOMPARE(ed.brush(), int(Editor::MAX_BRUSH));
        ed.setBrush(0);
        QCOMPARE(ed.brush(), 1);

        /* Bajo el puntero se ve el pincel antes de pintar (con uno de un
         * píxel y sin simetría, nada). */
        ed.setTool(Tool::Pen);
        QImage plain = pixel->grab().toImage();
        QMouseEvent move(QEvent::MouseMove, at(8, 8), pixel->mapToGlobal(at(8, 8)), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(pixel, &move);
        QCOMPARE(pixel->grab().toImage(), plain);
        ed.setBrush(3);
        QImage shot = pixel->grab().toImage();
        QVERIFY(shot.pixelColor(at(9, 9)) != plain.pixelColor(at(9, 9)));
        QVERIFY(shot.pixelColor(at(7, 7)) != plain.pixelColor(at(7, 7)));
        QCOMPARE(shot.pixelColor(at(11, 8)), plain.pixelColor(at(11, 8)));
        QCOMPARE(count(im, 2), 0);              /* y no pinta nada */
    }

    /* La simetría: lo pintado a un lado, espejado al otro. */
    void symmetry()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        const int T = gfx::TRANSP;
        ed.setTool(Tool::Pen);
        ed.setSymmetry(Editor::SYM_H);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(2, 3));
        QCOMPARE(count(im, 2), 2);
        QCOMPARE(im.at(2, 3), 2);
        QCOMPARE(im.at(13, 3), 2);
        ed.undo();                              /* los dos, en un paso */
        QCOMPARE(count(im, 2), 0);
        ed.setSymmetry(Editor::SYM_V);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(2, 3));
        QCOMPARE(count(im, 2), 2);
        QCOMPARE(im.at(2, 12), 2);
        ed.undo();
        ed.setSymmetry(Editor::SYM_H | Editor::SYM_V);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(2, 3));
        QCOMPARE(count(im, 2), 4);
        QCOMPARE(im.at(13, 12), 2);
        ed.undo();
        /* Con un pincel de lado par, espejado justo (y no corrido un píxel). */
        ed.setSymmetry(Editor::SYM_H);
        ed.setBrush(2);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(2, 3));
        QCOMPARE(count(im, 2), 8);
        QCOMPARE(im.at(3, 4), 2);
        QCOMPARE(im.at(12, 4), 2);
        QCOMPARE(im.at(13, 3), 2);
        QCOMPARE(im.at(11, 3), T);
        ed.undo();
        ed.setBrush(1);
        /* Un trazo, una línea y una caja: la imagen queda igual que su espejo. */
        drag(pixel, at(1, 1), at(5, 6));
        ed.setTool(Tool::Line);
        drag(pixel, at(0, 9), at(6, 14));
        ed.setTool(Tool::Rect);
        drag(pixel, at(3, 2), at(6, 5));
        ed.setTool(Tool::FilledEllipse);
        drag(pixel, at(9, 8), at(14, 12));
        QVERIFY(count(im, 2) > 30);
        QVERIFY(im == gfx::flippedH(im));
        QVERIFY(!(im == gfx::flippedV(im)));
        /* Pasado el eje, también: lo de la derecha se espeja a la izquierda. */
        QCOMPARE(im.at(1, 10), im.at(14, 10));
        /* Rellenar: también desde el punto espejado (cada lado, lo suyo). */
        fresh();
        gfx::Image &wall = ed.doc().sprites[0];
        for (int y = 0; y < 16; y++) {
            wall.set(7, y, 5);
            wall.set(8, y, 5);
        }
        ed.setTool(Tool::Fill);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(1, 1));
        QCOMPARE(count(wall, 2), 7 * 16);       /* sin simetría, un lado */
        ed.undo();
        ed.setSymmetry(Editor::SYM_H);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(1, 1));
        QCOMPARE(count(wall, 2), 14 * 16);
        QCOMPARE(count(wall, 5), 32);
        ed.undo();
        QCOMPARE(count(wall, 2), 0);
        /* Los ejes se ven en el lienzo, por el centro. */
        ed.setSymmetry(0);
        QImage plain = pixel->grab().toImage();
        ed.setSymmetry(Editor::SYM_H | Editor::SYM_V);
        QImage shot = pixel->grab().toImage();
        const QColor axis(0x00, 0xC8, 0xFF);
        int onV = 0, onH = 0;
        for (int i = 8; i < 8 + 16 * 8; i++) {
            onV += shot.pixelColor(8 + 8 * 8, i) == axis;
            onH += shot.pixelColor(i, 8 + 8 * 8) == axis;
        }
        QVERIFY(onV > 20);
        QVERIFY(onH > 20);
        QCOMPARE(shot.pixelColor(at(3, 3)), plain.pixelColor(at(3, 3)));
        ed.setSymmetry(0);
    }

    /* Con Mayús: la línea a 0, 45 o 90 grados, las figuras regulares y el
     * lápiz unido con el final del trazo anterior. */
    void shift()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        const int T = gfx::TRANSP;
        ed.setTool(Tool::Line);
        drag(pixel, at(2, 2), at(10, 4), Qt::LeftButton, Qt::ShiftModifier);    /* casi horizontal */
        QCOMPARE(count(im, 2), 9);
        QCOMPARE(im.at(10, 2), 2);
        QCOMPARE(im.at(10, 4), T);
        ed.undo();
        drag(pixel, at(2, 2), at(3, 12), Qt::LeftButton, Qt::ShiftModifier);    /* casi vertical */
        QCOMPARE(count(im, 2), 11);
        QCOMPARE(im.at(2, 12), 2);
        ed.undo();
        drag(pixel, at(2, 2), at(9, 10), Qt::LeftButton, Qt::ShiftModifier);    /* en diagonal */
        QCOMPARE(count(im, 2), 9);
        for (int i = 2; i <= 10; i++)
            QCOMPARE(im.at(i, i), 2);
        ed.undo();
        drag(pixel, at(10, 10), at(4, 13), Qt::LeftButton, Qt::ShiftModifier);  /* hacia atrás */
        QCOMPARE(im.at(4, 10), 2);
        QCOMPARE(count(im, 2), 7);
        ed.undo();
        drag(pixel, at(2, 2), at(10, 4));       /* sin Mayús, como siempre */
        QCOMPARE(im.at(10, 4), 2);
        ed.undo();
        /* Un cuadrado y un círculo. */
        ed.setTool(Tool::Rect);
        drag(pixel, at(2, 2), at(9, 5), Qt::LeftButton, Qt::ShiftModifier);
        QCOMPARE(im.at(9, 9), 2);
        QCOMPARE(im.at(2, 9), 2);
        QCOMPARE(count(im, 2), 4 * 7);
        ed.undo();
        ed.setTool(Tool::FilledEllipse);
        drag(pixel, at(2, 2), at(5, 12), Qt::LeftButton, Qt::ShiftModifier);
        QVERIFY(im == gfx::flippedH(gfx::rotatedRight(im)) || count(im, 2) > 60);   /* tan ancho como alto */
        QCOMPARE(im.at(12, 7), 2);
        QCOMPARE(im.at(7, 12), 2);
        QCOMPARE(im.at(13, 7), T);
        ed.undo();
        /* El lápiz: Mayús y un clic lo une con donde acabó el trazo anterior. */
        ed.setTool(Tool::Pen);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::ShiftModifier, at(3, 3));  /* sin trazo anterior, un punto */
        QCOMPARE(count(im, 2), 1);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::ShiftModifier, at(9, 3));
        QCOMPARE(count(im, 2), 7);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::ShiftModifier, at(9, 8));
        QCOMPARE(count(im, 2), 12);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(1, 14));    /* sin Mayús, suelto */
        QCOMPARE(count(im, 2), 13);
        /* En otra imagen no se une con la anterior. */
        ed.doc().sprites[1] = gfx::Image(16, 16, T);
        ed.select(1);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::ShiftModifier, at(12, 12));
        QCOMPARE(count(ed.doc().sprites[1], 2), 1);
    }

    /* Cambiar un color por otro: en la imagen, en lo seleccionado o en lo flotante. */
    void replaceColor()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        im.set(1, 1, 2);
        im.set(2, 2, 2);
        im.set(3, 3, 4);
        QCOMPARE(pixel->replaceColor(2, 5), 2);
        QCOMPARE(im.at(1, 1), 5);
        QCOMPARE(im.at(2, 2), 5);
        QCOMPARE(im.at(3, 3), 4);
        ed.undo();
        QCOMPARE(im.at(1, 1), 2);
        /* Lo que no hay, o por el mismo: nada, y sin paso que deshacer. */
        bool could = ed.canUndo();
        QCOMPARE(pixel->replaceColor(7, 6), 0);
        QCOMPARE(pixel->replaceColor(2, 2), 0);
        QCOMPARE(ed.canUndo(), could);
        /* Con una selección, solo en ella. */
        ed.setTool(Tool::Select);
        drag(pixel, at(0, 0), at(1, 1));
        QCOMPARE(pixel->replaceColor(2, 6), 1);
        QCOMPARE(im.at(1, 1), 6);
        QCOMPARE(im.at(2, 2), 2);
        /* Con algo pegado y sin dejar, en ello. */
        pixel->clearSelection();
        pixel->paste(gfx::Image(2, 2, 2));
        QCOMPARE(pixel->replaceColor(2, 3), 4);
        QCOMPARE(im.at(2, 2), 2);               /* lo de debajo, no */
        pixel->commit();
        QCOMPARE(count(im, 3), 4);
        ed.setTool(Tool::Pen);
    }

    /* La imagen de referencia: se ve encima, tenue, y no es del objeto. */
    void reference()
    {
        fresh();
        gfx::Image &im = ed.doc().sprites[0];
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QString path = tmp.filePath("ref,con comas.png");
        QImage red(8, 4, QImage::Format_RGB32);     /* más ancha que alta: se ajusta sin deformarse */
        red.fill(QColor(255, 0, 0));
        QVERIFY(red.save(path));
        ed.setShowReference(true);
        QImage plain = pixel->grab().toImage();
        QVERIFY(ed.reference().isEmpty());
        ed.setReference(path);
        QCOMPARE(ed.reference(), path);
        QImage shot = pixel->grab().toImage();
        QColor mid = shot.pixelColor(at(8, 8)), before = plain.pixelColor(at(8, 8));
        QVERIFY(mid.red() > before.red() - 40 && mid.green() < before.green() - 30);     /* teñido de rojo, tenue */
        QCOMPARE(shot.pixelColor(at(8, 1)), plain.pixelColor(at(8, 1)));      /* arriba y abajo, donde no llega, nada */
        QCOMPARE(count(im, gfx::TRANSP), 256);      /* en el sprite no hay nada */
        ed.setShowReference(false);
        QCOMPARE(pixel->grab().toImage(), plain);
        ed.setShowReference(true);
        /* Cada objeto, la suya. */
        ed.doc().sprites[1] = gfx::Image(16, 16, gfx::TRANSP);
        ed.select(1);
        QVERIFY(ed.reference().isEmpty());
        QCOMPARE(pixel->grab().toImage(), plain);
        ed.select(0);
        QCOMPARE(ed.reference(), path);
        /* Para recordarlas, y de vuelta; lo que no vale, fuera. */
        QStringList list = ed.referencesList();
        QCOMPARE(list, QStringList{ "0,0," + path });
        ed.setReferencesList({ "0,1,C:/otra.png", "3,0,C:/de-un-mapa.png", "0,999,C:/no-existe-ese.png", "basura", "1,", "5,2,D:/a,b.png" });
        QCOMPARE(ed.referencesList(), (QStringList{ "0,1,C:/otra.png", "5,2,D:/a,b.png" }));
        QVERIFY(ed.reference().isEmpty());
        /* Una que no se puede leer no rompe nada: no se ve. */
        ed.setReference(tmp.filePath("no-existe.png"));
        QCOMPARE(pixel->grab().toImage(), plain);
        /* Quitarla; y otro documento, sin ninguna. */
        ed.setReference(QString());
        QVERIFY(!ed.referencesList().contains("0,0," + tmp.filePath("no-existe.png")));
        ed.setReference(path);
        ed.setDocument(gfx::Document(), QString());
        QVERIFY(ed.referencesList().isEmpty());
    }

    /* --- Los mapas (D266) --- */

    /* Un mapa de 12 x 8 con seis tiles de 8, en su lienzo a 2x. */
    MapCanvas *mapFixture(QScrollArea &a2, int index = 1)
    {
        gfx::Document doc;
        for (int c = 0; c < 6; c++)
            doc.tiles8.push_back(gfx::Image(8, 8, c));
        for (int i : { 1, 2 }) {
            doc.maps[i].w = 12;
            doc.maps[i].h = 8;
            doc.maps[i].cells.assign(96, 0);
        }
        ed.setDocument(doc, QString());
        ed.select(Section::Maps, index);
        auto *map = new MapCanvas(&ed);
        a2.setWidget(map);
        a2.resize(420, 320);
        a2.show();
        map->setZoom(2);
        map->setGrid(false);
        return map;
    }
    static QPoint cell(int x, int y) { return QPoint(8 + x * 16 + 8, 8 + y * 16 + 8); }
    void hoverAt(QWidget *w, QPoint p)
    {
        QMouseEvent move(QEvent::MouseMove, p, w->mapToGlobal(p), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(w, &move);
    }

private slots:
    /* El sello: un trozo del mapa con el que pintan el lápiz, la caja y el relleno. */
    void mapStamp()
    {
        QScrollArea a2;
        MapCanvas *map = mapFixture(a2);
        gfx::Map &m = ed.doc().maps[1];
        const uint16_t FH = gfx::CELL_FLIP_H;
        m.set(1, 1, 1);
        m.set(2, 1, 2 | FH);
        m.set(1, 2, 3);
        m.set(2, 2, 4);
        /* Con «Coger»: un clic, un tile; arrastrando, un trozo. */
        ed.setTool(Tool::Pick);
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(2, 1));
        QVERIFY(!ed.hasStamp());
        QCOMPARE(ed.mapTile(), 2);
        QCOMPARE(ed.mapFlags(), int(FH));
        drag(map, cell(2, 2), cell(1, 1));      /* también al revés */
        QVERIFY(ed.hasStamp());
        QCOMPARE(ed.stamp().w, 2);
        QCOMPARE(ed.stamp().h, 2);
        QCOMPARE(ed.stamp().at(1, 0), uint16_t(2 | FH));
        QCOMPARE(ed.stamp().at(0, 1), uint16_t(3));
        QVERIFY(!ed.canUndo());                 /* coger no cambia el mapa */

        /* Bajo el puntero se ve lo que se va a pintar, sin pintarlo. */
        ed.setTool(Tool::Pen);
        QEvent leave(QEvent::Leave);
        QApplication::sendEvent(map, &leave);   /* con el puntero fuera, nada */
        QImage plain = map->grab().toImage();
        hoverAt(map, cell(8, 6));
        QImage ghost = map->grab().toImage();
        QVERIFY(ghost.pixelColor(cell(8, 6)).blue() > 100);     /* el tile 1, azul, sobre el negro */
        QVERIFY(ghost.pixelColor(cell(9, 7)) != plain.pixelColor(cell(9, 7)));
        QCOMPARE(ghost.pixelColor(cell(10, 6)), plain.pixelColor(cell(10, 6)));
        QCOMPARE(m.at(8, 6), uint16_t(0));
        QApplication::sendEvent(map, &leave);
        QCOMPARE(map->grab().toImage(), plain);

        /* El lápiz: un clic, el sello entero; arrastrando, repetido sin costuras. */
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(5, 4));
        QCOMPARE(m.at(5, 4), uint16_t(1));
        QCOMPARE(m.at(6, 4), uint16_t(2 | FH));
        QCOMPARE(m.at(5, 5), uint16_t(3));
        QCOMPARE(m.at(6, 5), uint16_t(4));
        QCOMPARE(m.at(7, 4), uint16_t(0));
        ed.undo();
        QCOMPARE(m.at(5, 4), uint16_t(0));
        QCOMPARE(m.at(6, 5), uint16_t(0));
        drag(map, cell(5, 4), cell(8, 4));
        for (int x = 5; x <= 9; x++) {
            QCOMPARE(m.at(x, 4), uint16_t((x - 5) % 2 ? (2 | FH) : 1));
            QCOMPARE(m.at(x, 5), uint16_t((x - 5) % 2 ? 4 : 3));
        }
        QCOMPARE(m.at(10, 4), uint16_t(0));
        /* En el borde, lo que no cabe no se pinta. */
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(11, 7));
        QCOMPARE(m.at(11, 7), uint16_t(1));
        /* El botón derecho, con el sello puesto, borra una sola celda. */
        QTest::mouseClick(map, Qt::RightButton, Qt::NoModifier, cell(5, 4));
        QCOMPARE(m.at(5, 4), uint16_t(0));
        QCOMPARE(m.at(6, 4), uint16_t(2 | FH));
        QCOMPARE(m.at(5, 5), uint16_t(3));

        /* La caja: el sello repetido desde su esquina, se arrastre hacia donde sea. */
        ed.setTool(Tool::FilledRect);
        drag(map, cell(4, 7), cell(0, 5));
        QCOMPARE(m.at(0, 5), uint16_t(1));
        QCOMPARE(m.at(1, 5), uint16_t(2 | FH));
        QCOMPARE(m.at(0, 6), uint16_t(3));
        QCOMPARE(m.at(4, 7), uint16_t(1));
        QCOMPARE(m.at(3, 6), uint16_t(4));
        drag(map, cell(0, 5), cell(4, 7), Qt::RightButton);     /* y con el derecho, vacía */
        QCOMPARE(m.at(3, 6), uint16_t(0));

        /* Rellenar: las celdas iguales que se tocan, con el sello repetido
         * desde donde se pulsa (también hacia la izquierda y hacia arriba). */
        ed.setTool(Tool::Fill);
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(10, 1));
        QCOMPARE(m.at(10, 1), uint16_t(1));
        QCOMPARE(m.at(11, 1), uint16_t(2 | FH));
        QCOMPARE(m.at(9, 1), uint16_t(2 | FH));
        QCOMPARE(m.at(10, 0), uint16_t(3));
        QCOMPARE(m.at(0, 7), uint16_t(1));      /* hasta la otra esquina */
        QCOMPARE(m.at(2, 2), uint16_t(4));      /* lo que no era 0, igual */
        QCOMPARE(m.at(6, 4), uint16_t(2 | FH));
        /* Rellenar lo que ya está así no cuenta como un paso. */
        gfx::Map filled = m;
        QTest::mouseClick(map, Qt::LeftButton, Qt::NoModifier, cell(10, 1));
        QVERIFY(m == filled);
        ed.undo();
        QCOMPARE(m.at(10, 1), uint16_t(0));

        /* Elegir un tile quita el sello; y Esc (clearStamp) también. */
        ed.setMapTile(5);
        QVERIFY(!ed.hasStamp());
        QCOMPARE(ed.stamp().w, 1);
        QCOMPARE(ed.stamp().at(0, 0), uint16_t(5 | FH));
        Cells two(2, 1, 7);
        ed.setStamp(two);
        QVERIFY(ed.hasStamp());
        ed.clearStamp();
        QVERIFY(!ed.hasStamp());
        ed.setStamp(Cells(1, 1, uint16_t(3 | gfx::CELL_PRIO)));     /* de una celda: el tile y sus atributos */
        QVERIFY(!ed.hasStamp());
        QCOMPARE(ed.mapTile(), 3);
        QCOMPARE(ed.mapFlags(), int(gfx::CELL_PRIO));
    }

    /* Seleccionar un trozo del mapa: moverlo, espejarlo, pegar y vaciar. */
    void mapSelection()
    {
        QScrollArea a2;
        MapCanvas *map = mapFixture(a2);
        gfx::Map &m = ed.doc().maps[1];
        const uint16_t FH = gfx::CELL_FLIP_H, FV = gfx::CELL_FLIP_V;
        m.set(1, 1, 1);
        m.set(2, 1, 2);
        m.set(1, 2, 3);
        m.set(2, 2, 4 | FV);
        gfx::Map before = m;
        ed.setTool(Tool::Select);
        QVERIFY(!map->hasSelection());
        drag(map, cell(1, 1), cell(2, 2));
        QCOMPARE(map->selection(), QRect(1, 1, 2, 2));
        QCOMPARE(map->selected().at(1, 1), uint16_t(4 | FV));
        QVERIFY(m == before);                   /* seleccionar no cambia nada */
        /* Arrastrándolo se levanta y se mueve; al dejarlo, un solo paso. */
        drag(map, cell(1, 1), cell(5, 3));
        QCOMPARE(map->selection(), QRect(5, 3, 2, 2));
        QCOMPARE(m.at(1, 1), uint16_t(0));      /* ya no está en su sitio... */
        QCOMPARE(m.at(5, 3), uint16_t(0));      /* ...ni puesto todavía */
        map->commit();
        QCOMPARE(m.at(5, 3), uint16_t(1));
        QCOMPARE(m.at(6, 4), uint16_t(4 | FV));
        QCOMPARE(m.at(2, 2), uint16_t(0));
        ed.undo();
        QVERIFY(m == before);
        QVERIFY(!ed.canUndo());
        /* Esc lo devuelve a su sitio, y no cuenta. */
        map->clearSelection();
        drag(map, cell(1, 1), cell(2, 2));
        drag(map, cell(2, 2), cell(9, 6));
        QCOMPARE(m.at(1, 1), uint16_t(0));
        map->discard();
        QVERIFY(m == before);
        QVERIFY(!ed.canUndo());
        QVERIFY(!map->hasSelection());
        /* Espejar lo seleccionado: las celdas cambian de sitio y de espejo. */
        drag(map, cell(1, 1), cell(2, 2));
        map->flip(true);
        map->commit();
        QCOMPARE(m.at(1, 1), uint16_t(2 | FH));
        QCOMPARE(m.at(2, 1), uint16_t(1 | FH));
        QCOMPARE(m.at(1, 2), uint16_t(4 | FV | FH));
        QCOMPARE(m.at(2, 2), uint16_t(3 | FH));
        QCOMPARE(m.at(3, 1), uint16_t(0));      /* lo de fuera, igual */
        map->flip(true);                        /* dos veces, como estaba */
        map->commit();
        QVERIFY(m == before);
        /* Sin selección, el mapa entero. */
        map->clearSelection();
        map->flip(false);
        QCOMPARE(m.at(1, 6), uint16_t(1 | FV));
        QCOMPARE(m.at(2, 5), uint16_t(4));      /* el que ya estaba espejado deja de estarlo */
        QCOMPARE(m.at(1, 1), uint16_t(FV));     /* y el tile 0, que es un tile como otro, también se espeja */
        ed.undo();
        QVERIFY(m == before);

        /* Pegar: flotante, con la herramienta de selección; lo que sale del mapa no se pone. */
        ed.setTool(Tool::Pen);
        Cells c(2, 1, 5);
        map->paste(c);
        QCOMPARE(ed.tool(), Tool::Select);
        QCOMPARE(map->selection(), QRect(0, 0, 2, 1));
        QVERIFY(m == before);
        drag(map, cell(0, 0), cell(11, 7));
        map->commit();
        QCOMPARE(m.at(11, 7), uint16_t(5));
        QCOMPARE(m.at(0, 0), uint16_t(0));
        QCOMPARE(map->selection(), QRect(11, 7, 1, 1));     /* lo que quedó dentro */
        ed.undo();
        QVERIFY(m == before);
        /* Pegar y arrepentirse: nada, y sin paso que deshacer. */
        int steps = 0;
        while (ed.canUndo()) {
            ed.undo();
            steps++;
        }
        for (int i = 0; i < steps; i++)
            ed.redo();
        map->paste(c);
        map->discard();
        QVERIFY(m == before);
        /* Cambiar de herramienta deja lo pegado donde está. */
        map->paste(c);
        ed.setTool(Tool::Pen);
        QCOMPARE(m.at(0, 0), uint16_t(5));
        QCOMPARE(m.at(1, 0), uint16_t(5));
        /* Vaciar lo seleccionado, y todo. */
        ed.setTool(Tool::Select);
        QVERIFY(map->hasSelection());           /* lo pegado queda seleccionado */
        drag(map, cell(6, 6), cell(6, 6));      /* un clic fuera quita la selección */
        QVERIFY(!map->hasSelection());
        drag(map, cell(0, 0), cell(1, 1));
        map->erase();
        QCOMPARE(m.at(0, 0), uint16_t(0));
        QCOMPARE(m.at(1, 1), uint16_t(0));
        QCOMPARE(m.at(2, 1), uint16_t(2));
        map->selectAll();
        QCOMPARE(map->selection(), QRect(0, 0, 12, 8));
        map->erase();
        QCOMPARE(m.at(2, 1), uint16_t(0));
        gfx::Map empty = m;
        map->erase();                           /* vaciar lo vacío no cuenta */
        ed.undo();
        QCOMPARE(m.at(2, 1), uint16_t(2));
        QVERIFY(!(m == empty));
        /* Si el mapa encoge, la selección que no cabe se va. */
        map->selectAll();
        ed.begin();
        m = gfx::resizedMap(m, 6, 4);
        ed.changed();
        QVERIFY(!map->hasSelection());

        /* Para el portapapeles, y de vuelta. */
        Cells k(3, 2);
        for (size_t i = 0; i < k.v.size(); i++)
            k.v[i] = uint16_t(0x8000 | (i * 257));
        int side = 0;
        QVERIFY(cellsFromBytes(cellsToBytes(k, 16), &side) == k);
        QCOMPARE(side, 16);
        QVERIFY(cellsFromBytes(cellsToBytes(k, 16).chopped(1), &side).empty());
        QVERIFY(cellsFromBytes(QByteArray("hola"), &side).empty());
        QVERIFY(cellsFromBytes(QByteArray(), &side).empty());
    }

    /* Defecto corregido: lo pegado y sin dejar se quedaba en el objeto que
     * se elegía después, y no en el suyo. */
    void floatingStaysHome()
    {
        QScrollArea a2;
        MapCanvas *map = mapFixture(a2);
        map->paste(Cells(2, 2, 4));
        ed.select(2);                           /* otro mapa */
        QCOMPARE(ed.doc().maps[1].at(1, 1), uint16_t(4));
        QCOMPARE(ed.doc().maps[2].at(1, 1), uint16_t(0));
        QVERIFY(!map->hasSelection());

        gfx::Document doc;
        doc.sprites[0] = gfx::Image(16, 16, gfx::TRANSP);
        doc.sprites[1] = gfx::Image(16, 16, gfx::TRANSP);
        ed.setDocument(doc, QString());
        ed.select(Section::Sprites, 0);
        pixel->setZoom(8);
        pixel->paste(gfx::Image(2, 2, 2));
        ed.select(1);
        QCOMPARE(ed.doc().sprites[0].at(1, 1), 2);
        QCOMPARE(ed.doc().sprites[1].at(1, 1), int(gfx::TRANSP));
        QVERIFY(!pixel->hasSelection());
    }

    /* La guía de pantallas, los tiles que no se usan y cambiar un tile por otro. */
    void mapGuideAndTiles()
    {
        QScrollArea a2;
        MapCanvas *map = mapFixture(a2);
        gfx::Map &m = ed.doc().maps[1];
        /* De salida, la pantalla de la máquina; y no se apunta. */
        QCOMPARE(ed.guide(1), QSize(32, 24));
        QCOMPARE(Editor::defaultGuide(16), QSize(16, 12));
        QVERIFY(ed.guidesText().isEmpty());
        ed.setGuide(1, QSize(5, 3));
        ed.setGuide(2, QSize(16, 11));
        QCOMPARE(ed.guidesText(), QStringLiteral("1:5,3;2:16,11"));
        ed.setGuide(2, QSize(32, 24));          /* la de salida otra vez */
        QCOMPARE(ed.guidesText(), QStringLiteral("1:5,3"));
        ed.setGuide(1, QSize(0, 3));            /* una que no vale */
        QCOMPARE(ed.guide(1), QSize(5, 3));
        /* En el lienzo: una línea cada 5 celdas a lo ancho y cada 3 a lo alto. */
        ed.setGuides(false);
        QImage plain = map->grab().toImage();
        ed.setGuides(true);
        QImage shot = map->grab().toImage();
        const QColor yellow(0xFF, 0xD7, 0x00);
        QCOMPARE(shot.pixelColor(8 + 5 * 16, 20), yellow);
        QCOMPARE(shot.pixelColor(8 + 10 * 16, 20), yellow);
        QCOMPARE(shot.pixelColor(20, 8 + 3 * 16), yellow);
        QCOMPARE(shot.pixelColor(20, 8 + 6 * 16), yellow);
        QCOMPARE(shot.pixelColor(8 + 4 * 16, 20), plain.pixelColor(8 + 4 * 16, 20));
        QCOMPARE(plain.pixelColor(8 + 5 * 16, 20), QColor(0, 0, 0));
        ed.setGuides(false);
        /* Como texto, y de vuelta; lo que no vale, fuera. */
        ed.setGuidesText(QStringLiteral("2:20,15;99:1,1;basura;3:0,4;1:7,x"));
        QCOMPARE(ed.guidesText(), QStringLiteral("2:20,15"));
        QCOMPARE(ed.guide(1), QSize(32, 24));

        /* Cuántas celdas usan cada tile, entre todos los mapas de sus tiles. */
        gfx::Map &other = ed.doc().maps[2];
        m.set(0, 0, 1);
        m.set(1, 0, 1 | gfx::CELL_FLIP_H);
        m.set(2, 0, 3);
        other.set(0, 0, 1);
        other.set(5, 5, 9);                     /* un tile que no existe: no se cuenta */
        ed.doc().maps[3] = other;
        ed.doc().maps[3].tile = 16;             /* de otros tiles: tampoco */
        std::vector<int> uses = ed.tileUses(8);
        QCOMPARE(int(uses.size()), 6);
        QCOMPARE(uses[0], 96 * 2 - 5);
        QCOMPARE(uses[1], 3);
        QCOMPARE(uses[2], 0);
        QCOMPARE(uses[3], 1);
        /* Cambiar un tile por otro: cada celda conserva sus atributos. */
        QCOMPARE(ed.replaceTile(1, 4, false), 2);
        QCOMPARE(m.at(0, 0), uint16_t(4));
        QCOMPARE(m.at(1, 0), uint16_t(4 | gfx::CELL_FLIP_H));
        QCOMPARE(m.at(2, 0), uint16_t(3));
        QCOMPARE(other.at(0, 0), uint16_t(1));  /* el otro mapa, no */
        ed.undo();
        QCOMPARE(m.at(1, 0), uint16_t(1 | gfx::CELL_FLIP_H));
        QCOMPARE(ed.replaceTile(1, 4, true), 3);        /* en todos los de sus tiles */
        QCOMPARE(other.at(0, 0), uint16_t(4));
        QCOMPARE(ed.doc().maps[3].at(0, 0), uint16_t(1));
        ed.undo();
        bool could = ed.canUndo();
        QCOMPARE(ed.replaceTile(2, 5, true), 0);        /* uno que no usa nadie: nada */
        QCOMPARE(ed.replaceTile(3, 3, true), 0);
        QCOMPARE(ed.canUndo(), could);

        /* Otro documento: sin guías propias y sin sello. */
        ed.setGuide(1, QSize(5, 3));
        ed.setStamp(Cells(2, 2, 1));
        ed.setDocument(gfx::Document(), QString());
        QVERIFY(ed.guidesText().isEmpty());
        QVERIFY(!ed.hasStamp());
    }

    /* Para mirarlo, que no comprueba nada: con ZXV_GFX_SHOTS=FICHERO.gfx y
     * ZXV_GFX_SHOTS_DIR=CARPETA guarda el lienzo del mapa 0 de ese fichero
     * con la guía, un sello bajo el puntero y un trozo que se mueve. */
    void mapShots()
    {
        QString file = qEnvironmentVariable("ZXV_GFX_SHOTS"), dir = qEnvironmentVariable("ZXV_GFX_SHOTS_DIR");
        if (file.isEmpty() || dir.isEmpty())
            return;
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QByteArray raw = f.readAll();
        gfx::Document doc;
        QCOMPARE(doc.load(std::vector<uint8_t>(raw.begin(), raw.end())), 0);
        ed.setDocument(doc, QString());
        ed.select(Section::Maps, 0);
        gfx::Map &m = ed.doc().maps[0];
        QVERIFY(!m.empty());
        QScrollArea a2;
        auto *map = new MapCanvas(&ed);
        a2.setWidget(map);
        a2.resize(m.w * m.tile * 2 + 40, m.h * m.tile * 2 + 40);
        a2.show();
        map->setZoom(2);
        int cs = m.tile * 2;
        auto at = [cs](int x, int y) { return QPoint(8 + x * cs + cs / 2, 8 + y * cs + cs / 2); };
        ed.setGuide(0, QSize(16, 11));
        ed.setGuides(true);
        ed.setTool(Tool::Pick);
        drag(map, at(5, 14), at(9, 16));
        ed.setTool(Tool::Pen);
        hoverAt(map, at(26, 25));
        map->grab().save(dir + "/mapa-sello.png");
        ed.setTool(Tool::FilledRect);
        QTest::mousePress(map, Qt::LeftButton, Qt::NoModifier, at(18, 24));
        QMouseEvent move(QEvent::MouseMove, at(29, 30), map->mapToGlobal(at(29, 30)), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(map, &move);
        map->grab().save(dir + "/mapa-caja.png");
        QTest::mouseRelease(map, Qt::LeftButton, Qt::NoModifier, at(29, 30));
        ed.undo();
        ed.setTool(Tool::Select);
        drag(map, at(18, 13), at(29, 19));
        map->grab().save(dir + "/mapa-seleccion.png");
        drag(map, at(20, 15), at(24, 26));
        map->flip(true);
        map->grab().save(dir + "/mapa-movido.png");
        map->discard();
    }

    /* Para mirarlo, que no comprueba nada: con ZXV_GFX_SHOTS=FICHERO.gfx,
     * ZXV_GFX_SHOTS_DIR=CARPETA y ZXV_GFX_SHOTS_REF=IMAGEN guarda el lienzo
     * del sprite 7 de ese fichero con el pincel de 2 y la simetría bajo el
     * puntero, con la imagen de referencia encima y con un trazo ya hecho. */
    void drawShots()
    {
        QString file = qEnvironmentVariable("ZXV_GFX_SHOTS"), dir = qEnvironmentVariable("ZXV_GFX_SHOTS_DIR");
        QString ref = qEnvironmentVariable("ZXV_GFX_SHOTS_REF");
        if (file.isEmpty() || dir.isEmpty() || ref.isEmpty())
            return;
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QByteArray raw = f.readAll();
        gfx::Document doc;
        QCOMPARE(doc.load(std::vector<uint8_t>(raw.begin(), raw.end())), 0);
        ed.setDocument(doc, QString());
        ed.select(Section::Sprites, 7);
        gfx::Image *im = ed.image();
        QVERIFY(im);
        const int z = 32;
        area.resize(im->w * z + 40, im->h * z + 40);
        pixel->setZoom(z);
        auto at = [z](int x, int y) { return QPoint(8 + x * z + z / 2, 8 + y * z + z / 2); };
        auto hover = [this](QPoint p) {
            QMouseEvent move(QEvent::MouseMove, p, pixel->mapToGlobal(p), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(pixel, &move);
        };
        ed.setTool(Tool::Pen);
        ed.setColor(0, 2);
        ed.setBrush(2);
        ed.setSymmetry(Editor::SYM_H);
        hover(at(2, 1));
        pixel->grab().save(dir + "/dibujo-pincel.png");
        ed.setReference(ref);
        pixel->grab().save(dir + "/dibujo-referencia.png");
        drag(pixel, at(1, 0), at(4, 2));
        hover(at(4, 2));
        pixel->grab().save(dir + "/dibujo-trazo.png");
        ed.undo();
        ed.setReference(QString());
        ed.setBrush(1);
        ed.setSymmetry(0);
        area.resize(400, 400);
    }

    /* Las animaciones (D265): grupos de sprites seguidos, del editor. */
    void animations()
    {
        gfx::Document doc;
        for (int i : { 2, 3, 4, 6, 7 })
            doc.sprites[i] = gfx::Image(8, 8, gfx::TRANSP);
        ed.setDocument(doc, QString());
        QVERIFY(ed.animations().empty());
        ed.select(Section::Sprites, 2);
        QVERIFY(!ed.animation());
        ed.addAnimation(2);                 /* los que le siguen, hasta el hueco */
        QCOMPARE(int(ed.animations().size()), 1);
        QCOMPARE(ed.animations()[0].first, 2);
        QCOMPARE(ed.animations()[0].count, 3);
        QVERIFY(ed.animation());
        ed.addAnimation(3);                 /* ya está en una: nada */
        QCOMPARE(int(ed.animations().size()), 1);
        ed.addAnimation(6);
        QCOMPARE(ed.animations()[1].count, 2);
        QCOMPARE(ed.animationAt(4), 0);
        QCOMPARE(ed.animationAt(5), -1);
        QCOMPARE(ed.animationAt(7), 1);
        /* Los fotogramas: dentro da la vuelta; fuera, el de al lado. */
        ed.select(4);
        ed.stepFrame(1);
        QCOMPARE(ed.index(), 2);
        ed.stepFrame(-1);
        QCOMPARE(ed.index(), 4);
        ed.select(5);
        ed.stepFrame(1);
        QCOMPARE(ed.index(), 6);
        /* Cuántos caben: hasta la siguiente animación; y no se pisan. */
        QCOMPARE(ed.maxFrames(0), 4);
        ed.setAnimation(0, 9, 5);
        QCOMPARE(ed.animations()[0].count, 4);
        QCOMPARE(ed.animations()[0].delay, 5);
        QCOMPARE(ed.maxFrames(1), gfx::SPRITES - 6);
        /* Como texto, para los ajustes, y de vuelta; lo que se pisa o no cabe, fuera. */
        QCOMPARE(ed.animationsText(), QStringLiteral("2,4,5;6,2,8"));
        ed.setAnimations(Editor::animationsFromText(QStringLiteral("10,3,6;11,2,6;basura;300,2,6;20,500,99")));
        QCOMPARE(ed.animationsText(), QStringLiteral("10,3,6;20,236,60"));
        ed.removeAnimation(0);
        QCOMPARE(ed.animationsText(), QStringLiteral("20,236,60"));
        /* Otro documento, sin animaciones. */
        ed.setDocument(doc, QString());
        QVERIFY(ed.animations().empty());
    }

    /* Duplicar un fotograma: en el siguiente si está libre; si no, abriendo
     * hueco (los de detrás cambian de número, y sus animaciones con ellos). */
    void duplicate()
    {
        gfx::Document doc;
        for (int i : { 2, 3, 4, 6, 7 }) {
            doc.sprites[i] = gfx::Image(4, 4, gfx::TRANSP);
            doc.sprites[i].set(0, 0, i);    /* para reconocerlo */
        }
        ed.setDocument(doc, QString());
        ed.select(Section::Sprites, 1);
        QCOMPARE(ed.duplicateGap(), -1);    /* no hay nada que duplicar */
        QVERIFY(!ed.duplicateFrame());
        ed.addAnimation(2);                 /* 2, 3, 4 */
        ed.addAnimation(6);                 /* 6, 7 */
        /* El último de la animación: el 5 está libre. */
        ed.select(4);
        QCOMPARE(ed.duplicateGap(), 5);
        QVERIFY(ed.duplicateFrame());
        QCOMPARE(ed.index(), 5);
        QCOMPARE(ed.doc().sprites[5].at(0, 0), 4);
        QCOMPARE(ed.animationsText(), QStringLiteral("2,4,8;6,2,8"));
        /* Uno de en medio: no hay hueco hasta el 8, así que del 4 al 7 suben uno. */
        ed.select(3);
        QCOMPARE(ed.duplicateGap(), 8);
        QVERIFY(ed.duplicateFrame());
        QCOMPARE(ed.index(), 4);
        for (int i = 2; i <= 8; i++)
            QCOMPARE(ed.doc().sprites[i].at(0, 0), (std::array<int, 9>{ 0, 0, 2, 3, 3, 4, 4, 6, 7 })[size_t(i)]);
        QVERIFY(ed.doc().sprites[9].empty());
        QCOMPARE(ed.animationsText(), QStringLiteral("2,5,8;7,2,8"));
        /* Deshacer devuelve los sprites y las animaciones. */
        ed.undo();
        QCOMPARE(ed.doc().sprites[4].at(0, 0), 4);
        QCOMPARE(ed.doc().sprites[7].at(0, 0), 7);
        QVERIFY(ed.doc().sprites[8].empty());
        QCOMPARE(ed.animationsText(), QStringLiteral("2,4,8;6,2,8"));
        ed.redo();
        QCOMPARE(ed.animationsText(), QStringLiteral("2,5,8;7,2,8"));
        /* Sin sitio: todos ocupados hasta el final. */
        for (int i = 0; i < gfx::SPRITES; i++)
            ed.doc().sprites[i] = gfx::Image(2, 2, gfx::TRANSP);
        ed.select(100);
        QCOMPARE(ed.duplicateGap(), -1);
        QVERIFY(!ed.duplicateFrame());
    }

    /* El papel cebolla y la animación en marcha, en el lienzo. */
    void onionAndPlay()
    {
        gfx::Document doc;
        for (int i = 0; i < 3; i++)
            doc.sprites[i] = gfx::Image(16, 16, gfx::TRANSP);
        doc.sprites[0].set(2, 2, 2);            /* rojo */
        doc.sprites[2].set(5, 5, 4);            /* verde */
        ed.setDocument(doc, QString());
        ed.select(Section::Sprites, 1);         /* el de en medio, vacío */
        pixel->setZoom(8);
        ed.setOnion(false, false);
        QImage plain = pixel->grab().toImage();
        /* Sin animación, el papel cebolla no enseña nada. */
        ed.setOnion(true, true);
        QCOMPARE(pixel->grab().toImage(), plain);
        ed.addAnimation(0);
        QCOMPARE(ed.animations()[0].count, 3);
        int prev, next;
        ed.onionFrames(prev, next);
        QCOMPARE(prev, 0);
        QCOMPARE(next, 2);
        QImage shot = pixel->grab().toImage();
        QColor a = shot.pixelColor(at(2, 2)), b = shot.pixelColor(at(5, 5));
        QVERIFY(a != plain.pixelColor(at(2, 2)));       /* el anterior, calcado... */
        QVERIFY(a.blue() > plain.pixelColor(at(2, 2)).blue() - 60 && a.red() > a.green());   /* ...tenue y sin tapar */
        QVERIFY(b != plain.pixelColor(at(5, 5)));       /* y el siguiente */
        QCOMPARE(shot.pixelColor(at(9, 9)), plain.pixelColor(at(9, 9)));
        QCOMPARE(ed.doc().sprites[1].at(2, 2), int(gfx::TRANSP));    /* nada de eso está en el sprite */
        /* Solo el anterior. */
        ed.setOnion(true, false);
        shot = pixel->grab().toImage();
        QVERIFY(shot.pixelColor(at(2, 2)) != plain.pixelColor(at(2, 2)));
        QCOMPARE(shot.pixelColor(at(5, 5)), plain.pixelColor(at(5, 5)));
        /* En el primero, el anterior es el último (da la vuelta). */
        ed.select(0);
        ed.onionFrames(prev, next);
        QCOMPARE(prev, 2);
        QCOMPARE(next, -1);
        ed.setOnion(false, false);

        /* En marcha: el lienzo enseña otro fotograma, con sus colores de
         * verdad, y un clic la para sin pintar. */
        ed.select(1);
        ed.setPlaying(2);
        shot = pixel->grab().toImage();
        QCOMPARE(shot.pixelColor(at(5, 5)), QColor(0x00, 0xD7, 0x00));
        ed.setTool(Tool::Pen);
        ed.setColor(0, 3);
        QTest::mouseClick(pixel, Qt::LeftButton, Qt::NoModifier, at(9, 9));
        QCOMPARE(ed.playing(), -1);
        QCOMPARE(ed.doc().sprites[1].at(9, 9), int(gfx::TRANSP));
        QCOMPARE(pixel->grab().toImage(), plain);
        /* Elegir otro sprite también la para. */
        ed.setPlaying(2);
        ed.select(0);
        QCOMPARE(ed.playing(), -1);
    }
};

QTEST_MAIN(CanvasTest)
#include "canvas_test.moc"
