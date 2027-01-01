/*
 * view_test.cpp - Los editores de zxv-tracker con el teclado y el ratón de
 * QTest (sin pantalla): escribir notas y valores en el patrón (en los AY y
 * en las pistas de muestras), deshacer, copiar y pegar, transponer, y los
 * samples y los efectos.
 */
#include <QtTest>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>

#include <cstring>

#include "../channels.h"
#include "../midi.h"
#include "../editor.h"
#include "../ayresult.h"
#include "../aylist.h"
#include "../waveview.h"
#include "../instrview.h"

extern "C" {
#include "zxm_format.h"
}
#include "../lines.h"
#include "../patternview.h"

using namespace trk;

extern "C" {
extern const uint16_t pt3_notes[7][96];
}

class ViewTest : public QObject
{
    Q_OBJECT

    static void keys(QWidget *w, const char *text)
    {
        for (const char *p = text; *p; p++)
            QTest::keyClick(w, *p);
    }

private slots:
    /* Las ayudas para escribir en los patrones (D279): la envolvente
     * automática, interpolar, expandir y encoger, intercambiar dos pistas y
     * cambiar un instrumento por otro. Las columnas de un AY, por su número:
     * 0-3 la envolvente, 4-5 el ruido, y cada canal desde 6, 15 y 24: la
     * nota, el instrumento, la forma de la envolvente, el ornamento, el
     * volumen (+4) y el efecto. */
    void helpers()
    {
        Editor ed;
        PatternView pv(&ed);
        pv.resize(700, 500);
        pv.show();
        pv.setOctave(4);
        ed.setSample(3);
        QString said;
        connect(&pv, &PatternView::message, this, [&](const QString &m) { said = m; });
        const Pattern &pat = ed.tune().ayPatterns[0][0];
        auto go = [&](int row, int stop) {
            QTest::keyClick(&pv, Qt::Key_Escape);
            QTest::keyClick(&pv, Qt::Key_Home, Qt::ControlModifier);
            for (int i = 0; i < stop; i++)
                QTest::keyClick(&pv, Qt::Key_Right);
            for (int i = 0; i < row; i++)
                QTest::keyClick(&pv, Qt::Key_Down);
        };
        auto env = [](int note, int num, int den) { return (2 * pt3_notes[4][note] * num + 16 * den) / (32 * den); };

        /* La envolvente automática: con la forma puesta, al escribir la nota
         * sale el periodo (el del tono entre 16: la tabla 2 de la 3.6). */
        pv.setAutoEnv(true, 1, 1);
        go(0, 8);
        QTest::keyClick(&pv, Qt::Key_C);                /* la forma C, aún sin nota */
        QCOMPARE(pat.rows[0].ch[0].env, 12);
        QCOMPARE(pat.rows[0].envPeriod, -1);
        go(0, 6);
        QTest::keyClick(&pv, Qt::Key_Z);                /* C-4 */
        QCOMPARE(pat.rows[0].ch[0].note, 36);
        QVERIFY(env(36, 1, 1) > 0);
        QCOMPARE(pat.rows[0].envPeriod, env(36, 1, 1));
        QCOMPARE(pv.envelopeFor(0, 36), env(36, 1, 1));
        /* Al revés, la forma en una fila que ya tiene nota; con 2:1, el doble. */
        pv.setAutoEnv(true, 2, 1);
        go(1, 6);
        QTest::keyClick(&pv, Qt::Key_Z);
        QCOMPARE(pat.rows[1].envPeriod, -1);            /* sin forma, no toca nada */
        go(1, 8);
        QTest::keyClick(&pv, Qt::Key_C);
        QCOMPARE(pat.rows[1].envPeriod, env(36, 2, 1));
        /* Sin ella, nada. */
        pv.setAutoEnv(false, 1, 1);
        go(2, 8);
        QTest::keyClick(&pv, Qt::Key_C);
        go(2, 6);
        QTest::keyClick(&pv, Qt::Key_Z);
        QCOMPARE(pat.rows[2].envPeriod, -1);

        /* Transponer no cambia el periodo; recalcular, sí (con la proporción
         * de la barra, esté o no puesta la automática), y se deshace. */
        go(0, 6);
        QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.transpose(12);
        QCOMPARE(pat.rows[1].ch[0].note, 48);
        QCOMPARE(pat.rows[0].envPeriod, env(36, 1, 1));
        pv.recalcEnvelope();
        QCOMPARE(pat.rows[0].envPeriod, env(48, 1, 1));
        QCOMPARE(pat.rows[1].envPeriod, env(48, 1, 1));
        QVERIFY(said.contains("2"));
        ed.undo();
        QCOMPARE(pat.rows[1].envPeriod, env(36, 2, 1));
        ed.redo();

        /* Interpolar el volumen del canal B, de F en la fila 8 a 3 en la 12. */
        ed.beginGroup(0);
        ed.ayEdit(0).rows[8].ch[1].vol = 15;
        ed.ayEdit(0).rows[12].ch[1].vol = 3;
        ed.changed(Editor::AyPatternPart);
        go(8, 19);
        for (int i = 0; i < 4; i++)
            QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.interpolate();
        QCOMPARE(pat.rows[9].ch[1].vol, 12);
        QCOMPARE(pat.rows[10].ch[1].vol, 9);
        QCOMPARE(pat.rows[11].ch[1].vol, 6);
        QCOMPARE(pat.rows[12].ch[1].vol, 3);
        ed.undo();
        QCOMPARE(pat.rows[10].ch[1].vol, 0);
        ed.redo();
        QCOMPARE(pat.rows[10].ch[1].vol, 9);
        /* El periodo de la envolvente, hacia abajo. */
        ed.beginGroup(0);
        ed.ayEdit(0).rows[20].envPeriod = 0x100;
        ed.ayEdit(0).rows[24].envPeriod = 0x80;
        ed.changed(Editor::AyPatternPart);
        go(20, 0);
        for (int i = 0; i < 4; i++)
            QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.interpolate();
        QCOMPARE(pat.rows[21].envPeriod, 0xE0);
        QCOMPARE(pat.rows[23].envPeriod, 0xA0);
        /* Sin valor en un extremo, o en la columna de la nota, lo dice y no hace nada. */
        Pattern before = pat;
        said.clear();
        go(30, 19);
        for (int i = 0; i < 4; i++)
            QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.interpolate();
        QVERIFY(!said.isEmpty());
        said.clear();
        go(8, 15);
        for (int i = 0; i < 4; i++)
            QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.interpolate();
        QVERIFY(!said.isEmpty());
        said.clear();
        go(8, 19);
        QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.interpolate();                               /* dos filas: nada que rellenar */
        QVERIFY(!said.isEmpty());
        QVERIFY(pat == before);

        /* Expandir y encoger el canal C: tres notas en las filas 40 a 42; la
         * de en medio lleva envolvente, y su periodo va con ella. */
        ed.beginGroup(0);
        for (int i = 0; i < 3; i++)
            ed.ayEdit(0).rows[size_t(40 + i)].ch[2].note = 50 + i;
        ed.ayEdit(0).rows[41].ch[2].env = 12;
        ed.ayEdit(0).rows[41].envPeriod = 0x123;
        ed.changed(Editor::AyPatternPart);
        go(40, 24);
        QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        pv.expand();
        QCOMPARE(pat.rows[40].ch[2].note, 50);
        QCOMPARE(pat.rows[41].ch[2].note, int(NOTE_NONE));
        QCOMPARE(pat.rows[42].ch[2].note, 51);
        QCOMPARE(pat.rows[44].ch[2].note, 52);
        QCOMPARE(pat.rows[41].envPeriod, -1);
        QCOMPARE(pat.rows[42].envPeriod, 0x123);
        QCOMPARE(pat.rows[9].ch[1].vol, 12);            /* las demás pistas, como estaban */
        pv.shrink();                                    /* lo seleccionado: las filas 40 a 42 */
        QCOMPARE(pat.rows[40].ch[2].note, 50);
        QCOMPARE(pat.rows[41].ch[2].note, 51);
        QCOMPARE(pat.rows[41].envPeriod, 0x123);
        QCOMPARE(pat.rows[42].ch[2].note, int(NOTE_NONE));
        QCOMPARE(pat.rows[42].envPeriod, -1);
        QCOMPARE(pat.rows[44].ch[2].note, 52);          /* fuera de lo seleccionado */
        ed.undo();
        QCOMPARE(pat.rows[42].ch[2].note, 51);
        ed.redo();

        /* Intercambiar el canal C con el B, enteros; el cursor va detrás. */
        go(0, 24);
        pv.swapTrack(-1);
        QCOMPARE(pat.rows[40].ch[1].note, 50);
        QCOMPARE(pat.rows[41].ch[1].env, 12);
        QCOMPARE(pat.rows[41].envPeriod, 0x123);
        QCOMPARE(pat.rows[9].ch[2].vol, 12);
        QCOMPARE(pat.rows[9].ch[1].vol, 0);
        QCOMPARE(pv.channel(), 1);
        /* La envolvente y el ruido no se intercambian con un canal. */
        before = pat;
        said.clear();
        go(0, 6);
        pv.swapTrack(-1);
        QVERIFY(!said.isEmpty());
        QVERIFY(pat == before);
        pv.swapTrack(1);                                /* el A con el B */
        QCOMPARE(pat.rows[0].ch[1].note, 48);
        QCOMPARE(pat.rows[40].ch[0].note, 50);

        /* Cambiar el instrumento 3 por el 7: en la pista del cursor (ahora
         * el canal B, con las tres notas escritas) y en toda la canción. */
        QCOMPARE(pv.replaceInstrument(3, 7, PatternView::InTrack), 3);
        QCOMPARE(pat.rows[0].ch[1].sample, 7);
        QCOMPARE(pv.replaceInstrument(3, 7, PatternView::InTrack), 0);
        ed.undo();
        QCOMPARE(pat.rows[0].ch[1].sample, 3);
        QCOMPARE(pv.replaceInstrument(3, 9, PatternView::InSong), 3);
        QCOMPARE(pat.rows[2].ch[1].sample, 9);
    }

