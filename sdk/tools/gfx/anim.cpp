/*
 * anim.cpp - La tira de la animación de zxv-gfx (ver anim.h).
 */
#include "anim.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include "panels.h"
#include "png.h"
#include "theme.h"

static const int THUMB = 48;

/* Un triángulo, a la izquierda o a la derecha. */
static QIcon arrowIcon(bool right)
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(themeColors().icon);
    p.drawPolygon(right ? QPolygon({ QPoint(4, 2), QPoint(13, 8), QPoint(4, 14) })
                        : QPolygon({ QPoint(12, 2), QPoint(3, 8), QPoint(12, 14) }));
    return QIcon(pm);
}

void AnimStrip::retheme()
{
    prev_->setIcon(arrowIcon(false));
    next_->setIcon(arrowIcon(true));
    rebuild();                          /* las miniaturas, con sus cuadros */
}

AnimStrip::AnimStrip(Editor *ed, QWidget *parent) : QWidget(parent), ed_(ed)
{
    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(8, 4, 8, 4);
    lay->setSpacing(4);
    auto *row = new QHBoxLayout;
    /* El rótulo cede el sitio: la tira no ensancha la ventana. */
    title_ = new QLabel;
    title_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    row->addWidget(title_, 1);
    row->addWidget(create_ = new QPushButton(tr("Animación desde aquí")));
    prev_ = new QToolButton;
    prev_->setIcon(arrowIcon(false));
    prev_->setToolTip(tr("El fotograma anterior (,)"));
    next_ = new QToolButton;
    next_->setIcon(arrowIcon(true));
    next_->setToolTip(tr("El fotograma siguiente (.)"));
    play_ = new QToolButton;
    play_->setText(tr("Ver"));
    play_->setCheckable(true);
    play_->setToolTip(tr("Verla en marcha en el lienzo (Espacio); un clic en el lienzo la para"));
    onion_ = new QCheckBox(tr("Papel cebolla"));
    onion_->setToolTip(tr("El fotograma anterior, calcado en azul debajo del que dibujas (O)"));
    for (QWidget *w : std::initializer_list<QWidget *>{ prev_, next_, play_, onion_ })
        row->addWidget(w);
    lay->addLayout(row);

    auto *row2 = new QHBoxLayout;
    frames_ = new QListWidget;
    frames_->setViewMode(QListView::IconMode);
    frames_->setFlow(QListView::LeftToRight);
    frames_->setWrapping(false);
    frames_->setMovement(QListView::Static);
    frames_->setIconSize(QSize(THUMB, THUMB));
    frames_->setSpacing(4);
    frames_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    frames_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    frames_->setFixedHeight(THUMB + 44);
    row2->addWidget(frames_, 1);
    dup_ = new QToolButton;
    dup_->setText(tr("Duplicar"));
    dup_->setToolTip(tr("Copia este fotograma en el siguiente, para retocarlo (Ctrl+D)"));
    row2->addWidget(dup_);
    lay->addLayout(row2);

    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, [this] {
        const Animation *a = ed_->animation();
        if (!a) {
            setPlaying(false);
            return;
        }
        step_ = (step_ + 1) % a->count;
        ed_->setPlaying(a->first + step_);
    });
    connect(prev_, &QToolButton::clicked, this, [this] { ed_->stepFrame(-1); });
    connect(next_, &QToolButton::clicked, this, [this] { ed_->stepFrame(1); });
    connect(play_, &QToolButton::toggled, this, &AnimStrip::setPlaying);
    connect(onion_, &QCheckBox::toggled, this, [this](bool on) { ed_->setOnion(on, ed_->onionNext()); });
    connect(create_, &QPushButton::clicked, this, [this] { ed_->addAnimation(ed_->index()); });
    connect(dup_, &QToolButton::clicked, this, &AnimStrip::duplicate);
    connect(frames_, &QListWidget::currentRowChanged, this, [this](int r) {
        if (r >= 0 && shownFirst_ >= 0)
            ed_->select(Section::Sprites, shownFirst_ + r);
    });
    connect(ed_, &Editor::selectionChanged, this, &AnimStrip::rebuild);
    connect(ed_, &Editor::animationsChanged, this, &AnimStrip::rebuild);
    connect(ed_, &Editor::documentChanged, this, &AnimStrip::refresh);
    connect(ed_, &Editor::viewChanged, this, [this] {
        QSignalBlocker block(onion_);
        onion_->setChecked(ed_->onion());
        if (ed_->playing() < 0 && timer_->isActive())      /* la paró un clic en el lienzo */
            setPlaying(false);
    });
    rebuild();
}

