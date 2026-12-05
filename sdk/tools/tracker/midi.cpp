/*
 * midi.cpp - Convertir un MIDI (midi.h).
 */
#include "midi.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace trk {

bool isMidi(const std::vector<uint8_t> &data)
{
    return data.size() >= 4 && !std::memcmp(data.data(), "MThd", 4);
}

static void collect(void *ctx, const char *msg)
{
    static_cast<Warnings *>(ctx)->push_back(msg);
}

/* La ruta de un WAV de los ajustes: desde la carpeta del MIDI si no es absoluta. */
static QString resolve(const QString &midiPath, const QString &wav)
{
    if (wav.isEmpty() || QDir::isAbsolutePath(wav))
        return wav;
    return QFileInfo(midiPath).absoluteDir().filePath(wav);
}

/* Un WAV a w; si no se puede, lo dice en warn. */
static void readWave(const QString &file, zxm_wave_t &w, Warnings &warn)
{
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) {
        warn.push_back(QStringLiteral("%1: no se puede leer").arg(QDir::toNativeSeparators(file)).toStdString());
        return;
    }
    QByteArray d = f.readAll();
    const char *why = nullptr;
    if (zxm_wav_read(reinterpret_cast<const uint8_t *>(d.constData()), size_t(d.size()), &w, &why))
        warn.push_back(
            QStringLiteral("%1: %2").arg(QDir::toNativeSeparators(file), QString::fromUtf8(why)).toStdString());
}

/* Lo de la SoundFont (sf, ya leída) de un canal o de una pieza del kit. */
static void sf2Wave(const QByteArray &sf, const QString &file, int bank, int program, int key, zxm_wave_t &w,
                    Warnings &warn)
{
    const char *why = nullptr;
    if (zxm_sf2_wave(reinterpret_cast<const uint8_t *>(sf.constData()), size_t(sf.size()), bank, program, key, &w,
                     nullptr, &why))
        warn.push_back(
            QStringLiteral("%1: %2").arg(QDir::toNativeSeparators(file), QString::fromUtf8(why)).toStdString());
}

void loadMidiWaves(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o,
                   zxm_midi_waves_t &ws, Warnings &w)
{
    std::memset(&ws, 0, sizeof ws);
    for (int c = 0; c < 16; c++)
        if (o.ch[c].sound == ZXM_MIDI_WAV && o.ch[c].wav[0])
            readWave(resolve(midiPath, QString::fromUtf8(o.ch[c].wav)), ws.ch[c], w);
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        if (o.kit[k][0])
            readWave(resolve(midiPath, QString::fromUtf8(o.kit[k])), ws.kit[k], w);
    if (!o.sf2[0])
        return;
    QString file = resolve(midiPath, QString::fromUtf8(o.sf2));
    QFile f(file);
    zxm_midi_info_t info;
    if (!f.open(QIODevice::ReadOnly)) {
        w.push_back(QStringLiteral("%1: no se puede leer").arg(QDir::toNativeSeparators(file)).toStdString());
        return;
    }
    QByteArray sf = f.readAll();
    if (zxm_midi_info(midi.data(), midi.size(), &o, nullptr, &info))
        return;
    for (int c = 0; c < 16; c++)
        if (o.ch[c].sound == ZXM_MIDI_SF2 && info.ch[c].notes)
            sf2Wave(sf, file, 0, info.ch[c].program < 0 ? 0 : info.ch[c].program, info.ch[c].key, ws.ch[c], w);
    for (int k = 0; k < ZXM_KIT_COUNT && o.kit_sf2; k++)
        if (!o.kit[k][0])
            sf2Wave(sf, file, 128, 0, zxm_midi_kit_key(k), ws.kit[k], w);
}

std::vector<uint8_t> midiToZxm(const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o,
                               const zxm_midi_waves_t *waves, Warnings &w)
{
    std::vector<uint8_t> out;
    zxms_t *s = static_cast<zxms_t *>(std::malloc(sizeof(zxms_t)));
    if (!s)
        return out;
    if (!zxms_from_midi(s, midi.data(), midi.size(), &o, waves, collect, &w)) {
        size_t n = 0;
        uint8_t *z = zxms_save(s, &n);
        if (z)
            out.assign(z, z + n);
        std::free(z);
    }
    zxms_free(s);
    std::free(s);
    return out;
}