    /* Los instrumentos del AY y los ornamentos (D281): la lista dice lo que
     * tiene cada uno y cuántas notas lo usan; copiar y pegar, por su texto;
     * y traer los de otra canción a los huecos vacíos. */
    void ayInstruments()
    {
        Editor ed;
        Tune t = ed.tune();
        Sample drum = defaultSample();
        drum.lines.resize(5, drum.lines[0]);
        drum.lines[1].setNoiseOn(true);
        drum.loop = 3;
        t.ay[0].samples[4] = drum;
        t.ay[0].ornaments[2].offsets = { 0, 4, 7 };
        for (int r : { 0, 2, 4 })
            t.ayPatterns[0][0].rows[size_t(r)].ch[0].sample = 4;
        t.ayPatterns[0][0].rows[0].ch[1].orn = 2;
        ed.setTune(t, QString(), FORMAT_ZXM);

        AyList list(AyList::Samples);
        list.showBank(ed.tune(), 0, true);
        QCOMPARE(list.count(), SAMPLES - 1);            /* del 1 al V */
        QVERIFY(list.item(0)->text().startsWith("1"));
        QVERIFY(list.item(0)->text().contains("1 línea") && list.item(0)->text().contains("sin usar"));
        QString four = list.item(3)->text();
        QVERIFY(four.startsWith("4") && four.contains("5 líneas") && four.contains("vuelta 3") && four.contains("ruido"));
        QVERIFY(four.contains("3 notas"));
        QVERIFY(list.item(4)->text().contains("vacío"));
        QVERIFY(list.item(30)->text().startsWith("V"));
        QVERIFY(AyList::samplePixmap(drum).toImage() != AyList::samplePixmap(Sample()).toImage());
        QVERIFY(AyList::samplePixmap(drum).toImage() != AyList::samplePixmap(defaultSample()).toImage());
        list.showBank(ed.tune(), 0, true);              /* otra vez: las mismas filas */
        QCOMPARE(list.count(), SAMPLES - 1);

        AyList orns(AyList::Ornaments);
        orns.showBank(ed.tune(), 0, true);
        QCOMPARE(orns.count(), ORNAMENTS);              /* del 0 al F */
        QVERIFY(orns.item(2)->text().contains("0 4 7") && orns.item(2)->text().contains("1 nota"));
        QVERIFY(!orns.item(0)->text().contains("nota"));    /* el 0 no se cuenta */
        QVERIFY(orns.item(5)->text().contains("vacío"));

        /* Copiar el 4 y pegarlo en el 9: por su texto. Se deshace. */
        ed.setSample(4);
        std::string text = ayText(&ed, AyList::Samples);
        QVERIFY(QString::fromStdString(text).startsWith("[zxv-ay-instrument]"));
        ed.setSample(9);
        QCOMPARE(ayPutText(&ed, AyList::Samples, text), 0);
        QVERIFY(ed.bank().samples[9] == drum);
        ed.undo();
        QVERIFY(ed.bank().samples[9].lines.empty());
        /* Un ornamento no es un instrumento, ni un texto cualquiera: no cambia nada. */
        ed.setOrnament(2);
        QCOMPARE(ayPutText(&ed, AyList::Samples, ayText(&ed, AyList::Ornaments)), int(TEXT_OTHER));
        QCOMPARE(ayPutText(&ed, AyList::Samples, "hola"), int(TEXT_OTHER));
        QCOMPARE(ayPutText(&ed, AyList::Samples, "[zxv-ay-instrument]\nloop 0\nmal\n"), 3);
        QVERIFY(ed.bank().samples[9].lines.empty());
        ed.setOrnament(7);
        QCOMPARE(ayPutText(&ed, AyList::Ornaments, "[zxv-ay-ornament]\nloop 1\n0 3 7\n"), 0);
        QCOMPARE(ed.bank().ornaments[7].offsets, std::vector<int>({ 0, 3, 7 }));
        QCOMPARE(ed.bank().ornaments[7].loop, 1);

        /* De otra canción: el cuadro enseña los que tienen algo, y los
         * elegidos van a los huecos vacíos, por orden. */
        Tune other;
        other.ay[0].samples[2] = drum;
        other.ay[0].samples[6] = defaultSample();
        AyImportDialog d(other, AyList::Samples, "otra.pt3");
        QCOMPARE(d.count(), 3);                         /* el 1 (el de siempre), el 2 y el 6 */
        QVERIFY(d.picked().empty());
        d.list()->item(1)->setCheckState(Qt::Checked);
        d.list()->item(2)->setCheckState(Qt::Checked);
        QCOMPARE(int(d.picked().size()), 2);
        QCOMPARE(d.picked()[0].index, 2);
        int left = -1;
        std::vector<AyBrought> got = ayBring(&ed, other, AyList::Samples, d.picked(), &left);
        QCOMPARE(int(got.size()), 2);
        QCOMPARE(left, 0);
        QCOMPARE(got[0].from, 2);
        QCOMPARE(got[0].to, 2);                         /* el 1 y el 4 están ocupados */
        QCOMPARE(got[1].to, 3);
        QVERIFY(ed.bank().samples[2] == drum && ed.bank().samples[3] == defaultSample());
        ed.undo();                                      /* de una vez */
        QVERIFY(ed.bank().samples[2].lines.empty() && ed.bank().samples[3].lines.empty());
        /* Sin huecos, no caben. */
        Tune full = ed.tune();
        for (int i = 1; i < SAMPLES; i++)
            full.ay[0].samples[size_t(i)] = defaultSample();
        full.ay[0].samples[30] = Sample();              /* solo queda el U */
        ed.setTune(full, QString(), FORMAT_ZXM);
        got = ayBring(&ed, other, AyList::Samples, d.picked(), &left);
        QCOMPARE(int(got.size()), 1);
        QCOMPARE(got[0].to, 30);
        QCOMPARE(left, 1);
        got = ayBring(&ed, other, AyList::Samples, d.picked(), &left);
        QVERIFY(got.empty());
        QCOMPARE(left, 2);
        /* Los ornamentos: el 0 no se trae ni se ocupa. */
        Tune o2;
        o2.ay[0].ornaments[3].offsets = { 0, 12 };
        AyImportDialog od(o2, AyList::Ornaments, "otra.pt3");
        QCOMPARE(od.count(), 1);
        od.list()->item(0)->setCheckState(Qt::Checked);
        got = ayBring(&ed, o2, AyList::Ornaments, od.picked(), &left);
        QCOMPARE(int(got.size()), 1);
        QCOMPARE(got[0].to, 1);
        QCOMPARE(ed.bank().ornaments[1].offsets, std::vector<int>({ 0, 12 }));
    }

