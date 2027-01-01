/*
 * mainwindow.h - La ventana de zxv-tracker: los patrones con la cabecera y
 * las posiciones, los samples, los ornamentos y los efectos AYFX; tocar,
 * los menús y los ficheros.
 */
#ifndef ZXV_TRACKER_MAINWINDOW_H
#define ZXV_TRACKER_MAINWINDOW_H

#include <QMainWindow>

#include <functional>
#include <memory>

#include "engine.h"
#include "theme.h"
#include "tune.h"

class Audio;
class AyResult;
class Editor;
class LineGrid;
class OrnamentView;
class PatternView;
class Piano;
class AyList;
class LevelMeter;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QMenu;
class QSettings;
class QSpinBox;
class QTabWidget;
class QTimer;
class SampleView;
class EnvelopeView;
class NoteMapView;
class SfxView;
class WaveView;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    enum Tab { Patterns, Samples, Ornaments, Waves, SmpInstruments, Effects };

    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    /* Una canción (.zxm, .pt3, .mod, .s3m, .xm) o un banco de efectos (.afb, .afx).
     * De un módulo con más de 12 canales con notas, channels dice cuáles van
     * (el bit c, el canal c); con 0, si ask, los pregunta (ChannelsDialog) y,
     * si no, van los que más notas tocan. */
    bool open(const QString &path, uint64_t channels = 0, bool ask = true);
    void showTab(int tab);
    bool exportWav(const QString &path);
    void playSong() { play(0, 0, false); }      /* para la captura con la canción sonando (ZXV_TEST_PLAY) */

protected:
    void closeEvent(QCloseEvent *e) override;
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dropEvent(QDropEvent *e) override;

