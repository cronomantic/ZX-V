/*
 * aylist.cpp - La lista de los instrumentos del AY y de los ornamentos, y
 * traerlos de otra canción (D281).
 */
#include "aylist.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

#include "editor.h"

using namespace trk;

namespace {

const int ICON_W = 66, ICON_H = 18;
const QColor Tone(0x9e, 0xd8, 0x7a), Noise(0xe0, 0x9a, 0x60), Env(0x7c, 0xc4, 0xd8), Loop(0xe6, 0xcf, 0x6a);

/* Las notas de los patrones de un AY que usan cada instrumento y cada ornamento. */
void countUses(const Tune &t, int chip, int samples[SAMPLES], int ornaments[ORNAMENTS])
{
    std::fill(samples, samples + SAMPLES, 0);
    std::fill(ornaments, ornaments + ORNAMENTS, 0);
    for (const Pattern &p : t.ayPatterns[size_t(chip)])
        for (const Row &row : p.rows)
            for (const Cell &c : row.ch) {
                if (c.sample > 0 && c.sample < SAMPLES)
                    samples[c.sample]++;
                if (c.orn >= 0 && c.orn < ORNAMENTS)
                    ornaments[c.orn]++;
            }
}

}

AyList::AyList(Kind kind, QWidget *parent) : QListWidget(parent), kind_(kind)
{
    setIconSize(QSize(ICON_W, ICON_H));
    setUniformItemSizes(true);
    setFocusPolicy(Qt::ClickFocus);
}

QString AyList::digit(int index)
{
    return QString(QChar("0123456789ABCDEFGHIJKLMNOPQRSTUV"[index & 31]));
}

/* El volumen de cada paso, de izquierda a derecha: en verde con tono, en
 * naranja solo con ruido, y entero y en azul con la envolvente (el volumen
 * lo lleva ella). Una raya marca la vuelta. */
QPixmap AyList::samplePixmap(const Sample &s)
{
    QPixmap pm(ICON_W, ICON_H);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    int n = int(s.lines.size());
    if (!n)
        return pm;
    double w = std::min(5.0, double(ICON_W - 2) / n);
    for (int i = 0; i < n; i++) {
        const SampleLine &l = s.lines[size_t(i)];
        int h = l.envOn() ? ICON_H - 2 : l.volume() * (ICON_H - 2) / 15;
        QColor c = l.envOn() ? Env : l.toneOn() ? Tone : l.noiseOn() ? Noise : Tone.darker(250);
        int x = 1 + int(i * w), x2 = 1 + int((i + 1) * w);
        if (h > 0)
            p.fillRect(x, ICON_H - 1 - h, std::max(1, x2 - x), h, c);
        if (i == s.loop && n > 1)
            p.fillRect(x, 0, 1, ICON_H, Loop);
    }
    return pm;
}

/* Los semitonos de cada paso, alrededor de una raya en medio. */
QPixmap AyList::ornamentPixmap(const Ornament &o)
{
    QPixmap pm(ICON_W, ICON_H);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    int n = int(o.offsets.size());
    if (!n)
        return pm;
    int top = 1;
    for (int v : o.offsets)
        top = std::max(top, std::abs(v));
    double w = std::min(8.0, double(ICON_W - 2) / n);
    int mid = ICON_H / 2;
    p.fillRect(1, mid, int(n * w), 1, Tone.darker(250));
    for (int i = 0; i < n; i++) {
        int h = o.offsets[size_t(i)] * (mid - 1) / top;
        int x = 1 + int(i * w), x2 = 1 + int((i + 1) * w);
        if (h > 0)
            p.fillRect(x, mid - h, std::max(1, x2 - x), h, Env);
        else if (h < 0)
            p.fillRect(x, mid + 1, std::max(1, x2 - x), -h, Noise);
        if (i == o.loop && n > 1)
            p.fillRect(x, 0, 1, ICON_H, Loop);
    }
    return pm;
}