    /* Ver lo que suena (D280): el medidor de cada pista, bajo su nombre, y
     * dejar una pista sola con el botón derecho o desde el cursor. */
    void levels()
    {
        Editor ed;
        PatternView pv(&ed);
        pv.resize(700, 500);
        pv.show();
        int mask = -1;
        connect(&pv, &PatternView::mutedChanged, this, [&](int m) { mask = m; });
        QCOMPARE(pv.allTracks(), 7);                    /* un AY: los canales A, B y C */

        /* El medidor: cambia la cabecera y nada más. */
        QImage quiet = pv.grab().toImage();
        uint8_t l[18] = {};
        l[1] = 200;                                     /* el canal B */
        pv.setLevels(l, 0);
        QImage loud = pv.grab().toImage();
        QVERIFY(quiet != loud);
        if (qEnvironmentVariableIsSet("ZXV_TEST_SHOT"))         /* para verla */
            loud.copy(0, 0, 700, 60).save(qEnvironmentVariable("ZXV_TEST_SHOT") + ".medidor.png");
        int top = 0;
        while (top < quiet.height() && quiet.copy(0, top, quiet.width(), 1) == loud.copy(0, top, loud.width(), 1))
            top++;
        QVERIFY(top > 8 && top < 40);                   /* bajo el nombre de la pista */
        QVERIFY(quiet.copy(0, 40, 700, 460) == loud.copy(0, 40, 700, 460));
        pv.setLevels(l, 2);                             /* con la envolvente, de otro color */
        QVERIFY(pv.grab().toImage() != loud);
        l[1] = 0;
        pv.setLevels(l, 0);
        QVERIFY(pv.grab().toImage() == quiet);

        /* Desde el cursor (en el canal A): callarla, y dejarla sola. */
        pv.toggleMute();
        QCOMPARE(pv.muted(), 1);
        pv.toggleMute();
        QCOMPARE(pv.muted(), 0);
        pv.toggleSolo();
        QCOMPARE(pv.muted(), 6);
        QCOMPARE(mask, 6);
        pv.toggleSolo();                                /* otra vez: vuelven todas */
        QCOMPARE(pv.muted(), 0);
        /* En la envolvente y el ruido no hay pista que callar: lo dice. */
        QString said;
        connect(&pv, &PatternView::message, this, [&](const QString &m) { said = m; });
        QTest::keyClick(&pv, Qt::Key_Home, Qt::ControlModifier);
        pv.toggleSolo();
        QVERIFY(!said.isEmpty());
        QCOMPARE(pv.muted(), 0);

        /* Con el ratón, en el nombre de la pista: el clic derecho la deja
         * sola y el izquierdo la calla. El canal C está a la derecha del B. */
        int xb = -1, xc = -1;
        for (int x = 0; x < 700 && xc < 0; x += 4) {
            pv.setMuted(0);
            QTest::mouseClick(&pv, Qt::LeftButton, Qt::NoModifier, QPoint(x, 6));
            if (pv.muted() == 2 && xb < 0)
                xb = x;
            if (pv.muted() == 4)
                xc = x;
        }
        QVERIFY(xb > 0 && xc > xb);
        pv.setMuted(0);
        QTest::mouseClick(&pv, Qt::RightButton, Qt::NoModifier, QPoint(xc, 6));
        QCOMPARE(pv.muted(), 3);                        /* solo el C */
        QTest::mouseClick(&pv, Qt::RightButton, Qt::NoModifier, QPoint(xb, 6));
        QCOMPARE(pv.muted(), 5);                        /* ahora, solo el B */
        QTest::mouseClick(&pv, Qt::RightButton, Qt::NoModifier, QPoint(xb, 6));
        QCOMPARE(pv.muted(), 0);
        QTest::mouseClick(&pv, Qt::LeftButton, Qt::NoModifier, QPoint(xb, 6));
        QCOMPARE(pv.muted(), 2);
        /* Una pista callada no marca nada. */
        QImage mutedQuiet = pv.grab().toImage();
        l[1] = 200;
        pv.setLevels(l, 0);
        QVERIFY(pv.grab().toImage() == mutedQuiet);
    }

