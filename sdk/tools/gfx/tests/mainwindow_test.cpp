/*
 * mainwindow_test.cpp - La ventana de zxv-gfx manejada desde sus órdenes
 * (las del menú, buscadas por su tecla) y con el ratón de QTest, sin
 * pantalla: lo que no está en los lienzos sino en la ventana. De los mapas
 * (D266), copiar, cortar y pegar celdas por el portapapeles, Esc, espejar,
 * vaciar, cambiar un tile por otro, las herramientas que valen y los tiles
 * tachados; y lo que el editor recuerda de cada fichero en sus ajustes: la
 * guía de pantallas y las animaciones (D265). Del dibujo (D268), el pincel y
 * la simetría de la barra, cambiar un color y la imagen de referencia. Y el
 * aspecto (D269): el tema oscuro de salida, el claro, y que se recuerda.
 */
#include <QAction>
#include <QClipboard>
#include <QDialog>
#include <QFile>
#include <QListWidget>
#include <QMimeData>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolBar>
#include <QtTest>

#include "../canvas.h"
#include "../mainwindow.h"
#include "../panels.h"
#include "theme.h"

class MainWindowTest : public QObject
{
    Q_OBJECT

    QTemporaryDir tmp;
    QString file;

    static QAction *act(MainWindow &w, const QKeySequence &key)
    {
        for (QAction *a : w.findChildren<QAction *>())
            if (a->shortcut() == key)
                return a;
        return nullptr;
    }
    static void run(MainWindow &w, const QKeySequence &key)
    {
        QAction *a = act(w, key);
        QVERIFY2(a, qPrintable(key.toString()));
        QVERIFY2(a->isEnabled(), qPrintable(key.toString()));
        a->trigger();
    }
    static QPoint cell(int x, int y) { return QPoint(8 + x * 16 + 8, 8 + y * 16 + 8); }
    static void drag(QWidget *w, QPoint a, QPoint b)
    {
        QTest::mousePress(w, Qt::LeftButton, Qt::NoModifier, a);
        QMouseEvent move(QEvent::MouseMove, b, w->mapToGlobal(b), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(w, &move);
        QTest::mouseRelease(w, Qt::LeftButton, Qt::NoModifier, b);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(tmp.isValid());
        qputenv("ZXV_HOME", tmp.path().toLocal8Bit());     /* los ajustes, aquí */
        /* Un fichero con seis tiles de 8, uno de 16, dos mapas de tiles de
         * 8 y uno de 16, y tres sprites seguidos. */
        gfx::Document doc;
        for (int c = 0; c < 6; c++)
            doc.tiles8.push_back(gfx::Image(8, 8, c));
        doc.tiles16.push_back(gfx::Image(16, 16, 3));
        for (int i : { 1, 2, 3 }) {
            doc.maps[i].w = 12;
            doc.maps[i].h = 8;
            doc.maps[i].cells.assign(96, 0);
        }
        doc.maps[3].tile = 16;
        doc.maps[1].set(1, 1, 1);
        doc.maps[1].set(2, 1, 2 | gfx::CELL_FLIP_H);
        doc.maps[1].set(1, 2, 3);
        doc.maps[1].set(2, 2, 1);
        for (int i : { 4, 5, 6 })
            doc.sprites[i] = gfx::Image(8, 8, gfx::TRANSP);
        std::vector<uint8_t> raw = doc.save();
        file = tmp.filePath("prueba.gfx");
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(reinterpret_cast<const char *>(raw.data()), qint64(raw.size()));
    }

    void maps()
    {
        MainWindow w;
        QVERIFY(w.open(file));
        w.resize(1100, 760);
        w.show();
        w.showSection(Section::Maps);
        auto *ed = w.findChild<Editor *>();
        auto *map = w.findChild<MapCanvas *>();
        QVERIFY(ed && map);
        /* Al elegir un mapa la ventana lo pone entero a la vista: aquí, a 2x. */
        auto choose = [&w, map](int i) {
            w.selectObject(i);
            map->setZoom(2);
        };
        choose(1);
        gfx::Map &m1 = ed->doc().maps[1], &m2 = ed->doc().maps[2], &m3 = ed->doc().maps[3];
        const gfx::Map before = m1;
        const uint16_t FH = gfx::CELL_FLIP_H;

        /* Las herramientas de los mapas: seleccionar sí, la línea no; y
         * «Coger» dice lo que coge aquí. */
        QVERIFY(act(w, QKeySequence("S"))->isEnabled());
        QVERIFY(act(w, QKeySequence("K"))->isEnabled());
        QVERIFY(!act(w, QKeySequence("L"))->isEnabled());
        QVERIFY(act(w, QKeySequence("K"))->text().contains("tile"));
        QVERIFY(!act(w, QKeySequence("]"))->isEnabled());      /* girar, en los mapas no */

        /* Copiar un trozo: al portapapeles como celdas y como imagen. */
        run(w, QKeySequence("S"));
        QCOMPARE(ed->tool(), Tool::Select);
        drag(map, cell(1, 1), cell(2, 2));
        QCOMPARE(map->selection(), QRect(1, 1, 2, 2));
        run(w, QKeySequence::Copy);
        const QMimeData *mime = QApplication::clipboard()->mimeData();
        QVERIFY(mime->hasFormat("application/x-zxv-gfx-cells"));
        QVERIFY(mime->hasImage());
        QCOMPARE(qvariant_cast<QImage>(mime->imageData()).size(), QSize(16, 16));
        QVERIFY(w.statusBar()->currentMessage().contains("2 x 2"));
        QVERIFY(m1 == before);
        /* Pegarlo en otro mapa: flotante, y Enter lo deja. */
        choose(2);
        run(w, QKeySequence::Paste);
        QVERIFY(map->hasSelection());
        QPoint at = map->selection().topLeft();
        QCOMPARE(m2.at(at.x(), at.y()), uint16_t(0));
        run(w, QKeySequence(Qt::Key_Return));
        QCOMPARE(m2.at(at.x(), at.y()), uint16_t(1));
        QCOMPARE(m2.at(at.x() + 1, at.y()), uint16_t(2 | FH));
        QCOMPARE(m2.at(at.x(), at.y() + 1), uint16_t(3));
        QVERIFY(m1 == before);
        /* Pegar y Esc: nada. */
        const gfx::Map pasted = m2;
        run(w, QKeySequence::Paste);
        run(w, QKeySequence(Qt::Key_Escape));
        QVERIFY(!map->hasSelection());
        QVERIFY(m2 == pasted);
        /* En un mapa con tiles de otro tamaño no se pega, y se dice. */
        choose(3);
        const gfx::Map other = m3;
        run(w, QKeySequence::Paste);
        QVERIFY(!map->hasSelection());
        QVERIFY(m3 == other);
        QVERIFY(w.statusBar()->currentMessage().contains("16"));
        /* Ni lo que no son celdas. */
        choose(2);
        QApplication::clipboard()->setText("hola");
        run(w, QKeySequence::Paste);
        QVERIFY(!map->hasSelection());
        QVERIFY(m2 == pasted);

        /* Cortar: se lo lleva; deshacer lo devuelve. */
        choose(1);
        run(w, QKeySequence("S"));
        drag(map, cell(1, 1), cell(2, 2));
        run(w, QKeySequence::Cut);
        QCOMPARE(m1.at(1, 1), uint16_t(0));
        QCOMPARE(m1.at(2, 2), uint16_t(0));
        QVERIFY(QApplication::clipboard()->mimeData()->hasFormat("application/x-zxv-gfx-cells"));
        run(w, QKeySequence::Undo);
        QVERIFY(m1 == before);
        /* Espejar lo seleccionado con H, y dejarlo. */
        map->clearSelection();
        drag(map, cell(1, 1), cell(2, 1));
        run(w, QKeySequence("H"));
        run(w, QKeySequence(Qt::Key_Return));
        QCOMPARE(m1.at(1, 1), uint16_t(2));     /* el espejado deja de estarlo */
        QCOMPARE(m1.at(2, 1), uint16_t(1 | FH));
        run(w, QKeySequence::Undo);
        QVERIFY(m1 == before);
        /* Vaciar lo seleccionado; seleccionar todo pone la herramienta. */
        map->clearSelection();
        drag(map, cell(1, 1), cell(1, 1));
        drag(map, cell(1, 2), cell(2, 2));
        run(w, QKeySequence::Delete);
        QCOMPARE(m1.at(1, 2), uint16_t(0));
        QCOMPARE(m1.at(1, 1), uint16_t(1));
        run(w, QKeySequence::Undo);
        run(w, QKeySequence("P"));
        run(w, QKeySequence::SelectAll);
        QCOMPARE(ed->tool(), Tool::Select);
        QCOMPARE(map->selection(), QRect(0, 0, 12, 8));
        /* Esc: primero la selección; sin ella, el sello. */
        ed->setStamp(Cells(2, 2, 1));
        run(w, QKeySequence(Qt::Key_Escape));
        QVERIFY(!map->hasSelection());
        QVERIFY(ed->hasStamp());
        run(w, QKeySequence(Qt::Key_Escape));
        QVERIFY(!ed->hasStamp());
        QVERIFY(m1 == before);

        /* Los tiles que no usa ningún mapa, dichos en el panel. */
        auto *picker = w.findChild<TilePicker *>();
        QVERIFY(picker);
        auto *list = picker->findChild<QListWidget *>();
        QVERIFY(list);
        QTRY_COMPARE(list->count(), 6);
        QTRY_VERIFY(list->item(4)->toolTip().contains("ning"));     /* el 4 y el 5, nadie */
        QVERIFY(list->item(5)->toolTip().contains("ning"));
        QVERIFY(!list->item(1)->toolTip().contains("ning"));
        QVERIFY(list->item(1)->toolTip().contains("4"));            /* dos en el mapa 1 y dos en el 2 */

        /* Cambiar un tile por otro, con su diálogo. */
        QAction *replace = nullptr;
        for (QAction *a : w.findChildren<QAction *>())
            if (a->text().contains("tile por"))
                replace = a;
        QVERIFY(replace && replace->isEnabled());
        bool seen = false;
        QTimer::singleShot(0, &w, [&seen] {
            auto *dlg = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            if (!dlg)
                return;
            QList<QSpinBox *> spins = dlg->findChildren<QSpinBox *>();
            if (spins.size() != 2)
                return;
            spins[0]->setValue(1);
            spins[1]->setValue(4);
            seen = true;
            dlg->accept();
        });
        replace->trigger();
        QVERIFY(seen);
        QCOMPARE(m1.at(1, 1), uint16_t(4));
        QCOMPARE(m1.at(2, 2), uint16_t(4));
        QCOMPARE(m1.at(2, 1), uint16_t(2 | FH));
        QVERIFY(m2 == pasted);                  /* «en este mapa»: el otro, no */
        QVERIFY(w.statusBar()->currentMessage().contains("2"));
        run(w, QKeySequence::Undo);
        QVERIFY(m1 == before);

        /* La guía de pantallas: se enciende en Ver, y su medida se pone en Propiedades. */
        QAction *guides = act(w, QKeySequence("Shift+G"));
        QVERIFY(guides && guides->isCheckable() && !guides->isChecked());
        guides->trigger();
        QVERIFY(ed->guides());
        guides->trigger();
        QVERIFY(!ed->guides());
        ed->setGuide(1, QSize(16, 11));
        ed->select(Section::Sprites, 4);
        ed->addAnimation(4);
        ed->setAnimation(0, 3, 5);
        /* Y fuera de los mapas, sus órdenes no valen. */
        QVERIFY(!guides->isEnabled());
        QVERIFY(!replace->isEnabled());
        QVERIFY(act(w, QKeySequence("L"))->isEnabled());
        QVERIFY(!act(w, QKeySequence("K"))->text().contains("tile"));
    }

    /* El dibujo (D268): la barra, las teclas y las órdenes. */
    void drawing()
    {
        MainWindow w;
        QVERIFY(w.open(file));
        w.resize(1100, 760);
        w.show();
        w.showSection(Section::Sprites);
        w.selectObject(4);
        auto *ed = w.findChild<Editor *>();
        auto *pixel = w.findChild<PixelCanvas *>();
        auto *bar = w.findChild<QToolBar *>();
        QVERIFY(ed && pixel && bar);
        auto *brush = bar->findChild<QSpinBox *>();
        QVERIFY(brush);
        /* El pincel, en la barra, en los dos sentidos. */
        QCOMPARE(brush->value(), 1);
        QCOMPARE(brush->maximum(), int(Editor::MAX_BRUSH));
        brush->setValue(4);
        QCOMPARE(ed->brush(), 4);
        ed->setBrush(2);
        QCOMPARE(brush->value(), 2);
        /* La simetría: M y Mayús+M, cada una la suya. */
        QAction *symH = act(w, QKeySequence("M")), *symV = act(w, QKeySequence("Shift+M"));
        QVERIFY(symH && symV && symH->isCheckable() && !symH->isChecked());
        symH->trigger();
        QCOMPARE(ed->symmetry(), int(Editor::SYM_H));
        QVERIFY(symH->isChecked() && !symV->isChecked());
        symV->trigger();
        QCOMPARE(ed->symmetry(), int(Editor::SYM_H | Editor::SYM_V));
        symH->trigger();
        QCOMPARE(ed->symmetry(), int(Editor::SYM_V));
        QVERIFY(!symH->isChecked() && symV->isChecked());
        symV->trigger();
        QCOMPARE(ed->symmetry(), 0);

        /* Cambiar el color izquierdo por el derecho, con Ctrl+H. */
        gfx::Image &im = ed->doc().sprites[4];
        im.set(1, 1, 2);
        im.set(5, 5, 2);
        im.set(6, 6, 3);
        ed->setColor(0, 2);
        ed->setColor(1, 6);
        run(w, QKeySequence("Ctrl+H"));
        QCOMPARE(im.at(1, 1), 6);
        QCOMPARE(im.at(5, 5), 6);
        QCOMPARE(im.at(6, 6), 3);
        QVERIFY(w.statusBar()->currentMessage().contains("2"));
        run(w, QKeySequence::Undo);
        QCOMPARE(im.at(1, 1), 2);
        ed->setColor(0, 7);
        run(w, QKeySequence("Ctrl+H"));         /* uno que no hay: se dice, y nada */
        QVERIFY(w.statusBar()->currentMessage().contains("7"));
        QCOMPARE(im.at(1, 1), 2);
        ed->setColor(1, 7);
        run(w, QKeySequence("Ctrl+H"));         /* los dos iguales */
        QVERIFY(!w.statusBar()->currentMessage().isEmpty());

        /* La imagen de referencia: verla con T; quitarla solo si la hay. */
        QAction *show = act(w, QKeySequence("T")), *clear = nullptr, *choose = nullptr;
        for (QAction *a : w.findChildren<QAction *>()) {
            QString text = a->text().remove(QLatin1Char('&'));      /* sin la marca de su letra */
            if (text.contains("Quitar la imagen"))
                clear = a;
            if (text.contains("referencia..."))
                choose = a;
        }
        QVERIFY(show && clear && choose);
        QVERIFY(show->isChecked() && ed->showReference());      /* de salida, se ve */
        QVERIFY(!clear->isEnabled());
        QString ref = tmp.filePath("calco.png");
        QImage img(8, 8, QImage::Format_RGB32);
        img.fill(QColor(0, 255, 0));
        QVERIFY(img.save(ref));
        ed->setReference(ref);
        QVERIFY(clear->isEnabled());
        show->trigger();
        QVERIFY(!ed->showReference());
        show->trigger();
        QVERIFY(ed->showReference());
        w.selectObject(5);                      /* otro sprite: sin la suya */
        QVERIFY(!clear->isEnabled());
        w.selectObject(4);
        QVERIFY(clear->isEnabled());

        /* En los mapas, nada de esto vale. */
        w.showSection(Section::Maps);
        QVERIFY(!brush->isEnabled());
        QVERIFY(!symH->isEnabled() && !symV->isEnabled());
        QVERIFY(!act(w, QKeySequence("Ctrl+H"))->isEnabled());
        QVERIFY(!show->isEnabled() && !clear->isEnabled() && !choose->isEnabled());
        w.showSection(Section::Tiles8);
        QVERIFY(brush->isEnabled() && symH->isEnabled() && choose->isEnabled());
    }

    /* El aspecto (D269): oscuro de salida, claro a elegir, y se recuerda. */
    void theme()
    {
        const QColor darkBack = QColor(0x3A, 0x3D, 0x44), lightBack = QColor(0x50, 0x50, 0x50);
        {
            MainWindow w;
            QVERIFY(w.open(file));
            w.resize(1100, 760);
            w.show();
            QAction *dark = nullptr, *light = nullptr;
            for (QAction *a : w.findChildren<QAction *>()) {
                QString text = a->text().remove(QLatin1Char('&'));
                if (text == "Oscuro")
                    dark = a;
                if (text == "Claro")
                    light = a;
            }
            QVERIFY(dark && light && dark->isCheckable());
            /* De salida, el oscuro: la paleta de los controles, los colores
             * propios y el trazo de los iconos, claro sobre oscuro. */
            QCOMPARE(currentTheme(), Theme::Dark);
            QVERIFY(dark->isChecked() && !light->isChecked());
            QVERIFY(QApplication::palette().color(QPalette::Window).lightness() < 80);
            QVERIFY(QApplication::palette().color(QPalette::WindowText).lightness() > 180);
            QCOMPARE(themeColors().back, darkBack);
            QVERIFY(themeColors().icon.lightness() > 180);
            QAction *pen = act(w, QKeySequence("P"));
            QVERIFY(pen && !pen->icon().isNull());
            auto ink = [](QAction *a) {     /* el punto más claro del icono, sin contar lo transparente */
                QImage im = a->icon().pixmap(48, 48).toImage();
                int best = 0;
                for (int y = 0; y < im.height(); y++)
                    for (int x = 0; x < im.width(); x++)
                        if (qAlpha(im.pixel(x, y)) > 200)
                            best = std::max(best, QColor(im.pixel(x, y)).lightness());
                return best;
            };
            QVERIFY(ink(act(w, QKeySequence("L"))) > 180);
            /* El lienzo se pinta con el fondo del tema. */
            w.showSection(Section::Sprites);
            w.selectObject(4);
            auto *pixel = w.findChild<PixelCanvas *>();
            QCOMPARE(pixel->grab().toImage().pixelColor(2, 2), darkBack);
            /* El claro: todo cambia a la vez, sin reiniciar. */
            light->trigger();
            QCOMPARE(currentTheme(), Theme::Light);
            QVERIFY(light->isChecked() && !dark->isChecked());
            QVERIFY(QApplication::palette().color(QPalette::Window).lightness() > 180);
            QCOMPARE(themeColors().back, lightBack);
            QVERIFY(ink(act(w, QKeySequence("L"))) < 80);
            QCOMPARE(pixel->grab().toImage().pixelColor(2, 2), lightBack);
        }
        {
            MainWindow w;                   /* otra ventana: se acuerda del claro */
            QCOMPARE(currentTheme(), Theme::Light);
            QAction *dark = nullptr;
            for (QAction *a : w.findChildren<QAction *>())
                if (a->text().remove(QLatin1Char('&')) == "Oscuro")
                    dark = a;
            QVERIFY(dark && !dark->isChecked());
            dark->trigger();                /* y de vuelta al de salida, para lo que viene detrás */
            QCOMPARE(currentTheme(), Theme::Dark);
        }
        MainWindow w;
        QCOMPARE(currentTheme(), Theme::Dark);
        /* Los nombres de los ajustes; lo que no se conoce, el oscuro. */
        QCOMPARE(themeName(Theme::Light), QStringLiteral("light"));
        QCOMPARE(themeFromName("light"), Theme::Light);
        QCOMPARE(themeFromName("dark"), Theme::Dark);
        QCOMPARE(themeFromName(""), Theme::Dark);
        QCOMPARE(themeFromName("otro"), Theme::Dark);
    }

    /* Lo que el editor recuerda de cada fichero: en otra ventana, sigue ahí. */
    void remembered()
    {
        MainWindow w;
        auto *ed = w.findChild<Editor *>();
        QVERIFY(ed->guidesText().isEmpty());
        QVERIFY(w.open(file));
        /* La imagen de referencia del sprite 4, la de la prueba de antes. */
        QCOMPARE(ed->referencesList(), QStringList{ "0,4," + tmp.filePath("calco.png") });
        QCOMPARE(ed->brush(), 1);               /* el pincel y la simetría no se recuerdan */
        QCOMPARE(ed->symmetry(), 0);
        QCOMPARE(ed->guide(1), QSize(16, 11));
        QCOMPARE(ed->guidesText(), QStringLiteral("1:16,11"));
        QCOMPARE(ed->animationsText(), QStringLiteral("4,3,5"));
        QVERIFY(!ed->modified());               /* y nada de eso es un cambio del fichero */
        /* El fichero, igual: no van en el .gfx. */
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QByteArray raw = f.readAll();
        gfx::Document doc;
        QCOMPARE(doc.load(std::vector<uint8_t>(raw.begin(), raw.end())), 0);
        QCOMPARE(doc.maps[1].at(1, 1), uint16_t(1));
        /* Quitarlas las quita también de los ajustes. */
        ed->setGuide(1, Editor::defaultGuide(8));
        ed->removeAnimation(0);
        ed->select(Section::Sprites, 4);
        ed->setReference(QString());
        MainWindow w2;
        QVERIFY(w2.open(file));
        QVERIFY(w2.findChild<Editor *>()->guidesText().isEmpty());
        QVERIFY(w2.findChild<Editor *>()->animationsText().isEmpty());
        QVERIFY(w2.findChild<Editor *>()->referencesList().isEmpty());
    }
};

QTEST_MAIN(MainWindowTest)
#include "mainwindow_test.moc"