QString AyList::sampleSummary(const Sample &s)
{
    if (s.lines.empty())
        return tr("vacío");
    bool noise = false, env = false;
    for (const SampleLine &l : s.lines) {
        noise = noise || l.noiseOn();
        env = env || l.envOn();
    }
    QString t = s.lines.size() == 1 ? tr("1 línea") : tr("%1 líneas").arg(s.lines.size());
    if (s.lines.size() > 1)
        t += tr(", vuelta %1").arg(s.loop);
    if (noise)
        t += tr(", ruido");
    if (env)
        t += tr(", envolvente");
    return t;
}

QString AyList::ornamentSummary(const Ornament &o)
{
    if (o.offsets.empty())
        return tr("vacío");
    QStringList v;
    for (size_t i = 0; i < o.offsets.size() && i < 6; i++)
        v << QString::number(o.offsets[i]);
    QString t = v.join(' ');
    if (o.offsets.size() > 6)
        t += QStringLiteral(" …");
    if (o.offsets.size() > 1)
        t += tr(", vuelta %1").arg(o.loop);
    return t;
}

void AyList::showBank(const Tune &t, int chip, bool uses)
{
    const AyBank &b = t.ay[size_t(std::clamp(chip, 0, 1))];
    int us[SAMPLES], uo[ORNAMENTS];
    countUses(t, std::clamp(chip, 0, 1), us, uo);
    int n = kind_ == Samples ? SAMPLES - 1 : ORNAMENTS;
    while (count() < n)
        addItem(new QListWidgetItem);
    for (int row = 0; row < n; row++) {
        int i = row + first();
        bool empty = kind_ == Samples ? b.samples[size_t(i)].lines.empty() : b.ornaments[size_t(i)].offsets.empty();
        QString text = digit(i) + QStringLiteral("   ") +
                       (kind_ == Samples ? sampleSummary(b.samples[size_t(i)]) : ornamentSummary(b.ornaments[size_t(i)]));
        int used = kind_ == Samples ? us[i] : uo[i];
        /* El ornamento 0 es el de las notas que no llevan ninguno: no se cuenta. */
        if (uses && !empty && !(kind_ == Ornaments && i == 0))
            text += QStringLiteral(" · ") + (used == 0 ? tr("sin usar") : used == 1 ? tr("1 nota") : tr("%1 notas").arg(used));
        QListWidgetItem *it = item(row);
        it->setText(text);
        it->setIcon(kind_ == Samples ? samplePixmap(b.samples[size_t(i)]) : ornamentPixmap(b.ornaments[size_t(i)]));
        it->setForeground(empty ? palette().brush(QPalette::Disabled, QPalette::Text) : palette().brush(QPalette::Text));
    }
}

/* --- Traer de otra canción ------------------------------------------------------ */