    /* Por encima de la primera fila se ven, atenuadas, las últimas de la
     * posición anterior (D279); el cursor no pasa a ellas. Y el resalte de
     * las filas cambia lo que se pinta. */
    void neighbours()
    {
        auto shot = [](bool note, int highlight) {
            Editor ed;
            Tune t = ed.tune();
            t.ayPatterns[0].push_back(Pattern());
            if (note)
                t.ayPatterns[0][0].rows[63].ch[0].note = 36;    /* la última fila de la posición 0 */
            Position p;
            p.ay = { { 1, -1 } };
            t.order.push_back(p);
            ed.setTune(t, QString(), FORMAT_ZXM);
            ed.setPosition(1);
            PatternView pv(&ed);
            pv.resize(700, 500);
            pv.show();
            pv.setHighlight(highlight);
            QTest::keyClick(&pv, Qt::Key_Up);
            if (pv.row() != 0 || ed.position() != 1)
                return QImage();
            return pv.grab().toImage();
        };
        QImage empty = shot(false, 4), with = shot(true, 4), three = shot(false, 3);
        QVERIFY(!empty.isNull() && !with.isNull());
        if (qEnvironmentVariableIsSet("ZXV_TEST_SHOT"))         /* para verla */
            with.save(qEnvironmentVariable("ZXV_TEST_SHOT"));
        QVERIFY(empty != with);
        QVERIFY(empty != three);
        QVERIFY(empty == shot(false, 4));
    }

    void notes()
    {
        Editor ed;
        PatternView pv(&ed);
        pv.resize(700, 500);
        pv.show();
        pv.setOctave(4);
        ed.setSample(3);
        const Pattern &pat = ed.tune().ayPatterns[0][0];

        QTest::keyClick(&pv, Qt::Key_Z);            /* C-4, con el sample 3 */
        QCOMPARE(pat.rows[0].ch[0].note, 36);
        QCOMPARE(pat.rows[0].ch[0].sample, 3);
        QCOMPARE(pv.row(), 1);
        QTest::keyClick(&pv, Qt::Key_Q);            /* C-5 */
        QCOMPARE(pat.rows[1].ch[0].note, 48);
        QTest::keyClick(&pv, Qt::Key_1);            /* el silencio */
        QCOMPARE(pat.rows[2].ch[0].note, NOTE_OFF);

        /* El volumen y un efecto de la fila 0. */
        QTest::keyClick(&pv, Qt::Key_Home);
        for (int i = 0; i < 4; i++)
            QTest::keyClick(&pv, Qt::Key_Right);    /* sample, env, orn, vol */
        keys(&pv, "C");
        QCOMPARE(pat.rows[0].ch[0].vol, 12);
        QTest::keyClick(&pv, Qt::Key_Up);
        QTest::keyClick(&pv, Qt::Key_Right);        /* el efecto */
        keys(&pv, "B");
        QTest::keyClick(&pv, Qt::Key_Up);
        QTest::keyClick(&pv, Qt::Key_Right);
        QTest::keyClick(&pv, Qt::Key_Right);        /* el parámetro */
        keys(&pv, "06");
        QCOMPARE(pat.rows[0].ch[0].fx, 11);
        QCOMPARE(pat.rows[0].ch[0].fxParam, 6);
        /* Un efecto que no existe no se escribe. */
        QTest::keyClick(&pv, Qt::Key_Up);
        QTest::keyClick(&pv, Qt::Key_Left);
        QTest::keyClick(&pv, Qt::Key_Left);
        keys(&pv, "7");
        QCOMPARE(pat.rows[1].ch[0].fx, 0);

        /* El periodo de la envolvente: cuatro cifras seguidas. */
        QTest::keyClick(&pv, Qt::Key_Home, Qt::ControlModifier);
        keys(&pv, "1A2B");
        QCOMPARE(pat.rows[0].envPeriod, 0x1A2B);
        QCOMPARE(pv.row(), 1);

        /* Deshacer, de tecla en tecla. */
        ed.undo();
        QCOMPARE(pat.rows[0].envPeriod, 0x1A20);
        ed.redo();
        QCOMPARE(pat.rows[0].envPeriod, 0x1A2B);

        /* Lo que se ha escrito, guardado (como PT3) y leído, sigue ahí. */
        Song pt3, back;
        Warnings w;
        QVERIFY(toPt3(ed.tune(), pt3, w));
        QCOMPARE(load(save(pt3), back), LOAD_OK);
        QCOMPARE(back.modules[0].patterns[0].rows[0].ch[0].note, 36);
        QCOMPARE(back.modules[0].patterns[0].rows[0].ch[0].fxParam, 6);
        QCOMPARE(back.modules[0].patterns[0].rows[2].ch[0].note, NOTE_OFF);
    }