bool AnimStrip::playing() const
{
    return timer_->isActive();
}

void AnimStrip::setPlaying(bool on)
{
    const Animation *a = ed_->animation();
    if (on && (!a || a->count < 2))
        on = false;
    if (on) {
        step_ = ed_->index() - a->first;
        timer_->start(a->delay * 1000 / 60);
        ed_->setPlaying(a->first + step_);
    } else {
        timer_->stop();
        ed_->setPlaying(-1);
    }
    QSignalBlocker block(play_);
    play_->setChecked(on);
}

void AnimStrip::duplicate()
{
    if (ed_->section() != Section::Sprites)
        return;
    int i = ed_->index(), gap = ed_->duplicateGap();
    if (!ed_->image()) {
        emit message(tr("Aquí no hay ningún sprite que duplicar."));
        return;
    }
    if (gap < 0) {
        emit message(tr("No queda ningún sprite libre detrás de este."));
        return;
    }
    if (gap != i + 1) {
        /* El siguiente está ocupado: abrir hueco les cambia el número. */
        QString text = gap == i + 2
            ? tr("El sprite %1 está ocupado. Para duplicar este hay que abrir hueco: el sprite %1 pasa a ser el %2.")
                  .arg(i + 1).arg(i + 2)
            : tr("El sprite %1 está ocupado. Para duplicar este hay que abrir hueco: los sprites del %1 al %2 "
                 "pasan a ser del %3 al %4.").arg(i + 1).arg(gap - 1).arg(i + 2).arg(gap);
        text += QLatin1Char('\n') + tr("Los programas que los usen por su número tendrán que cambiar.");
        QMessageBox box(QMessageBox::Question, tr("Duplicar el fotograma"), text, QMessageBox::NoButton, this);
        QPushButton *yes = box.addButton(tr("Abrir hueco"), QMessageBox::AcceptRole);
        box.addButton(QMessageBox::Cancel);
        box.exec();
        if (box.clickedButton() != yes)
            return;
    }
    setPlaying(false);
    ed_->duplicateFrame();
}

void AnimStrip::rebuild()
{
    const Animation *a = ed_->animation();
    bool sprites = ed_->section() == Section::Sprites;
    if (!a && timer_->isActive())
        setPlaying(false);
    create_->setVisible(sprites && !a);
    create_->setEnabled(ed_->image() != nullptr);
    frames_->setVisible(a != nullptr);
    prev_->setEnabled(sprites);
    next_->setEnabled(sprites);
    play_->setEnabled(a && a->count > 1);
    onion_->setEnabled(a && a->count > 1);
    dup_->setVisible(a != nullptr);
    if (!a) {
        title_->setText(tr("Sin animación"));
        title_->setToolTip(tr("Este sprite no está en ninguna animación."));
        shownFirst_ = -1;
        shownCount_ = 0;
        QSignalBlocker block(frames_);
        frames_->clear();
        return;
    }
    title_->setText(a->count > 1 ? tr("Animación: sprites %1 a %2").arg(a->first).arg(a->first + a->count - 1)
                                 : tr("Animación: sprite %1").arg(a->first));
    title_->setToolTip(tr("Las imágenes y lo que dura cada una se cambian en la vista previa."));
    QSignalBlocker block(frames_);
    if (shownFirst_ != a->first || shownCount_ != a->count) {
        shownFirst_ = a->first;
        shownCount_ = a->count;
        frames_->clear();
        for (int i = 0; i < a->count; i++)
            frames_->addItem(new QListWidgetItem(QString::number(a->first + i)));
    }
    refresh();
    frames_->setCurrentRow(ed_->index() - a->first);
}

void AnimStrip::refresh()
{
    if (shownFirst_ < 0)
        return;
    const gfx::Document &doc = ed_->doc();
    for (int i = 0; i < frames_->count(); i++) {
        const gfx::Image &im = doc.sprites[shownFirst_ + i];
        frames_->item(i)->setIcon(QIcon(thumbnail(im.empty() ? QImage() : gfx::toQImage(im, true), THUMB, true)));
    }
}