AyImportDialog::AyImportDialog(const Tune &from, AyList::Kind kind, const QString &name, QWidget *parent)
    : QDialog(parent)
{
    bool smp = kind == AyList::Samples;
    setWindowTitle(smp ? tr("Instrumentos AY de otra canción") : tr("Ornamentos de otra canción"));
    auto *lay = new QVBoxLayout(this);
    lay->addWidget(new QLabel((smp ? tr("Los instrumentos AY de %1. Marca los que quieres traer: van a los huecos vacíos.")
                                   : tr("Los ornamentos de %1. Marca los que quieres traer: van a los huecos vacíos."))
                                  .arg(name)));
    list_ = new QListWidget;
    list_->setIconSize(QSize(ICON_W, ICON_H));
    for (int chip = 0; chip < from.chips && chip < 2; chip++) {
        const AyBank &b = from.ay[size_t(chip)];
        for (int i = smp ? 1 : 1; i < (smp ? SAMPLES : ORNAMENTS); i++) {
            bool empty = smp ? b.samples[size_t(i)].lines.empty() : b.ornaments[size_t(i)].offsets.empty();
            if (empty)
                continue;
            QString text = (from.chips > 1 ? tr("AY %1, ").arg(chip + 1) : QString()) + AyList::digit(i) + QStringLiteral("   ") +
                           (smp ? AyList::sampleSummary(b.samples[size_t(i)]) : AyList::ornamentSummary(b.ornaments[size_t(i)]));
            auto *it = new QListWidgetItem(smp ? QIcon(AyList::samplePixmap(b.samples[size_t(i)]))
                                               : QIcon(AyList::ornamentPixmap(b.ornaments[size_t(i)])),
                                           text);
            it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
            it->setCheckState(Qt::Unchecked);
            it->setData(Qt::UserRole, chip * 256 + i);
            list_->addItem(it);
        }
    }
    lay->addWidget(list_, 1);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QPushButton *all = buttons->addButton(tr("Todos"), QDialogButtonBox::ActionRole);
    connect(all, &QPushButton::clicked, this, [this] {
        for (int i = 0; i < list_->count(); i++)
            list_->item(i)->setCheckState(Qt::Checked);
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    lay->addWidget(buttons);
    resize(460, 420);
}

int AyImportDialog::count() const
{
    return list_->count();
}

std::vector<AyImportDialog::Pick> AyImportDialog::picked() const
{
    std::vector<Pick> out;
    for (int i = 0; i < list_->count(); i++)
        if (list_->item(i)->checkState() == Qt::Checked) {
            int v = list_->item(i)->data(Qt::UserRole).toInt();
            out.push_back({ v / 256, v % 256 });
        }
    return out;
}

std::vector<AyBrought> ayBring(Editor *ed, const Tune &from, AyList::Kind kind,
                               const std::vector<AyImportDialog::Pick> &picks, int *left)
{
    std::vector<AyBrought> out;
    bool smp = kind == AyList::Samples;
    int n = smp ? SAMPLES : ORNAMENTS;
    /* Los huecos, antes de tocar nada. */
    std::vector<int> free;
    for (int i = 1; i < n; i++)
        if (smp ? ed->bank().samples[size_t(i)].lines.empty() : ed->bank().ornaments[size_t(i)].offsets.empty())
            free.push_back(i);
    size_t fits = std::min(free.size(), picks.size());
    if (left)
        *left = int(picks.size() - fits);
    if (!fits)
        return out;
    ed->begin(Editor::Everything);
    for (size_t k = 0; k < fits; k++) {
        const AyBank &src = from.ay[size_t(std::clamp(picks[k].chip, 0, 1))];
        int i = std::clamp(picks[k].index, 0, n - 1);
        if (smp)
            ed->bank().samples[size_t(free[k])] = src.samples[size_t(i)];
        else
            ed->bank().ornaments[size_t(free[k])] = src.ornaments[size_t(i)];
        out.push_back({ picks[k].chip, i, free[k] });
    }
    ed->changed(Editor::Everything);
    return out;
}

std::string ayText(const Editor *ed, AyList::Kind kind)
{
    return kind == AyList::Samples ? sampleText(ed->bank().samples[size_t(ed->sample())])
                                   : ornamentText(ed->bank().ornaments[size_t(ed->ornament())]);
}

int ayPutText(Editor *ed, AyList::Kind kind, const std::string &text)
{
    if (kind == AyList::Samples) {
        Sample s;
        if (int r = sampleFromText(text, s))
            return r;
        ed->begin(Editor::SamplePart, ed->chip(), ed->sample());
        ed->bank().samples[size_t(ed->sample())] = s;
        ed->changed(Editor::SamplePart);
    } else {
        Ornament o;
        if (int r = ornamentFromText(text, o))
            return r;
        ed->begin(Editor::OrnamentPart, ed->chip(), ed->ornament());
        ed->bank().ornaments[size_t(ed->ornament())] = o;
        ed->changed(Editor::OrnamentPart);
    }
    return 0;
}