    /* La nota que suena al escribirla se para al soltar la tecla, aunque
     * Qt no sepa cuál es (las que mandan otros programas), y al perder el
     * foco: nunca se queda sonando. */
    void preview()
    {
        Editor ed;
        PatternView pv(&ed);
        pv.resize(700, 500);
        pv.show();
        int on = 0, off = 0, stops = 0;
        connect(&pv, &PatternView::preview, this, [&] { on++; });
        connect(&pv, &PatternView::previewOff, this, [&] { off++; });
        connect(&pv, &PatternView::stopRequested, this, [&] { stops++; });
        QTest::keyPress(&pv, Qt::Key_Z);
        QCOMPARE(on, 1);
        QTest::keyRelease(&pv, Qt::Key_Z);
        QCOMPARE(off, 1);
        QTest::keyPress(&pv, Qt::Key_X);
        QKeyEvent unknown(QEvent::KeyRelease, 0, Qt::NoModifier);
        QApplication::sendEvent(&pv, &unknown);
        QCOMPARE(off, 2);
        QTest::keyPress(&pv, Qt::Key_C);
        QFocusEvent out(QEvent::FocusOut);
        QApplication::sendEvent(&pv, &out);
        QCOMPARE(off, 3);
        QTest::keyClick(&pv, Qt::Key_Escape);
        QCOMPARE(stops, 1);
    }

    void blocks()
    {
        Editor ed;
        PatternView pv(&ed);
        pv.resize(700, 500);
        pv.show();
        pv.setOctave(2);
        keys(&pv, "zxc");                           /* C-2 D-2 E-2 en el canal A */
        const Pattern &pat = ed.tune().ayPatterns[0][0];
        QCOMPARE(pat.rows[2].ch[0].note, 16);

        /* Las tres filas del canal A, al B en la fila 8. */
        QTest::keyClick(&pv, Qt::Key_Home);
        QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        QTest::keyClick(&pv, Qt::Key_Down, Qt::ShiftModifier);
        QVERIFY(pv.hasSelection());
        pv.copy();
        QTest::keyClick(&pv, Qt::Key_Tab);
        pv.setRow(8);
        pv.paste();
        QCOMPARE(pat.rows[8].ch[1].note, 12);
        QCOMPARE(pat.rows[10].ch[1].note, 16);
        QCOMPARE(pat.rows[8].ch[0].note, NOTE_NONE);

        /* Una octava arriba todo el canal B. */
        pv.transpose(12);
        QCOMPARE(pat.rows[8].ch[1].note, 24);
        QCOMPARE(pat.rows[0].ch[0].note, 12);       /* el A, no */

        /* Meter y quitar filas. */
        pv.setRow(0);
        pv.insertRow();
        QCOMPARE(pat.rows[1].ch[0].note, 12);
        QCOMPARE(int(pat.rows.size()), 64);
        pv.deleteRow();
        QCOMPARE(pat.rows[0].ch[0].note, 12);
    }

    /* Una pista de muestras: sin patrón hasta que se escribe en ella; la
     * nota con el instrumento elegido, el volumen, un efecto y su
     * parámetro; deshacer; y guardado como .zxm y leído, sigue ahí. */
    void sampleTrack()
    {
        Editor ed;
        Tune t;
        t.smpTracks = 1;
        ed.setTune(t, QString(), FORMAT_NONE);
        ed.setInstrument(3);
        PatternView pv(&ed);
        pv.resize(900, 500);
        pv.show();
        pv.setOctave(4);
        for (int i = 0; i < 3; i++)
            QTest::keyClick(&pv, Qt::Key_Tab);      /* A, B, C, M1 */
        QCOMPARE(pv.group(), int(Editor::SMP_GROUP));
        QCOMPARE(ed.tune().order[0].smp[0], -1);
        QTest::keyClick(&pv, Qt::Key_Z);            /* C-4 */
        int p = ed.tune().order[0].smp[0];
        QVERIFY(p >= 0);
        const SmpCell &c = ed.tune().smpPatterns[size_t(p)].rows[0];
        QCOMPARE(c.note, 48);
        QCOMPARE(c.ins, 3);
        QTest::keyClick(&pv, Qt::Key_Up);
        for (int i = 0; i < 3; i++)
            QTest::keyClick(&pv, Qt::Key_Right);    /* el instrumento (2) y el volumen */
        keys(&pv, "20");
        QCOMPARE(ed.tune().smpPatterns[size_t(p)].rows[0].vol, 32);
        QTest::keyClick(&pv, Qt::Key_Up);
        QTest::keyClick(&pv, Qt::Key_Right);
        QTest::keyClick(&pv, Qt::Key_Right);        /* el efecto 1 */
        keys(&pv, "a");
        QCOMPARE(int(ed.tune().smpPatterns[size_t(p)].rows[0].fx[0]), int('A'));
        QTest::keyClick(&pv, Qt::Key_Up);
        QTest::keyClick(&pv, Qt::Key_Right);        /* su parámetro */
        keys(&pv, "0F");
        QCOMPARE(int(ed.tune().smpPatterns[size_t(p)].rows[0].fxp[0]), 0x0F);
        ed.undo();
        QCOMPARE(int(ed.tune().smpPatterns[size_t(p)].rows[0].fxp[0]), 0x00);
        ed.redo();

        Warnings w;
        Tune back;
        QCOMPARE(loadTune(saveZxm(ed.tune(), w), back, w), int(TUNE_OK));
        QCOMPARE(back.smpTracks, 1);
        const SmpCell &b = back.smpPatterns[size_t(back.order[0].smp[0])].rows[0];
        QCOMPARE(b.note, 48);
        QCOMPARE(b.ins, 3);
        QCOMPARE(b.vol, 32);
        QCOMPARE(int(b.fx[0]), int('A'));
        QCOMPARE(int(b.fxp[0]), 0x0F);
    }

    /* Las plantillas de los instrumentos del AY: todas con líneas y su
     * vuelta dentro; puesta una, se oye (lo que suena no está callado). */
    void templates()
    {
        auto all = AyResult::templates();
        QVERIFY(all.size() >= 6);
        for (const auto &tp : all) {
            QVERIFY(!tp.second.lines.empty());
            QVERIFY(tp.second.loop >= 0 && tp.second.loop < int(tp.second.lines.size()));
        }
        Editor ed;
        ed.setSample(5);
        ed.bank().samples[5] = all[1].second;      /* ataque y caída */
        AyResult r(&ed);
        r.resize(600, 150);
        r.show();
        QImage img = r.grab().toImage();
        QVERIFY(!img.isNull());
    }

