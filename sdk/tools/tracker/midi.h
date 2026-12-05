/*
 * midi.h - Convertir un MIDI (D126-D129, dev/propuesta-midi.md): el diálogo
 * en el que se elige qué toca cada canal (en las seis voces de los AY o en
 * las pistas de muestras, con un WAV, una onda o una SoundFont), el kit de la batería, la
 * rejilla y el tempo, oyéndolo antes; y la conversión, con sdk/tools/music
 * (zxm_midi.c).
 */
#ifndef ZXV_TRACKER_MIDI_H
#define ZXV_TRACKER_MIDI_H

#include <QByteArray>
#include <QDialog>
#include <QString>

#include <cstdint>
#include <vector>

#include "tune.h"

extern "C" {
#include "zxm_song.h"
}

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace trk {

/* Si los bytes son de un MIDI. */
bool isMidi(const std::vector<uint8_t> &data);
/* Los sonidos de los ajustes: sus WAV (sus rutas, desde la carpeta del MIDI
 * si no son absolutas) y lo que sale de su SoundFont (por el programa y la
 * tecla de en medio de cada canal, del MIDI midi); lo que no se puede leer,
 * en w. Se liberan con zxm_midi_waves_free. */
void loadMidiWaves(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o,
                   zxm_midi_waves_t &ws, Warnings &w);
/* El .zxm de un MIDI con esos ajustes y esos WAV (vacío si no se puede: lo
 * dice w). */
std::vector<uint8_t> midiToZxm(const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o,
                               const zxm_midi_waves_t *waves, Warnings &w);
/* Lo mismo, leyendo los WAV. */
std::vector<uint8_t> midiToZxm(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o,
                               Warnings &w);
/* Los ajustes guardados junto al MIDI (path + ".json"); false si no hay o no
 * se entienden (y o queda con lo de por defecto). */
bool loadMidiMap(const QString &midiPath, zxm_midi_opts_t &o);
/* Los guarda (los de los canales que tienen notas); false si no se puede. */
bool saveMidiMap(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o);

} // namespace trk

class MidiDialog : public QDialog
{
    Q_OBJECT

public:
    MidiDialog(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &opts,
               QWidget *parent = nullptr);
    ~MidiDialog() override;
    zxm_midi_opts_t opts() const;
    /* Pone esos ajustes (para «Por defecto» y para las pruebas). */
    void setOpts(const zxm_midi_opts_t &o);
    /* Lo que sale ahora (el .zxm), y lo que dice al convertir. */
    std::vector<uint8_t> convert(trk::Warnings *w = nullptr) const;
    /* Las rutas de los WAV, como se guardan: desde la carpeta del MIDI. */
    QString relativePath(const QString &file) const;

signals:
    void play(const std::vector<uint8_t> &zxm);
    void stop();

private:
    struct Row {
        int channel;
        QComboBox *sound, *voices, *ins;
        QSpinBox *root, *octave;
        QCheckBox *drums;
        QString wav;            /* la ruta, como en el .json */
        int lastSound = 0;      /* para volver a él si no se elige un WAV */
    };
    void update();
    void soundChosen(Row &row);
    void editKit();
    void loadWaves();
    void setSoundText(Row &row);
    void chooseSf2();

    QString path_;
    std::vector<uint8_t> midi_;
    std::vector<Row> rows_;
    QString kit_[ZXM_KIT_COUNT];
    QString sf2_;               /* la SoundFont, como en el .json */
    bool kitSf2_ = false;
    QByteArray sf2Data_;        /* la SoundFont leída (y de qué ruta) */
    QString sf2Loaded_;
    zxm_midi_waves_t waves_;
    QString loaded_[16 + ZXM_KIT_COUNT];        /* de qué ruta es lo que hay en waves_ */
    trk::Warnings waveWarnings_;
    QComboBox *grid_;
    QCheckBox *pt3_;
    QSpinBox *free_;
    QPushButton *kitButton_, *sf2Button_, *sf2Clear_;
    QTableWidget *table_;
    QLabel *summary_;
    QPlainTextEdit *warnings_;
    QPushButton *ok_;
    bool updating_ = false;
};

#endif