private:
    QWidget *buildPatternTab();
    QWidget *buildSampleTab();
    QWidget *buildOrnamentTab();
    QWidget *buildWaveTab();
    QWidget *buildSmpInsTab();
    QWidget *buildEffectsTab();
    void buildActions();
    QAction *action(const QString &text, const QKeySequence &key, const std::function<void()> &fn);

    void newSong();
    void openDialog();
    bool save(const QString &path);
    bool saveAs();
    bool maybeSave();
    void exportWavDialog();
    void newBank();
    bool openBank(const QString &path);
    bool openMidi(const QString &path, const std::vector<uint8_t> &bytes, bool ask);
    bool saveBank(const QString &path);
    bool saveBankAs();
    bool maybeSaveBank();
    void importAfx();
    void exportAfx();
    void addRecent(const QString &path);
    void rebuildRecent();
    void showWarnings(const QString &title, const QString &what, const trk::Warnings &w);

    void play(int pos, int row, bool patternOnly);
    void stop();
    void tick();
    void previewCell(const trk::Cell &c, int envPeriod, int chip, int channel);
    void previewSample(const trk::SmpCell &c, int track);
    void previewNote(int note, bool withOrnament);
    void previewOff();
    void playEffect();

    void refreshHeader();
    void refreshPositions();
    void refreshSample();
    void refreshOrnament();
    void refreshEffects();
    void updateState();
    void editHeader(const std::function<void()> &fn);
    void setChips(int chips);
    void setSmpTracks(int tracks);
    void addPosition();
    /* Las posiciones (D283). */
    void moveCurrentPosition(int dir);
    void addEmptyPosition();
    void cloneAllPatterns();
    void refreshBpm();
    void removePosition();
    void clonePattern();
    void setLoop();
    void setGroupPattern(int pattern);
    void setPositionRows(int rows);
    void refreshWaves();
    void refreshSmpIns();
    void editSmpIns(const std::function<void(trk::SmpInstrument &)> &fn);
    void removeSmpIns();
    void editWave(const std::function<void(trk::Wave &)> &fn);
    /* Retocar la muestra (D282): sobre el trozo seleccionado en la onda, o entera. */
    void waveOp(const std::function<bool(trk::Wave &, uint32_t, uint32_t)> &fn, const QString &done,
                const QString &nothing);
    void generateWave();
    void exportWave();
    void importWavs();
    void removeWave();
    void previewWave(int note);
    void resizeSample(int lines);
    void resizeOrnament(int lines);
    QString groupName(int group) const;
    void about();
    /* El aspecto (D270): el tema, a toda la aplicación, y se recuerda. */
    void setTheme(Theme t);
    void keysHelp();
    void message(const QString &text);
    /* Las ayudas para escribir en los patrones (D279). */
    void replaceInstrumentDialog();
    void applyAutoEnv();
    void setHighlight(int rows);
    /* Los instrumentos del AY y los ornamentos (D281): la lista de cada
     * pestaña con sus botones; orn, los ornamentos. */
    QWidget *ayPanel(AyList *list);
    void ayCopy(bool orn);
    void ayPaste(bool orn);
    void ayClear(bool orn);
    void aySave(bool orn);
    void ayLoad(bool orn);
    void ayImport(bool orn);
    bool ayPut(bool orn, const QString &text, const QString &from);
    /* Ver lo que suena (D280): los medidores y el tiempo de la canción. */
    void showLevels(const trk::Engine::Status &s);
    void measureSong();

    Editor *ed_;
    QSettings *settings_;
    trk::Engine engine_;
    std::unique_ptr<Audio> audio_;
    QTabWidget *tabs_;
    PatternView *pattern_;
    SampleView *sampleView_;
    AyList *sampleList_, *ornamentList_;
    AyResult *result_;
    OrnamentView *ornamentView_;
    SfxView *sfxView_;
    WaveView *waveView_;
    QListWidget *waves_;
    QComboBox *waveFormat_;
    QSpinBox *waveRel_, *waveFine_, *waveVol_, *wavePanV_, *waveLoopFrom_;
    QCheckBox *wavePan_, *waveLoop_;
    QLabel *waveInfo_;
    QProgressBar *soundMem_;
    Piano *wavePiano_;
    int waveSel_ = 0;
    QListWidget *smpIns_;
    QSpinBox *smpPaint_;
    NoteMapView *noteMap_;
    EnvelopeView *volEnv_, *panEnv_;
    QCheckBox *volOn_, *volSus_, *volLoop_, *panOn_, *panSus_, *panLoop_;
    QSpinBox *volSusP_, *volFrom_, *volTo_, *panSusP_, *panFrom_, *panTo_;
    QSpinBox *fade_, *vibSweep_, *vibDepth_, *vibRate_;
    QComboBox *vibType_;
    Piano *insPiano_;
    Piano *samplePiano_, *ornamentPiano_;

    QLineEdit *title_, *author_;
    QSpinBox *speed_, *tempo_, *smpTracks_, *patNum_, *patRows_;
    QComboBox *table_, *version_, *chips_, *chip_, *templates_;
    QLabel *patLabel_, *bpm_;
    QListWidget *positions_;
    QSpinBox *octave_, *step_, *sample_, *ornament_, *instrument_;
    QCheckBox *autoEnv_;
    QSpinBox *envNum_, *envDen_;
    QList<QAction *> highlights_;
    QSpinBox *sampleNum_, *sampleLen_, *sampleLoop_, *ornNum_, *ornLen_, *ornLoop_;
    QLabel *sampleInfo_, *ornInfo_, *sfxInfo_;
    QListWidget *effects_;
    QAction *undo_, *redo_, *cut_, *copy_, *paste_, *selectAll_, *follow_;
    QList<QAction *> patternOnly_;
    QAction *themeDark_, *themeLight_;
    QMenu *recentMenu_;
    QLabel *where_, *size_;
    LevelMeter *meter_;
    QTimer *timeTimer_;
    trk::SongTime songTime_;            /* lo que dura la canción y cuándo empieza cada fila */
    uint8_t shown_[18] = {};            /* lo que marcan los medidores de las pistas */
    bool refreshing_ = false;
    bool playing_ = false;
};

#endif // ZXV_TRACKER_MAINWINDOW_H