    /* La onda de una muestra: un clic en medio pone ahí el bucle. */
    void wave()
    {
        Editor ed;
        Tune t;
        Wave w;
        w.len = w.loop = 1000;
        for (int i = 0; i < 1000; i++)
            w.data.push_back(uint8_t(int8_t(i % 100 - 50)));
        t.waves.push_back(w);
        ed.setTune(t, QString(), FORMAT_NONE);
        WaveView v(&ed);
        v.resize(504, 200);
        v.show();
        v.setWave(0);
        uint32_t got = 0;
        bool start = false;
        connect(&v, &WaveView::loopChanged, this, [&](uint32_t from, bool s) {
            got = from;
            start = s;
        });
        QTest::mouseClick(&v, Qt::LeftButton, Qt::NoModifier, QPoint(4 + 248, 100));
        QVERIFY(start);
        QVERIFY(got >= 490 && got <= 510);

        /* Un trozo (D282): se arrastra con el botón derecho; el izquierdo
         * sigue siendo el bucle. La vista mide 496 de ancho para 1000 muestras. */
        int changes = 0;
        connect(&v, &WaveView::selectionChanged, this, [&] { changes++; });
        QVERIFY(!v.hasSelection());
        QImage plain = v.grab().toImage();
        got = 9999;
        QTest::mousePress(&v, Qt::RightButton, Qt::NoModifier, QPoint(4 + 100, 100));
        QTest::mouseMove(&v, QPoint(4 + 200, 100));
        QMouseEvent drag(QEvent::MouseMove, QPointF(4 + 300, 100), v.mapToGlobal(QPointF(4 + 300, 100)), Qt::NoButton,
                         Qt::RightButton, Qt::NoModifier);
        QApplication::sendEvent(&v, &drag);
        QTest::mouseRelease(&v, Qt::RightButton, Qt::NoModifier, QPoint(4 + 300, 100));
        QVERIFY(v.hasSelection());
        QVERIFY(v.selectionFrom() >= 195 && v.selectionFrom() <= 207);
        QVERIFY(v.selectionTo() >= 598 && v.selectionTo() <= 610);
        QVERIFY(changes > 0);
        QCOMPARE(got, uint32_t(9999));                  /* el bucle, sin tocar */
        QVERIFY(v.grab().toImage() != plain);           /* se ve */
        /* Hacia atrás, también. */
        QTest::mousePress(&v, Qt::RightButton, Qt::NoModifier, QPoint(4 + 400, 100));
        QMouseEvent back(QEvent::MouseMove, QPointF(4 + 50, 100), v.mapToGlobal(QPointF(4 + 50, 100)), Qt::NoButton,
                         Qt::RightButton, Qt::NoModifier);
        QApplication::sendEvent(&v, &back);
        QVERIFY(v.selectionFrom() >= 95 && v.selectionFrom() <= 107 && v.selectionTo() >= 800 && v.selectionTo() <= 812);
        /* Un clic derecho sin arrastrar lo quita. */
        QTest::mouseClick(&v, Qt::RightButton, Qt::NoModifier, QPoint(4 + 20, 100));
        QVERIFY(!v.hasSelection());
        QVERIFY(v.grab().toImage() == plain);
        /* Si la muestra cambia de tamaño, el trozo ya no vale. */
        v.select(100, 300);
        QVERIFY(v.hasSelection());
        ed.begin(Editor::Everything);
        trimWave(ed.tune().waves[0], 100, 300);
        ed.changed(Editor::Everything);
        QVERIFY(!v.hasSelection());
        QCOMPARE(ed.tune().waves[0].len, uint32_t(200));
        v.select(50, 5000);                             /* dentro de la muestra */
        QCOMPARE(v.selectionTo(), uint32_t(200));
    }

    /* La envolvente: un clic añade un punto, arrastrarlo lo mueve, el botón
     * derecho lo quita; deshacer vuelve atrás. */
    void envelope()
    {
        Editor ed;
        Tune t;
        t.instruments.resize(1);
        ed.setTune(t, QString(), FORMAT_NONE);
        EnvelopeView v(&ed, 0);
        v.resize(34 + 8 + 640, 8 + 18 + 128);  /* 10 px por tick, 2 px por valor */
        v.show();
        auto env = [&] { return ins::env(ed.tune().instruments[0], 0); };
        QCOMPARE(env().n, 0);
        QTest::mouseClick(&v, Qt::LeftButton, Qt::NoModifier, QPoint(34 + 300, 8));
        QCOMPARE(env().n, 1);
        QCOMPARE(env().tick[0], 0);             /* el primero, siempre en el tick 0 */
        QCOMPARE(env().value[0], 64);
        QVERIFY(env().on);
        QTest::mouseClick(&v, Qt::LeftButton, Qt::NoModifier, QPoint(34 + 320, 8 + 128));
        QCOMPARE(env().n, 2);
        QCOMPARE(env().tick[1], 32);
        QCOMPARE(env().value[1], 0);
        /* Arrastra el segundo punto a (16, 32). */
        QPoint p = v.pointPos(1);
        QTest::mousePress(&v, Qt::LeftButton, Qt::NoModifier, p);
        QMouseEvent mv(QEvent::MouseMove, QPointF(34 + 160, 8 + 64), v.mapToGlobal(QPointF(34 + 160, 8 + 64)),
                       Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&v, &mv);
        QTest::mouseRelease(&v, Qt::LeftButton, Qt::NoModifier, QPoint(34 + 160, 8 + 64));
        QCOMPARE(env().tick[1], 16);
        QCOMPARE(env().value[1], 32);
        /* Uno en medio: queda en orden. */
        QTest::mouseClick(&v, Qt::LeftButton, Qt::NoModifier, QPoint(34 + 80, 8 + 32));
        QCOMPARE(env().n, 3);
        QCOMPARE(env().tick[1], 8);
        QCOMPARE(env().tick[2], 16);
        QTest::mouseClick(&v, Qt::RightButton, Qt::NoModifier, v.pointPos(1));
        QCOMPARE(env().n, 2);
        QCOMPARE(env().tick[1], 16);
        ed.undo();
        QCOMPARE(env().n, 3);
    }