std::vector<uint8_t> midiToZxm(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o,
                               Warnings &w)
{
    zxm_midi_waves_t ws;
    loadMidiWaves(midiPath, midi, o, ws, w);
    std::vector<uint8_t> out = midiToZxm(midi, o, &ws, w);
    zxm_midi_waves_free(&ws);
    return out;
}

bool loadMidiMap(const QString &midiPath, zxm_midi_opts_t &o)
{
    zxm_midi_opts_init(&o);
    QFile f(midiPath + QStringLiteral(".json"));
    if (!f.open(QIODevice::ReadOnly))
        return false;
    QByteArray text = f.readAll();
    if (zxm_midi_map_read(text.constData(), size_t(text.size()), &o)) {
        zxm_midi_opts_init(&o);
        return false;
    }
    return true;
}

bool saveMidiMap(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &o)
{
    zxm_midi_info_t info;
    uint32_t channels = 0;
    if (!zxm_midi_info(midi.data(), midi.size(), &o, nullptr, &info))
        for (int c = 0; c < 16; c++)
            if (info.ch[c].notes)
                channels |= 1u << c;
    size_t n = zxm_midi_map_write(&o, channels, nullptr, 0);
    std::vector<char> text(n + 1);
    zxm_midi_map_write(&o, channels, text.data(), text.size());
    QSaveFile f(midiPath + QStringLiteral(".json"));
    return f.open(QIODevice::WriteOnly) && f.write(text.data(), qint64(n)) == qint64(n) && f.commit();
}

} // namespace trk

using namespace trk;

namespace {

/* La familia de General MIDI de un programa (0-127). */
QString family(int program)
{
    static const char *const names[16] = {
        QT_TRANSLATE_NOOP("MidiDialog", "pianos"),       QT_TRANSLATE_NOOP("MidiDialog", "percusión afinada"),
        QT_TRANSLATE_NOOP("MidiDialog", "órganos"),      QT_TRANSLATE_NOOP("MidiDialog", "guitarras"),
        QT_TRANSLATE_NOOP("MidiDialog", "bajos"),        QT_TRANSLATE_NOOP("MidiDialog", "cuerdas"),
        QT_TRANSLATE_NOOP("MidiDialog", "conjuntos"),    QT_TRANSLATE_NOOP("MidiDialog", "metales"),
        QT_TRANSLATE_NOOP("MidiDialog", "lengüetas"),    QT_TRANSLATE_NOOP("MidiDialog", "flautas"),
        QT_TRANSLATE_NOOP("MidiDialog", "solistas"),     QT_TRANSLATE_NOOP("MidiDialog", "fondos"),
        QT_TRANSLATE_NOOP("MidiDialog", "efectos"),      QT_TRANSLATE_NOOP("MidiDialog", "étnicos"),
        QT_TRANSLATE_NOOP("MidiDialog", "percusión"),    QT_TRANSLATE_NOOP("MidiDialog", "efectos de sonido"),
    };
    return MidiDialog::tr(names[(program & 127) / 8]);
}

QString templateName(int t)
{
    switch (t) {
    case ZXM_MIDI_FLAT: return MidiDialog::tr("Nota plana");
    case ZXM_MIDI_FADE: return MidiDialog::tr("Ataque y caída");
    case ZXM_MIDI_PLUCK: return MidiDialog::tr("Pulsación");
    case ZXM_MIDI_VIBRATO: return MidiDialog::tr("Vibrato");
    }
    return QString();
}

QString kitName(int k)
{
    switch (k) {
    case ZXM_KIT_KICK: return MidiDialog::tr("Bombo");
    case ZXM_KIT_TOMS: return MidiDialog::tr("Toms");
    case ZXM_KIT_SNARE: return MidiDialog::tr("Caja");
    case ZXM_KIT_HIHAT: return MidiDialog::tr("Charles");
    case ZXM_KIT_CYMBALS: return MidiDialog::tr("Platos");
    }
    return QString();
}

/* Un texto de los ajustes (char[ZXM_MIDI_PATH]). */
void putPath(char *d, const QString &s)
{
    QByteArray u = s.toUtf8();
    size_t n = std::min(size_t(u.size()), size_t(ZXM_MIDI_PATH - 1));
    std::memcpy(d, u.constData(), n);
    d[n] = 0;
}

QString wavFilter()
{
    return MidiDialog::tr("Sonidos WAV (*.wav);;Todos los ficheros (*)");
}

QString sf2Filter()
{
    return MidiDialog::tr("SoundFont (*.sf2);;Todos los ficheros (*)");
}

enum { C_CHANNEL, C_NAME, C_PROGRAM, C_NOTES, C_POLY, C_SOUND, C_ROOT, C_VOICES, C_INS, C_OCTAVE, C_DRUMS, C_COUNT };

} // namespace