    /* El mapa de notas: arrastrar pinta todas las notas por las que pasa. */
    void noteMap()
    {
        Editor ed;
        Tune t;
        t.instruments.resize(1);
        t.waves.resize(3);
        ed.setTune(t, QString(), FORMAT_NONE);
        NoteMapView v(&ed);
        v.resize(96 * 8 + 8, 64);
        v.show();
        v.setPaint(2);
        QRect a = v.keyRect(12), b = v.keyRect(23);
        QTest::mousePress(&v, Qt::LeftButton, Qt::NoModifier, a.center());
        QMouseEvent mv(QEvent::MouseMove, QPointF(b.center()), v.mapToGlobal(QPointF(b.center())), Qt::NoButton,
                       Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&v, &mv);
        QTest::mouseRelease(&v, Qt::LeftButton, Qt::NoModifier, b.center());
        const auto &d = ed.tune().instruments[0].data;
        QCOMPARE(int(d[ZXM_SI_MAP + 11]), 0);
        for (int n = 12; n <= 23; n++)
            QCOMPARE(int(d[size_t(ZXM_SI_MAP + n)]), 2);
        QCOMPARE(int(d[ZXM_SI_MAP + 24]), 0);
        ed.undo();
        QCOMPARE(int(ed.tune().instruments[0].data[ZXM_SI_MAP + 12]), 0);
    }

    void samples()
    {
        Editor ed;
        ed.setSample(1);
        SampleView sv(&ed);
        sv.resize(600, 400);
        sv.show();
        Sample &s = ed.bank().samples[1];
        QCOMPARE(int(s.lines.size()), 1);
        QVERIFY(s.lines[0].toneOn());
        QTest::keyClick(&sv, Qt::Key_Space);        /* el tono, fuera */
        QVERIFY(!s.lines[0].toneOn());
        QTest::keyClick(&sv, Qt::Key_Insert);       /* otra línea */
        QCOMPARE(int(s.lines.size()), 2);
        /* El tono de la línea 1: 1A0 y el signo. */
        QCOMPARE(sv.line(), 1);
        for (int i = 0; i < 4; i++)
            QTest::keyClick(&sv, Qt::Key_Right);
        keys(&sv, "1A0");
        QCOMPARE(int(s.lines[1].tone), 0x1A0);
        QTest::keyClick(&sv, Qt::Key_Left);
        keys(&sv, "-");
        QCOMPARE(int(s.lines[1].tone), -0x1A0);
        /* Un clic en la barra: el volumen. */
        QFontMetrics fm(sv.font());
        int cw = fm.horizontalAdvance('0');
        QTest::mouseClick(&sv, Qt::LeftButton, Qt::NoModifier,
                          QPoint(6 + (27 + 5) * cw + cw / 2, fm.height() + 6 + (fm.height() + 1) * 0 + 3));
        QCOMPARE(s.lines[0].volume(), 6);
        ed.undo();
        QCOMPARE(s.lines[0].volume(), 15);
    }

    void effects()
    {
        Editor ed;
        fx::Bank b;
        b.effects.resize(1);
        b.effects[0].frames.resize(3);
        ed.setBank(b, QString());
        SfxView v(&ed);
        v.resize(500, 300);
        v.show();
        for (int i = 0; i < 2; i++)
            QTest::keyClick(&v, Qt::Key_Right);     /* el tono */
        keys(&v, "123");
        QCOMPARE(ed.fxBank().effects[0].frames[0].tone, 0x123);
        QTest::keyClick(&v, Qt::Key_Delete);        /* quita la línea 1 */
        QCOMPARE(int(ed.fxBank().effects[0].frames.size()), 2);
        ed.undoBank();
        QCOMPARE(int(ed.fxBank().effects[0].frames.size()), 3);
        fx::Bank back;
        QVERIFY(fx::loadBank(fx::saveBank(ed.fxBank()), back));
        QCOMPARE(back.effects[0].frames[0].tone, 0x123);
    }

    /* Elegir los canales de un módulo de 14 con notas (el 3 y el 10 con
     * menos): vienen los que elige el conversor; con 12 marcados, los demás
     * no se pueden marcar; sin ninguno, no se convierte. Con ZXV_SHOT, la
     * ventana a ese PNG. */
    void channels()
    {
        ModuleChannels ch;
        ch.count = 16;
        ch.used = 0x3FFF;
        for (int c = 0; c < 14; c++)
            ch.notes[c] = c == 3 || c == 10 ? 40 : 200 + c;
        ch.picked = ch.used & ~((uint64_t(1) << 3) | (uint64_t(1) << 10));
        QVERIFY(ch.tooMany());
        ChannelsDialog d(QStringLiteral("prueba.xm"), ch);
        d.show();
        QCOMPARE(d.channels(), ch.picked);
        QList<QCheckBox *> boxes = d.findChildren<QCheckBox *>();
        QCOMPARE(int(boxes.size()), 14);
        QCheckBox *four = boxes[3];         /* el canal 4 (el 3), sin marcar */
        QVERIFY(!four->isChecked() && !four->isEnabled());
        boxes[0]->setChecked(false);
        QVERIFY(four->isEnabled());
        four->setChecked(true);
        QCOMPARE(d.channels(), (ch.picked & ~uint64_t(1)) | (uint64_t(1) << 3));
        QVERIFY(!boxes[0]->isEnabled());
        QPushButton *ok = d.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Ok);
        d.setChannels(0);
        QVERIFY(!ok->isEnabled());
        d.setChannels(1);
        QVERIFY(ok->isEnabled());
        d.setChannels(ch.picked);
        QByteArray shot = qgetenv("ZXV_SHOT");
        if (!shot.isEmpty())
            QVERIFY(d.grab().save(QString::fromLocal8Bit(shot)));
        ModuleChannels few;
        few.count = 16;
        few.used = 0x0FFF;
        QVERIFY(!few.tooMany());
    }

    /* Un MIDI pequeño: un acorde de tres en el canal 1, un bajo en el 2 y
     * bombo y charles en el 10, cuatro negras. */
    static std::vector<uint8_t> smallMidi()
    {
        std::vector<uint8_t> trk;
        auto ev = [&trk](int delta, std::initializer_list<int> b) {
            trk.push_back(uint8_t(delta));      /* menos de 128 */
            for (int x : b)
                trk.push_back(uint8_t(x));
        };
        ev(0, { 0xFF, 0x03, 5, 'P', 'r', 'u', 'e', 'b' });
        for (int beat = 0; beat < 4; beat++) {
            ev(0, { 0x90, 60, 100 });
            ev(0, { 0x90, 64, 100 });
            ev(0, { 0x90, 67, 100 });
            ev(0, { 0x91, 36, 100 });
            ev(0, { 0x99, 36, 120 });
            ev(0, { 0x99, 42, 80 });
            ev(10, { 0x89, 36, 0 });
            ev(0, { 0x89, 42, 0 });
            ev(86, { 0x80, 60, 0 });
            ev(0, { 0x80, 64, 0 });
            ev(0, { 0x80, 67, 0 });
            ev(0, { 0x81, 36, 0 });
        }
        ev(0, { 0xFF, 0x2F, 0 });
        std::vector<uint8_t> m = { 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96, 'M', 'T', 'r', 'k' };
        uint32_t n = uint32_t(trk.size());
        for (int i = 3; i >= 0; i--)
            m.push_back(uint8_t(n >> (8 * i)));
        m.insert(m.end(), trk.begin(), trk.end());
        return m;
    }

    /* El diálogo de un MIDI: una fila por canal con notas, lo de por defecto
     * (todo automático), lo que cambia al elegir, Escuchar y Por defecto. Y
     * los ajustes, guardados junto al MIDI y leídos otra vez. Con ZXV_SHOT,
     * la ventana a ese PNG (con -midi delante de .png). */
    void midiDialog()
    {
        std::vector<uint8_t> m = smallMidi();
        QVERIFY(isMidi(m));
        zxm_midi_opts_t o, none;
        zxm_midi_opts_init(&o);
        zxm_midi_opts_init(&none);
        MidiDialog d(QStringLiteral("prueba.mid"), m, o);
        d.show();
        auto *table = d.findChild<QTableWidget *>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 3);
        zxm_midi_opts_t got = d.opts();
        QVERIFY(!memcmp(&got, &none, sizeof got));
        QLabel *summary = nullptr;
        for (QLabel *l : d.findChildren<QLabel *>())
            if (l->text().contains(QStringLiteral("de las 6 voces")))
                summary = l;
        QVERIFY(summary);
        QVERIFY(!summary->text().contains(QStringLiteral("no caben")));
        /* El acorde en una voz: no caben dos de sus notas en cada negra. */
        auto *voices = qobject_cast<QComboBox *>(table->cellWidget(0, 7));
        QVERIFY(voices && voices->itemText(0).contains(QStringLiteral("(3)")));
        voices->setCurrentIndex(voices->findData(1));
        QCOMPARE(d.opts().ch[0].voices, 1);
        QVERIFY(summary->text().contains(QStringLiteral("8 notas no caben")));
        /* El canal 10, sin batería: su instrumento se puede elegir. */
        auto *drums = table->cellWidget(2, 10)->findChild<QCheckBox *>();
        auto *ins = qobject_cast<QComboBox *>(table->cellWidget(2, 8));
        QVERIFY(drums && drums->isChecked() && !ins->isEnabled());
        drums->setChecked(false);
        QCOMPARE(d.opts().ch[9].drums, -1);
        QVERIFY(ins->isEnabled());
        /* Escuchar da el .zxm de lo elegido. */
        std::vector<uint8_t> heard;
        connect(&d, &MidiDialog::play, this, [&heard](const std::vector<uint8_t> &z) { heard = z; });
        QPushButton *listen = nullptr, *reset = nullptr;
        for (QPushButton *b : d.findChildren<QPushButton *>()) {
            if (b->text() == QStringLiteral("Escuchar"))
                listen = b;
            if (b->text() == QStringLiteral("Por defecto"))
                reset = b;
        }
        QVERIFY(listen && reset);
        listen->click();
        QVERIFY(heard.size() > 144 && !memcmp(heard.data(), "ZXVMUS02", 8));
        QVERIFY(heard == d.convert());
        /* Los ajustes junto al MIDI. */
        QTemporaryDir dir;
        QString path = dir.filePath(QStringLiteral("prueba.mid"));
        QVERIFY(saveMidiMap(path, m, d.opts()));
        zxm_midi_opts_t back;
        QVERIFY(loadMidiMap(path, back));
        got = d.opts();
        QVERIFY(!memcmp(&back, &got, sizeof back));
        QByteArray shot = qgetenv("ZXV_SHOT");
        if (!shot.isEmpty()) {
            QString file = QString::fromLocal8Bit(shot);
            file.replace(QStringLiteral(".png"), QStringLiteral("-midi.png"));
            QVERIFY(d.grab().save(file));
        }
        reset->click();
        got = d.opts();
        QVERIFY(!memcmp(&got, &none, sizeof got));
        /* El bajo (el canal 2) con un seno: una pista de muestras, sin el
         * instrumento del AY y sin la tecla del WAV. */
        auto *sound = qobject_cast<QComboBox *>(table->cellWidget(1, 5));
        QVERIFY(sound);
        sound->setCurrentIndex(sound->findData(ZXM_MIDI_SINE));
        QCOMPARE(d.opts().ch[1].sound, int(ZXM_MIDI_SINE));
        QVERIFY(summary->text().contains(QStringLiteral("1 de las 12 pistas de muestras")));
        QVERIFY(!qobject_cast<QComboBox *>(table->cellWidget(1, 8))->isEnabled());
        QVERIFY(!table->cellWidget(1, 6)->isEnabled());
        /* Con un WAV que no está, al AY, y lo dice. */
        zxm_midi_opts_t wav = d.opts();
        wav.ch[1].sound = ZXM_MIDI_WAV;
        std::strcpy(wav.ch[1].wav, "no-esta.wav");
        d.setOpts(wav);
        QVERIFY(table->cellWidget(1, 6)->isEnabled());
        QVERIFY(!summary->text().contains(QStringLiteral("pistas de muestras")));
        auto *box = d.findChild<QPlainTextEdit *>();
        QVERIFY(box && box->toPlainText().contains(QStringLiteral("no-esta.wav")));
        /* Con una SoundFont que no está, lo mismo. */
        zxm_midi_opts_t sf = d.opts();
        sf.ch[1].sound = ZXM_MIDI_SF2;
        std::strcpy(sf.sf2, "no-esta.sf2");
        d.setOpts(sf);
        QCOMPARE(d.opts().ch[1].sound, int(ZXM_MIDI_SF2));
        QVERIFY(!summary->text().contains(QStringLiteral("pistas de muestras")));
        QVERIFY(box->toPlainText().contains(QStringLiteral("no-esta.sf2")));
    }
};

QTEST_MAIN(ViewTest)
#include "view_test.moc"