MidiDialog::MidiDialog(const QString &midiPath, const std::vector<uint8_t> &midi, const zxm_midi_opts_t &opts,
                       QWidget *parent)
    : QDialog(parent), path_(midiPath), midi_(midi)
{
    std::memset(&waves_, 0, sizeof waves_);
    setWindowTitle(tr("Convertir un MIDI"));
    QString name = QFileInfo(midiPath).fileName();
    zxm_midi_info_t info;
    zxm_midi_info(midi_.data(), midi_.size(), &opts, nullptr, &info);

    auto *lay = new QVBoxLayout(this);
    auto *intro = new QLabel(tr("%1: %2 notas. ZX-V tiene seis voces en sus dos AY y doce pistas de muestras: elige "
                                "con qué suena y qué toca cada canal, y escúchalo antes de convertirlo. Lo que elijas "
                                "se guarda junto al MIDI (%3), para la próxima vez y para zxv-music.")
                                 .arg(name)
                                 .arg(info.notes)
                                 .arg(name + QStringLiteral(".json")));
    intro->setWordWrap(true);
    lay->addWidget(intro);

    auto *top = new QHBoxLayout;
    top->addWidget(new QLabel(tr("Rejilla:")));
    grid_ = new QComboBox;
    grid_->addItem(QString(), 0);       /* «Automática (n por negra)», en update */
    static const int grids[] = { 2, 3, 4, 6, 8, 12, 16 };
    for (int g : grids)
        grid_->addItem(tr("%1 filas por negra").arg(g), g);
    grid_->setToolTip(tr("Cuántas filas tiene una negra: 4 son semicorcheas; 3, 6 y 12 dan tresillos. Cada nota "
                         "empieza y acaba en la fila más cercana."));
    top->addWidget(grid_);
    pt3_ = new QCheckBox(tr("Al tempo de un PT3 (50 pasos por segundo)"));
    pt3_->setToolTip(tr("Para guardarla luego como .pt3: el tempo, el del PT3, y la velocidad que más se acerca "
                        "al del MIDI."));
    top->addWidget(pt3_);
    top->addStretch();
    lay->addLayout(top);
    top = new QHBoxLayout;          /* la segunda fila: las muestras */
    top->addWidget(new QLabel(tr("Libres para SAMPLE:")));
    free_ = new QSpinBox;
    free_->setRange(0, 96);
    free_->setSuffix(tr(" KB"));
    free_->setToolTip(tr("Lo que dejan libre las muestras de la canción de los 96 KB de la memoria de sonido, para "
                         "los sonidos de SAMPLE."));
    top->addWidget(free_);
    kitButton_ = new QPushButton(tr("Kit de batería…"));
    kitButton_->setToolTip(tr("Un WAV para el bombo, los toms, la caja, los charles y los platos: suenan en las "
                              "pistas de muestras; lo que no tenga WAV, con el ruido del AY."));
    top->addWidget(kitButton_);
    sf2Button_ = new QPushButton(tr("SoundFont…"));
    sf2Button_->setToolTip(tr("Una SoundFont (.sf2) de General MIDI: los canales con «SoundFont» cogen de ella el "
                              "sonido de su programa, y el kit, lo que no tenga WAV, de su batería."));
    sf2Clear_ = new QPushButton(tr("Sin SoundFont"));
    top->addWidget(sf2Button_);
    top->addWidget(sf2Clear_);
    top->addStretch();
    lay->addLayout(top);

    table_ = new QTableWidget(0, C_COUNT);
    table_->setHorizontalHeaderLabels({ tr("Canal"), tr("Nombre"), tr("Programa"), tr("Notas"), tr("A la vez"),
                                        tr("Sonido"), tr("Tecla del WAV"), tr("Voces"), tr("Instrumento AY"),
                                        tr("Octava"), tr("Batería") });
    table_->verticalHeader()->hide();
    table_->setSelectionMode(QAbstractItemView::NoSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auto text = [](const QString &t) {
        auto *item = new QTableWidgetItem(t);
        item->setFlags(Qt::ItemIsEnabled);
        return item;
    };
    for (int c = 0; c < 16; c++) {
        const zxm_midi_chan_info_t &ci = info.ch[c];
        if (!ci.notes)
            continue;
        int r = table_->rowCount();
        table_->insertRow(r);
        table_->setItem(r, C_CHANNEL, text(QString::number(c + 1)));
        table_->setItem(r, C_NAME, text(QString::fromLatin1(ci.name)));
        table_->setItem(r, C_PROGRAM, text(c == 9 ? tr("canal de batería")
                                           : ci.program < 0
                                               ? tr("1 · %1").arg(family(0))
                                               : tr("%1 · %2").arg(ci.program + 1).arg(family(ci.program))));
        table_->setItem(r, C_NOTES, text(QString::number(ci.notes)));
        table_->setItem(r, C_POLY, text(QString::number(ci.poly)));
        Row row;
        row.channel = c;
        row.sound = new QComboBox;
        row.voices = new QComboBox;
        row.ins = new QComboBox;
        row.root = new QSpinBox;
        row.octave = new QSpinBox;
        row.drums = new QCheckBox;
        row.sound->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        row.voices->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        row.ins->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        row.sound->addItem(tr("AY"), ZXM_MIDI_AY);
        row.sound->addItem(tr("WAV…"), ZXM_MIDI_WAV);
        row.sound->addItem(tr("Seno"), ZXM_MIDI_SINE);
        row.sound->addItem(tr("Sierra"), ZXM_MIDI_SAW);
        row.sound->addItem(tr("Triangular"), ZXM_MIDI_TRIANGLE);
        row.sound->addItem(tr("SoundFont"), ZXM_MIDI_SF2);
        row.sound->setToolTip(tr("En las voces de los AY, o en las pistas de muestras: con un WAV tuyo, con una "
                                 "onda que hace el conversor o con el sonido de su programa en la SoundFont."));
        row.root->setRange(0, 127);
        row.root->setSpecialValueText(tr("la suya"));
        row.root->setToolTip(tr("La tecla (60, el C central) que suena a la frecuencia del WAV; «la suya», la que "
                                "dice el WAV, o el C central."));
        row.voices->addItem(QString(), 0);      /* «Automáticas (n)», en update */
        row.voices->addItem(tr("Ninguna"), -1);
        for (int v = 1; v <= 12; v++)
            row.voices->addItem(QString::number(v), v);
        row.voices->setToolTip(tr("Cuántas notas a la vez puede tocar (hasta 6 en el AY y 12 en las muestras): las "
                                  "de un acorde que no caben no suenan (se pierden las de en medio)."));
        row.ins->addItem(tr("Por la familia: %1").arg(templateName(ci.family)), 0);
        for (int t = ZXM_MIDI_FLAT; t <= ZXM_MIDI_VIBRATO; t++)
            row.ins->addItem(templateName(t), t);
        row.octave->setRange(-4, 4);
        row.octave->setToolTip(tr("Octavas arriba (o abajo)."));
        row.drums->setToolTip(tr("Sus teclas son las de la batería de General MIDI: bombo, caja, charles, toms y "
                                 "platos, con el kit o con el ruido del AY."));
        table_->setCellWidget(r, C_SOUND, row.sound);
        table_->setCellWidget(r, C_ROOT, row.root);
        table_->setCellWidget(r, C_VOICES, row.voices);
        table_->setCellWidget(r, C_INS, row.ins);
        table_->setCellWidget(r, C_OCTAVE, row.octave);
        auto *box = new QWidget;                /* la casilla, centrada */
        auto *bl = new QHBoxLayout(box);
        bl->setContentsMargins(0, 0, 0, 0);
        bl->addWidget(row.drums, 0, Qt::AlignCenter);
        table_->setCellWidget(r, C_DRUMS, box);
        rows_.push_back(row);
    }
    lay->addWidget(table_, 1);

    summary_ = new QLabel;
    summary_->setWordWrap(true);
    lay->addWidget(summary_);
    warnings_ = new QPlainTextEdit;
    warnings_->setReadOnly(true);
    warnings_->setMaximumHeight(90);
    lay->addWidget(warnings_);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    ok_ = buttons->button(QDialogButtonBox::Ok);
    ok_->setText(tr("Convertir"));
    auto *listen = buttons->addButton(tr("Escuchar"), QDialogButtonBox::ActionRole);
    auto *quiet = buttons->addButton(tr("Parar"), QDialogButtonBox::ActionRole);
    auto *reset = buttons->addButton(tr("Por defecto"), QDialogButtonBox::ResetRole);
    connect(listen, &QPushButton::clicked, this, [this] {
        std::vector<uint8_t> z = convert();
        if (!z.empty())
            emit play(z);
    });
    connect(quiet, &QPushButton::clicked, this, &MidiDialog::stop);
    connect(reset, &QPushButton::clicked, this, [this] {
        zxm_midi_opts_t o;
        zxm_midi_opts_init(&o);
        setOpts(o);
    });
    connect(kitButton_, &QPushButton::clicked, this, &MidiDialog::editKit);
    connect(sf2Button_, &QPushButton::clicked, this, &MidiDialog::chooseSf2);
    connect(sf2Clear_, &QPushButton::clicked, this, [this] {
        sf2_.clear();
        update();
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(this, &QDialog::finished, this, &MidiDialog::stop);
    lay->addWidget(buttons);

    for (size_t i = 0; i < rows_.size(); i++) {
        Row &row = rows_[i];
        connect(row.sound, &QComboBox::activated, this, [this, i] { soundChosen(rows_[i]); });
        connect(row.sound, &QComboBox::currentIndexChanged, this, &MidiDialog::update);
        connect(row.root, &QSpinBox::valueChanged, this, &MidiDialog::update);
        connect(row.voices, &QComboBox::currentIndexChanged, this, &MidiDialog::update);
        connect(row.ins, &QComboBox::currentIndexChanged, this, &MidiDialog::update);
        connect(row.octave, &QSpinBox::valueChanged, this, &MidiDialog::update);
        connect(row.drums, &QCheckBox::toggled, this, &MidiDialog::update);
    }
    connect(grid_, &QComboBox::currentIndexChanged, this, &MidiDialog::update);
    connect(pt3_, &QCheckBox::toggled, this, &MidiDialog::update);
    connect(free_, &QSpinBox::valueChanged, this, &MidiDialog::update);
    setOpts(opts);
    /* Los anchos, ya con los textos de «automático» puestos; el nombre se estira. */
    table_->resizeColumnsToContents();
    table_->horizontalHeader()->setSectionResizeMode(C_NAME, QHeaderView::Stretch);
    resize(std::max(900, table_->horizontalHeader()->length() + 40), 580);
}

MidiDialog::~MidiDialog()
{
    zxm_midi_waves_free(&waves_);
}

QString MidiDialog::relativePath(const QString &file) const
{
    QString rel = QFileInfo(path_).absoluteDir().relativeFilePath(file);
    return rel.startsWith(QStringLiteral("..")) ? QDir::fromNativeSeparators(file) : rel;
}

zxm_midi_opts_t MidiDialog::opts() const
{
    zxm_midi_opts_t o;
    zxm_midi_opts_init(&o);
    o.grid = grid_->currentData().toInt();
    o.pt3 = pt3_->isChecked();
    o.free_kb = free_->value();
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        putPath(o.kit[k], kit_[k]);
    putPath(o.sf2, sf2_);
    o.kit_sf2 = kitSf2_;
    for (const Row &row : rows_) {
        zxm_midi_chan_t &x = o.ch[row.channel];
        x.voices = row.voices->currentData().toInt();
        x.ins = row.ins->currentData().toInt();
        x.octave = row.octave->value();
        x.sound = row.sound->currentData().toInt();
        x.root = row.root->value();
        putPath(x.wav, row.wav);
        /* La batería, solo si no es lo de por defecto (el canal 10). */
        bool usual = row.channel == 9;
        x.drums = row.drums->isChecked() == usual ? 0 : row.drums->isChecked() ? 1 : -1;
    }
    return o;
}

void MidiDialog::setSoundText(Row &row)
{
    row.sound->setItemText(1, row.wav.isEmpty() ? tr("WAV…") : tr("WAV: %1").arg(QFileInfo(row.wav).fileName()));
}

void MidiDialog::setOpts(const zxm_midi_opts_t &o)
{
    updating_ = true;
    int g = grid_->findData(o.grid);
    grid_->setCurrentIndex(g >= 0 ? g : 0);
    pt3_->setChecked(o.pt3);
    free_->setValue(o.free_kb);
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        kit_[k] = QString::fromUtf8(o.kit[k]);
    sf2_ = QString::fromUtf8(o.sf2);
    kitSf2_ = o.kit_sf2 != 0;
    for (Row &row : rows_) {
        const zxm_midi_chan_t &x = o.ch[row.channel];
        row.wav = QString::fromUtf8(x.wav);
        setSoundText(row);
        int s = row.sound->findData(x.sound);
        row.sound->setCurrentIndex(s >= 0 ? s : 0);
        row.lastSound = row.sound->currentIndex();
        row.root->setValue(x.root);
        int v = row.voices->findData(x.voices);
        row.voices->setCurrentIndex(v >= 0 ? v : 0);
        int i = row.ins->findData(x.ins);
        row.ins->setCurrentIndex(i >= 0 ? i : 0);
        row.octave->setValue(x.octave);
        row.drums->setChecked(x.drums > 0 || (x.drums == 0 && row.channel == 9));
    }
    updating_ = false;
    update();
}

/* Al elegir «WAV…» con el ratón: cuál; si no se elige ninguno, se queda
 * como estaba. */
void MidiDialog::soundChosen(Row &row)
{
    if (row.sound->currentData().toInt() != ZXM_MIDI_WAV) {
        row.lastSound = row.sound->currentIndex();
        return;
    }
    QString start = row.wav.isEmpty() ? QFileInfo(path_).absolutePath() : resolve(path_, row.wav);
    QString file = QFileDialog::getOpenFileName(this, tr("El WAV del canal %1").arg(row.channel + 1), start,
                                                wavFilter());
    if (file.isEmpty()) {
        if (row.wav.isEmpty())
            row.sound->setCurrentIndex(row.lastSound);
        return;
    }
    row.wav = relativePath(file);
    row.lastSound = row.sound->currentIndex();
    setSoundText(row);
    update();
}

void MidiDialog::chooseSf2()
{
    QString start = sf2_.isEmpty() ? QFileInfo(path_).absolutePath() : resolve(path_, sf2_);
    QString file = QFileDialog::getOpenFileName(this, tr("La SoundFont"), start, sf2Filter());
    if (file.isEmpty())
        return;
    sf2_ = relativePath(file);
    update();
}

void MidiDialog::editKit()
{
    QDialog d(this);
    d.setWindowTitle(tr("Kit de batería"));
    auto *lay = new QVBoxLayout(&d);
    auto *intro = new QLabel(tr("Un WAV por pieza: suena en las pistas de muestras, a su altura (los toms, según la "
                                "tecla). Lo que no tenga WAV suena con el ruido del AY."));
    intro->setWordWrap(true);
    lay->addWidget(intro);
    auto *grid = new QGridLayout;
    QString chosen[ZXM_KIT_COUNT];
    QLabel *labels[ZXM_KIT_COUNT];
    for (int k = 0; k < ZXM_KIT_COUNT; k++) {
        chosen[k] = kit_[k];
        grid->addWidget(new QLabel(kitName(k)), k, 0);
        labels[k] = new QLabel;
        grid->addWidget(labels[k], k, 1);
        auto *pick = new QPushButton(tr("Elegir…"));
        auto *none = new QPushButton(tr("Quitar"));
        grid->addWidget(pick, k, 2);
        grid->addWidget(none, k, 3);
        auto show = [&chosen, &labels, k] {
            labels[k]->setText(chosen[k].isEmpty() ? tr("(con el AY)") : QFileInfo(chosen[k]).fileName());
        };
        show();
        connect(pick, &QPushButton::clicked, &d, [this, &d, &chosen, k, show] {
            QString start = chosen[k].isEmpty() ? QFileInfo(path_).absolutePath() : resolve(path_, chosen[k]);
            QString file = QFileDialog::getOpenFileName(&d, kitName(k), start, wavFilter());
            if (!file.isEmpty()) {
                chosen[k] = relativePath(file);
                show();
            }
        });
        connect(none, &QPushButton::clicked, &d, [&chosen, k, show] {
            chosen[k].clear();
            show();
        });
    }
    grid->setColumnStretch(1, 1);
    lay->addLayout(grid);
    auto *fromSf2 = new QCheckBox(tr("Lo que no tenga WAV, de la batería de la SoundFont"));
    fromSf2->setChecked(kitSf2_);
    fromSf2->setEnabled(!sf2_.isEmpty());
    lay->addWidget(fromSf2);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    lay->addWidget(buttons);
    d.resize(520, d.sizeHint().height());
    if (d.exec() != QDialog::Accepted)
        return;
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        kit_[k] = chosen[k];
    kitSf2_ = fromSf2->isChecked();
    update();
}

/* Los sonidos de lo elegido (sus WAV y lo de la SoundFont): solo los que
 * han cambiado; la SoundFont, una vez (puede ser grande). */
void MidiDialog::loadWaves()
{
    waveWarnings_.clear();
    QString sf2File = resolve(path_, sf2_);
    if (sf2File != sf2Loaded_) {
        sf2Data_.clear();
        sf2Loaded_ = sf2File;
        QFile f(sf2File);
        if (!sf2File.isEmpty() && f.open(QIODevice::ReadOnly))
            sf2Data_ = f.readAll();
    }
    if (!sf2File.isEmpty() && sf2Data_.isEmpty())
        waveWarnings_.push_back(
            QStringLiteral("%1: no se puede leer").arg(QDir::toNativeSeparators(sf2File)).toStdString());
    zxm_midi_opts_t o = opts();
    zxm_midi_info_t info;
    bool have = !zxm_midi_info(midi_.data(), midi_.size(), &o, nullptr, &info);
    /* Cada hueco, con lo que tiene que tener (una clave: el WAV, o el
     * programa y la tecla de la SoundFont). */
    auto keep = [this, &sf2File](int slot, const QString &key, zxm_wave_t &w, const QString &wav, int bank,
                                 int program, int note) {
        if (key == loaded_[slot] && (w.pcm || key.isEmpty()))
            return;
        zxm_wave_free(&w);
        loaded_[slot] = key;
        if (!wav.isEmpty())
            readWave(wav, w, waveWarnings_);
        else if (!key.isEmpty() && !sf2Data_.isEmpty())
            sf2Wave(sf2Data_, sf2File, bank, program, note, w, waveWarnings_);
    };
    for (int c = 0; c < 16; c++) {
        int sound = ZXM_MIDI_AY;
        QString wav;
        for (const Row &row : rows_)
            if (row.channel == c) {
                sound = row.sound->currentData().toInt();
                wav = row.wav;
            }
        int program = have && info.ch[c].program >= 0 ? info.ch[c].program : 0, note = have ? info.ch[c].key : 60;
        if (sound == ZXM_MIDI_WAV && !wav.isEmpty())
            keep(c, QStringLiteral("wav:") + resolve(path_, wav), waves_.ch[c], resolve(path_, wav), 0, 0, 0);
        else if (sound == ZXM_MIDI_SF2 && !sf2File.isEmpty())
            keep(c, QStringLiteral("sf2:%1:%2:%3").arg(sf2File).arg(program).arg(note), waves_.ch[c], QString(), 0,
                 program, note);
        else
            keep(c, QString(), waves_.ch[c], QString(), 0, 0, 0);
    }
    for (int k = 0; k < ZXM_KIT_COUNT; k++) {
        if (!kit_[k].isEmpty())
            keep(16 + k, QStringLiteral("wav:") + resolve(path_, kit_[k]), waves_.kit[k], resolve(path_, kit_[k]), 0,
                 0, 0);
        else if (kitSf2_ && !sf2File.isEmpty())
            keep(16 + k, QStringLiteral("sf2:%1:kit").arg(sf2File), waves_.kit[k], QString(), 128, 0,
                 zxm_midi_kit_key(k));
        else
            keep(16 + k, QString(), waves_.kit[k], QString(), 0, 0, 0);
    }
}

std::vector<uint8_t> MidiDialog::convert(Warnings *w) const
{
    Warnings dummy;
    Warnings &out = w ? *w : dummy;
    out.insert(out.end(), waveWarnings_.begin(), waveWarnings_.end());
    return midiToZxm(midi_, opts(), &waves_, out);
}

/* Lo que sale con lo elegido: lo de «automático», el resumen y los avisos. */
void MidiDialog::update()
{
    if (updating_)
        return;
    loadWaves();
    zxm_midi_opts_t o = opts();
    zxm_midi_info_t info;
    if (zxm_midi_info(midi_.data(), midi_.size(), &o, &waves_, &info)) {
        summary_->setText(tr("No se puede convertir."));
        ok_->setEnabled(false);
        return;
    }
    grid_->setItemText(0, tr("Automática (%1 por negra)").arg(info.auto_grid));
    bool anyDrums = false;
    for (const Row &row : rows_) {
        const zxm_midi_chan_info_t &ci = info.ch[row.channel];
        row.voices->setItemText(0, tr("Automáticas (%1)").arg(ci.voices));
        int sound = row.sound->currentData().toInt();
        row.sound->setEnabled(!ci.drums);
        row.ins->setEnabled(!ci.drums && sound == ZXM_MIDI_AY);
        row.root->setEnabled(!ci.drums && sound == ZXM_MIDI_WAV);
        row.octave->setEnabled(!ci.drums);
        anyDrums |= ci.drums != 0;
    }
    kitButton_->setEnabled(anyDrums);
    int kitted = 0;
    for (int k = 0; k < ZXM_KIT_COUNT; k++)
        kitted += !kit_[k].isEmpty();
    kitButton_->setText(kitted ? tr("Kit de batería (%1)…").arg(kitted) : tr("Kit de batería…"));
    sf2Button_->setText(sf2_.isEmpty() ? tr("SoundFont…") : tr("SoundFont: %1").arg(QFileInfo(sf2_).fileName()));
    sf2Clear_->setEnabled(!sf2_.isEmpty());
    QString text = tr("Usa %1 de las 6 voces").arg(info.voices);
    if (info.smp_tracks)
        text += tr(" y %1 de las 12 pistas de muestras (las muestras, %2 KB de %3)")
                    .arg(info.smp_tracks)
                    .arg((info.smp_bytes + 1023) / 1024)
                    .arg(info.smp_budget / 1024);
    text += tr(". Rejilla de %1 por negra").arg(info.grid);
    if (info.missed)
        text += tr(" (%1 notas fuera, van a la fila más cercana)").arg(info.missed);
    text += tr(". Velocidad %1 y tempo %2 (el MIDI empieza a %3 negras por minuto).")
                .arg(info.speed)
                .arg(info.tempo)
                .arg(info.bpm);
    if (info.dropped)
        text += tr(" %1 notas no caben y no suenan.").arg(info.dropped);
    summary_->setText(text);
    Warnings w;
    bool ok = !convert(&w).empty();
    QStringList lines;
    for (const std::string &s : w)
        lines << QString::fromStdString(s);
    warnings_->setPlainText(lines.join(QLatin1Char('\n')));
    ok_->setEnabled(ok);
}
