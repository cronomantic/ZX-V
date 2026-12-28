/*
 * canvas.cpp - Los lienzos de zxv-gfx (ver canvas.h).
 */
#include "canvas.h"
#include "theme.h"

#include <QHash>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>
#include <QScrollBar>
#include <algorithm>

#include "png.h"

static const int MARGIN = 8;            /* alrededor de la imagen */
#define BACK (themeColors().back)       /* alrededor de la imagen: del tema (theme.h) */

/* El rectángulo entre dos esquinas, las dos dentro y en el orden que sea.
 * (QRect(a, b).normalized() no vale: hacia atrás quita una fila y una
 * columna por cada lado.) */
static QRect span(QPoint a, QPoint b)
{
    return QRect(QPoint(std::min(a.x(), b.x()), std::min(a.y(), b.y())),
                 QPoint(std::max(a.x(), b.x()), std::max(a.y(), b.y())));
}

/* --- Canvas -------------------------------------------------------------------- */

Canvas::Canvas(Editor *ed, QWidget *parent) : QWidget(parent), ed_(ed)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    connect(ed_, &Editor::documentChanged, this, [this] {
        updateSize();
        update();
    });
    connect(ed_, &Editor::selectionChanged, this, [this] {
        updateSize();
        update();
    });
}

int Canvas::marginAt(int) const
{
    return MARGIN;
}

QRect Canvas::contentRect() const
{
    QSize s = contentSize() * zoom_;
    return QRect(margin(), margin(), s.width(), s.height());
}

QScrollArea *Canvas::scrollArea() const
{
    for (QWidget *w = parentWidget(); w; w = w->parentWidget())
        if (auto *a = qobject_cast<QScrollArea *>(w))
            return a;
    return nullptr;
}

void Canvas::updateSize()
{
    QSize s = contentSize() * zoom_;
    if (s.isEmpty())
        setFixedSize(460, 120);         /* el sitio para decir que está vacío */
    else
        setFixedSize(s.width() + 2 * margin(), s.height() + 2 * margin());
}

void Canvas::paintEmpty(QPainter &p)
{
    p.setPen(themeColors().emptyText);
    p.drawText(rect().adjusted(16, 0, -16, 0), Qt::AlignCenter | Qt::TextWordWrap, emptyText());
}

void Canvas::setZoom(int zoom, QPoint at)
{
    zoom = std::clamp(zoom, minZoom(), maxZoom());
    if (zoom == zoom_)
        return;
    QScrollArea *area = scrollArea();
    if (at.x() < 0 && area)
        at = mapFrom(area->viewport(), area->viewport()->rect().center());
    /* El punto de la imagen bajo at, y dónde está en la vista. */
    QPointF img = QPointF(at - QPoint(margin(), margin())) / zoom_;
    QPoint inView = area ? mapTo(area->viewport(), at) : QPoint();
    zoom_ = zoom;
    updateSize();
    if (area) {
        QPoint now = QPoint(margin(), margin()) + (img * zoom_).toPoint();
        area->horizontalScrollBar()->setValue(now.x() - inView.x());
        area->verticalScrollBar()->setValue(now.y() - inView.y());
    }
    update();
    emit zoomChanged(zoom_);
}

void Canvas::zoomBy(int steps)
{
    static const int levels[] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64 };
    int i = 0;
    while (i < 11 && levels[i] < zoom_)
        i++;
    i = std::clamp(i + steps, 0, 11);
    setZoom(levels[i]);
}

void Canvas::fit()
{
    QScrollArea *area = scrollArea();
    QSize c = contentSize();
    if (!area || c.isEmpty())
        return;
    QSize v = area->viewport()->size();
    int z = std::min(maxZoom(), 32);
    /* El mayor con el que cabe con lo de alrededor (que cambia con el zoom). */
    while (z > minZoom() &&
           (c.width() * z + 2 * marginAt(z) > v.width() || c.height() * z + 2 * marginAt(z) > v.height()))
        z--;
    setZoom(z);
}

void Canvas::setGrid(bool on)
{
    grid_ = on;
    update();
}

void Canvas::checker(QPainter &p, const QRect &r)
{
    p.fillRect(r, themeColors().checkA);
    for (int y = r.top(); y <= r.bottom(); y += 8)
        for (int x = r.left() + ((y - r.top()) / 8 & 1) * 8; x <= r.right(); x += 16)
            p.fillRect(QRect(x, y, 8, 8) & r, themeColors().checkB);
}

void Canvas::wheelEvent(QWheelEvent *e)
{
    if (e->modifiers() & Qt::ControlModifier) {
        int steps = e->angleDelta().y() > 0 ? 1 : -1;
        static const int levels[] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64 };
        int i = 0;
        while (i < 11 && levels[i] < zoom_)
            i++;
        setZoom(levels[std::clamp(i + steps, 0, 11)], e->position().toPoint());
        e->accept();
    } else {
        e->ignore();
    }
}

void Canvas::pan(QMouseEvent *e)
{
    QScrollArea *area = scrollArea();
    if (!area)
        return;
    QPoint d = e->globalPosition().toPoint() - panFrom_;
    panFrom_ = e->globalPosition().toPoint();
    area->horizontalScrollBar()->setValue(area->horizontalScrollBar()->value() - d.x());
    area->verticalScrollBar()->setValue(area->verticalScrollBar()->value() - d.y());
}

void Canvas::leaveEvent(QEvent *)
{
    emit hover(QString());
}

/* --- PixelCanvas ----------------------------------------------------------------- */

PixelCanvas::PixelCanvas(Editor *ed, QWidget *parent) : Canvas(ed, parent)
{
    /* Lo pegado sin dejar se queda en su imagen, no en la que se elige ahora. */
    connect(ed_, &Editor::leaving, this, &PixelCanvas::commit);
    connect(ed_, &Editor::selectionChanged, this, [this] {
        sel_ = QRect();
        preview_ = gfx::Image();
        button_ = -1;
        penLast_ = QPoint(-1, -1);
    });
    connect(ed_, &Editor::drawingChanged, this, QOverload<>::of(&QWidget::update));
    connect(ed_, &Editor::toolChanged, this, [this] {
        if (ed_->tool() != Tool::Select)
            commit();
    });
    /* El papel cebolla y la animación en marcha. */
    connect(ed_, &Editor::viewChanged, this, QOverload<>::of(&QWidget::update));
    connect(ed_, &Editor::animationsChanged, this, QOverload<>::of(&QWidget::update));
    updateSize();
}

/* Un fotograma calcado: sus píxeles, teñidos de un color, para verlo debajo
 * del que se dibuja sin confundirlo con él. */
static QImage ghost(const gfx::Image &im, QColor tint)
{
    QImage img = gfx::toQImage(im, true).convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); y++) {
        QRgb *row = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); x++)
            if (qAlpha(row[x]))
                row[x] = qRgb((qRed(row[x]) + tint.red()) / 2, (qGreen(row[x]) + tint.green()) / 2,
                              (qBlue(row[x]) + tint.blue()) / 2);
    }
    return img;
}

QString PixelCanvas::emptyText() const
{
    if (ed_->isTiles())
        return tr("Aún no hay tiles de %1 x %1: añade uno en Propiedades, o importa una imagen.").arg(ed_->tileSide());
    if (ed_->section() == Section::Textures)
        return tr("La textura %1 está vacía: créala en Propiedades, o importa una imagen.").arg(ed_->index());
    if (ed_->section() == Section::Screens)
        return tr("La pantalla %1 está vacía: créala en Propiedades (de modo 0 o 1), o importa una imagen de 256 x 192 "
                  "o 512 x 384.").arg(ed_->index());
    return tr("El sprite %1 está vacío: créalo en Propiedades (o con doble clic en la lista), pega una imagen o "
              "importa una.").arg(ed_->index());
}

QSize PixelCanvas::contentSize() const
{
    gfx::Image *im = const_cast<Editor *>(ed_)->image();
    return im ? QSize(im->w, im->h) : QSize(0, 0);
}

int PixelCanvas::marginAt(int zoom) const
{
    /* El borde, de 16 píxeles de la imagen (como mucho 64 del PC). */
    if (ed_->section() == Section::Screens && const_cast<Editor *>(ed_)->screen())
        return MARGIN + std::clamp(zoom * 16, 16, 64);
    return MARGIN;
}

QPoint PixelCanvas::pixelAt(QPoint p) const
{
    QPoint q = p - QPoint(margin(), margin());
    return QPoint(q.x() >= 0 ? q.x() / zoom_ : -1 - (-q.x() - 1) / zoom_,
                  q.y() >= 0 ? q.y() / zoom_ : -1 - (-q.y() - 1) / zoom_);
}

void PixelCanvas::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), BACK);
    gfx::Image *im = ed_->image();
    if (!im) {
        paintEmpty(p);
        return;
    }
    const gfx::Image &show = preview_.empty() ? *im : preview_;
    QRect r = contentRect();
    /* Una pantalla, con sus colores (los de su paleta, si la lleva). */
    std::array<uint32_t, 16> colors;
    const uint32_t *pal = nullptr;
    if (gfx::Screen *scr = ed_->screen()) {
        colors = scr->rgbs();
        pal = colors.data();
        int b = margin() - MARGIN;
        p.fillRect(r.adjusted(-b, -b, b, b), QColor(scr->rgb(scr->border)));
    }
    bool transp = ed_->transparentImage();
    if (transp)
        checker(p, r);
    if (ed_->section() == Section::Sprites) {
        const gfx::Document &doc = ed_->doc();
        auto place = [&](const gfx::Image &f) { return QRect(r.topLeft(), QSize(f.w, f.h) * zoom_); };
        /* La animación en marcha: su fotograma, en lugar del que se edita. */
        int playing = ed_->playing();
        if (playing >= 0) {
            p.save();
            p.setClipRect(r);
            if (!doc.sprites[playing].empty())
                p.drawImage(place(doc.sprites[playing]), gfx::toQImage(doc.sprites[playing], true));
            p.restore();
            return;
        }
        /* El papel cebolla: el anterior en azul y el siguiente en rojo, tenues. */
        int prev, next;
        ed_->onionFrames(prev, next);
        p.save();
        p.setClipRect(r);
        if (next >= 0 && !doc.sprites[next].empty()) {
            p.setOpacity(0.28);
            p.drawImage(place(doc.sprites[next]), ghost(doc.sprites[next], QColor(0xFF, 0x30, 0x20)));
        }
        if (prev >= 0 && !doc.sprites[prev].empty()) {
            p.setOpacity(0.42);
            p.drawImage(place(doc.sprites[prev]), ghost(doc.sprites[prev], QColor(0x20, 0x60, 0xFF)));
        }
        p.restore();
    }
    p.drawImage(r, gfx::toQImage(show, transp, pal));
    if (floating_) {
        QRect fr(r.topLeft() + floatPos_ * zoom_, QSize(float_.w, float_.h) * zoom_);
        p.drawImage(fr, gfx::toQImage(float_, transp, pal));
    }
    /* La imagen de referencia (D268): encima, tenue y ajustada al objeto,
     * para calcarla. No es del objeto: no se pinta en él. */
    if (ed_->showReference() && !ed_->reference().isEmpty()) {
        if (refPath_ != ed_->reference()) {
            refPath_ = ed_->reference();
            refImage_ = QImage(refPath_);
        }
        if (!refImage_.isNull()) {
            QSize s = refImage_.size().scaled(r.size(), Qt::KeepAspectRatio);
            QRect rr(QPoint(r.left() + (r.width() - s.width()) / 2, r.top() + (r.height() - s.height()) / 2), s);
            p.save();
            p.setOpacity(0.35);
            p.setRenderHint(QPainter::SmoothPixmapTransform);
            p.drawImage(rr, refImage_);
            p.restore();
        }
    }
    if (grid_ && zoom_ >= 6) {
        p.setPen(QColor(0, 0, 0, 80));
        for (int x = 1; x < im->w; x++)
            p.drawLine(r.left() + x * zoom_, r.top(), r.left() + x * zoom_, r.bottom());
        for (int y = 1; y < im->h; y++)
            p.drawLine(r.left(), r.top() + y * zoom_, r.right(), r.top() + y * zoom_);
    }
    /* Los ejes de la simetría, por el centro. */
    int sym = ed_->symmetry();
    if (sym) {
        p.setPen(QPen(QColor(0x00, 0xC8, 0xFF), 2, Qt::DashLine));
        if (sym & Editor::SYM_H)
            p.drawLine(r.left() + r.width() / 2, r.top(), r.left() + r.width() / 2, r.bottom());
        if (sym & Editor::SYM_V)
            p.drawLine(r.left(), r.top() + r.height() / 2, r.right(), r.top() + r.height() / 2);
    }
    /* Lo que se va a pintar, bajo el puntero: el pincel y sus espejos. */
    Tool tool = ed_->tool();
    bool thick = tool == Tool::Pen || tool == Tool::Line || tool == Tool::Rect || tool == Tool::Ellipse;
    bool paints = thick || tool == Tool::FilledRect || tool == Tool::FilledEllipse || tool == Tool::Fill;
    if (button_ < 0 && !floating_ && paints && im->inside(hover_.x(), hover_.y()) && (sym || (thick && ed_->brush() > 1))) {
        gfx::Image g = figure(*im, thick ? Tool::Pen : Tool::FilledRect, hover_, hover_);
        for (int y = 0; y < g.h; y++)
            for (int x = 0; x < g.w; x++)
                if (g.at(x, y))
                    p.fillRect(r.left() + x * zoom_, r.top() + y * zoom_, zoom_, zoom_, QColor(255, 255, 255, 120));
        int n = thick ? ed_->brush() : 1, lo = (n - 1) / 2;
        QRect b = QRect(hover_.x() - lo, hover_.y() - lo, n, n) & QRect(0, 0, im->w, im->h);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(Qt::black, 1));
        p.drawRect(QRect(r.topLeft() + b.topLeft() * zoom_, b.size() * zoom_).adjusted(0, 0, -1, -1));
    }
    QRect s = selection();
    if (!s.isEmpty()) {
        QRect sr(r.topLeft() + s.topLeft() * zoom_, s.size() * zoom_);
        p.setPen(QPen(Qt::white, 1));
        p.drawRect(sr.adjusted(0, 0, -1, -1));
        p.setPen(QPen(Qt::black, 1, Qt::DashLine));
        p.drawRect(sr.adjusted(0, 0, -1, -1));
    }
}

gfx::Image PixelCanvas::figure(const gfx::Image &im, Tool tool, QPoint a, QPoint b) const
{
    /* La figura fina, en una imagen con margen: lo que queda fuera también
     * cuenta para el pincel, que puede entrar desde el borde. */
    int n = ed_->brush(), m = n;
    bool thick = n > 1 && (tool == Tool::Pen || tool == Tool::Line || tool == Tool::Rect || tool == Tool::Ellipse);
    gfx::Image thin(im.w + 2 * m, im.h + 2 * m, 0);
    int x0 = a.x() + m, y0 = a.y() + m, x1 = b.x() + m, y1 = b.y() + m;
    switch (tool) {
    case Tool::Pen:
    case Tool::Line: gfx::drawLine(thin, x0, y0, x1, y1, 1); break;
    case Tool::Rect: gfx::drawRect(thin, x0, y0, x1, y1, 1, false); break;
    case Tool::FilledRect: gfx::drawRect(thin, x0, y0, x1, y1, 1, true); break;
    case Tool::Ellipse: gfx::drawEllipse(thin, x0, y0, x1, y1, 1, false); break;
    case Tool::FilledEllipse: gfx::drawEllipse(thin, x0, y0, x1, y1, 1, true); break;
    default: break;
    }
    gfx::Image mask(im.w, im.h, 0);
    /* El pincel: un cuadrado de lado n alrededor de cada píxel (con n par,
     * uno más hacia la derecha y hacia abajo). */
    int lo = thick ? (n - 1) / 2 : 0, side = thick ? n : 1;
    for (int y = 0; y < thin.h; y++)
        for (int x = 0; x < thin.w; x++)
            if (thin.at(x, y))
                for (int dy = 0; dy < side; dy++)
                    for (int dx = 0; dx < side; dx++)
                        mask.set(x - m - lo + dx, y - m - lo + dy, 1);
    /* La simetría: los mismos píxeles, espejados (las dos a la vez, en cuatro). */
    int sym = ed_->symmetry();
    if (sym & Editor::SYM_H)
        for (int y = 0; y < mask.h; y++)
            for (int x = 0; x < mask.w; x++)
                if (mask.at(x, y))
                    mask.set(mask.w - 1 - x, y, 1);
    if (sym & Editor::SYM_V)
        for (int y = 0; y < mask.h; y++)
            for (int x = 0; x < mask.w; x++)
                if (mask.at(x, y))
                    mask.set(x, mask.h - 1 - y, 1);
    return mask;
}

static void paintMask(gfx::Image &im, const gfx::Image &mask, int c)
{
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++)
            if (mask.at(x, y))
                im.set(x, y, c);
}

void PixelCanvas::apply(gfx::Image &im, QPoint a, QPoint b, int c) const
{
    paintMask(im, figure(im, ed_->tool(), a, b), c);
}

void PixelCanvas::stroke(gfx::Image &im, QPoint a, QPoint b, int c) const
{
    paintMask(im, figure(im, Tool::Pen, a, b), c);
}

QPoint PixelCanvas::constrained(QPoint a, QPoint b, Qt::KeyboardModifiers mods) const
{
    if (!(mods & Qt::ShiftModifier))
        return b;
    int dx = b.x() - a.x(), dy = b.y() - a.y(), ax = std::abs(dx), ay = std::abs(dy);
    int sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
    if (ed_->tool() == Tool::Line) {
        if (ax >= 2 * ay)
            return QPoint(b.x(), a.y());            /* horizontal */
        if (ay >= 2 * ax)
            return QPoint(a.x(), b.y());            /* vertical */
        int d = std::max(ax, ay);
        return a + QPoint(sx * d, sy * d);          /* en diagonal */
    }
    int d = std::max(ax, ay);                       /* un cuadrado o un círculo */
    return a + QPoint(sx * d, sy * d);
}

void PixelCanvas::showHover(QPoint p)
{
    gfx::Image *im = ed_->image();
    QPoint px = pixelAt(p);
    bool inside = im && im->inside(px.x(), px.y());
    /* El pincel bajo el puntero (solo se ve si es de más de uno o hay simetría). */
    QPoint h = inside ? px : QPoint(-1, -1);
    if (h != hover_) {
        hover_ = h;
        if (ed_->symmetry() || ed_->brush() > 1)
            update();
    }
    if (!inside) {
        emit hover(QString());
        return;
    }
    QString t = tr("x %1, y %2: color %3").arg(px.x()).arg(px.y()).arg(im->at(px.x(), px.y()));
    if (button_ >= 0 && ed_->tool() != Tool::Pen)
        t += tr("   (%1 x %2)").arg(std::abs(px.x() - start_.x()) + 1).arg(std::abs(px.y() - start_.y()) + 1);
    emit hover(t);
}

void PixelCanvas::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::MiddleButton) {
        panFrom_ = e->globalPosition().toPoint();
        return;
    }
    if (ed_->playing() >= 0) {          /* un clic para la animación, sin pintar nada */
        ed_->setPlaying(-1);
        return;
    }
    gfx::Image *im = ed_->image();
    int b = e->button() == Qt::LeftButton ? 0 : e->button() == Qt::RightButton ? 1 : -1;
    if (!im || b < 0 || button_ >= 0)
        return;
    QPoint px = pixelAt(e->position().toPoint());
    int c = ed_->color(b);

    if (ed_->tool() == Tool::Select) {
        if (floating_ && QRect(floatPos_, QSize(float_.w, float_.h)).contains(px)) {
            moving_ = true;
            grab_ = px - floatPos_;
        } else if (!floating_ && sel_.contains(px)) {
            /* Se levanta lo seleccionado para moverlo. */
            ed_->begin();
            float_ = gfx::cropped(*im, sel_.x(), sel_.y(), sel_.width(), sel_.height(), ed_->background());
            gfx::drawRect(*im, sel_.left(), sel_.top(), sel_.right(), sel_.bottom(), ed_->background(), true);
            floatPos_ = liftFrom_ = sel_.topLeft();
            lifted_ = true;
            floating_ = moving_ = true;
            grab_ = px - floatPos_;
            sel_ = QRect();
        } else {
            commit();
            selecting_ = true;
            start_ = QPoint(std::clamp(px.x(), 0, im->w - 1), std::clamp(px.y(), 0, im->h - 1));
            sel_ = QRect(start_, QSize(1, 1));
        }
        button_ = b;
        update();
        return;
    }
    if (!im->inside(px.x(), px.y()) && ed_->tool() != Tool::Line && ed_->tool() != Tool::Rect &&
        ed_->tool() != Tool::FilledRect && ed_->tool() != Tool::Ellipse && ed_->tool() != Tool::FilledEllipse)
        return;
    commit();
    button_ = b;
    start_ = last_ = px;
    switch (ed_->tool()) {
    case Tool::Pen:
        ed_->begin();
        /* Con Mayús, una recta desde donde acabó el trazo anterior. */
        stroke(*im, (e->modifiers() & Qt::ShiftModifier) && im->inside(penLast_.x(), penLast_.y()) ? penLast_ : px, px, c);
        break;
    case Tool::Fill: {
        ed_->begin();
        /* Con simetría, también desde los puntos espejados. */
        int sym = ed_->symmetry(), mx = im->w - 1 - px.x(), my = im->h - 1 - px.y();
        gfx::floodFill(*im, px.x(), px.y(), c);
        if (sym & Editor::SYM_H)
            gfx::floodFill(*im, mx, px.y(), c);
        if (sym & Editor::SYM_V)
            gfx::floodFill(*im, px.x(), my, c);
        if (sym == (Editor::SYM_H | Editor::SYM_V))
            gfx::floodFill(*im, mx, my, c);
        ed_->changed();
        button_ = -1;
        break;
    }
    case Tool::Pick:
        ed_->setColor(b, im->at(px.x(), px.y()));
        button_ = -1;
        break;
    default:
        preview_ = *im;
        apply(preview_, start_, px, c);
        break;
    }
    update();
}

void PixelCanvas::mouseMoveEvent(QMouseEvent *e)
{
    if (e->buttons() & Qt::MiddleButton) {
        pan(e);
        return;
    }
    QPoint pos = e->position().toPoint();
    showHover(pos);
    gfx::Image *im = ed_->image();
    if (button_ < 0 || !im)
        return;
    QPoint px = pixelAt(pos);
    if (ed_->tool() == Tool::Select) {
        if (moving_) {
            floatPos_ = px - grab_;
        } else if (selecting_) {
            QPoint q(std::clamp(px.x(), 0, im->w - 1), std::clamp(px.y(), 0, im->h - 1));
            sel_ = span(start_, q);
        }
        update();
        return;
    }
    if (px == last_)
        return;
    int c = ed_->color(button_);
    if (ed_->tool() == Tool::Pen) {
        stroke(*im, last_, px, c);
    } else if (!preview_.empty()) {
        preview_ = *im;
        apply(preview_, start_, constrained(start_, px, e->modifiers()), c);
    }
    last_ = px;
    update();
}

void PixelCanvas::mouseReleaseEvent(QMouseEvent *e)
{
    int b = e->button() == Qt::LeftButton ? 0 : e->button() == Qt::RightButton ? 1 : -1;
    if (b != button_ || b < 0)
        return;
    button_ = -1;
    gfx::Image *im = ed_->image();
    if (ed_->tool() == Tool::Select) {
        moving_ = selecting_ = false;
        if (sel_.width() == 1 && sel_.height() == 1 && !floating_)
            sel_ = QRect();             /* un clic quita la selección */
        update();
        return;
    }
    if (!im)
        return;
    if (ed_->tool() == Tool::Pen) {
        penLast_ = last_;
        ed_->changed();
    } else if (!preview_.empty()) {
        ed_->begin();
        *im = preview_;
        preview_ = gfx::Image();
        ed_->changed();
    }
}

QRect PixelCanvas::selection() const
{
    return floating_ ? QRect(floatPos_, QSize(float_.w, float_.h)) : sel_;
}

void PixelCanvas::selectAll()
{
    commit();
    if (gfx::Image *im = ed_->image())
        sel_ = QRect(0, 0, im->w, im->h);
    update();
}

void PixelCanvas::clearSelection()
{
    commit();
    sel_ = QRect();
    update();
}

gfx::Image PixelCanvas::selected() const
{
    if (floating_)
        return float_;
    gfx::Image *im = const_cast<Editor *>(ed_)->image();
    if (!im)
        return gfx::Image();
    if (!sel_.isEmpty())
        return gfx::cropped(*im, sel_.x(), sel_.y(), sel_.width(), sel_.height(), ed_->background());
    return *im;
}

void PixelCanvas::erase()
{
    gfx::Image *im = ed_->image();
    if (!im)
        return;
    if (floating_) {
        floating_ = false;
        ed_->changed();
    } else {
        QRect r = sel_.isEmpty() ? QRect(0, 0, im->w, im->h) : sel_;
        ed_->begin();
        gfx::drawRect(*im, r.left(), r.top(), r.right(), r.bottom(), ed_->background(), true);
        ed_->changed();
    }
    update();
}

void PixelCanvas::paste(const gfx::Image &img)
{
    if (!ed_->image() || img.empty())
        return;
    commit();
    ed_->begin();
    float_ = img;
    QPoint at = sel_.isEmpty() ? QPoint(0, 0) : sel_.topLeft();
    if (QScrollArea *area = scrollArea())
        if (sel_.isEmpty()) {
            QPoint v = mapFrom(area->viewport(), QPoint(0, 0));
            at = QPoint(std::max(0, pixelAt(v).x()), std::max(0, pixelAt(v).y()));
        }
    floatPos_ = at;
    floating_ = true;
    lifted_ = false;
    sel_ = QRect();
    ed_->setTool(Tool::Select);
    update();
}

void PixelCanvas::commit()
{
    if (!floating_)
        return;
    floating_ = moving_ = false;
    if (gfx::Image *im = ed_->image()) {
        gfx::paste(*im, float_, floatPos_.x(), floatPos_.y(), ed_->transparentImage());
        sel_ = QRect(floatPos_, QSize(float_.w, float_.h)) & QRect(0, 0, im->w, im->h);
    }
    ed_->changed();
    update();
}

void PixelCanvas::discard()
{
    if (!floating_)
        return;
    floating_ = moving_ = false;
    /* Lo levantado vuelve a su sitio; lo pegado, nada: no ha cambiado nada. */
    if (lifted_)
        if (gfx::Image *im = ed_->image())
            gfx::paste(*im, float_, liftFrom_.x(), liftFrom_.y(), false);
    ed_->cancel();
    update();
}

void PixelCanvas::transform(gfx::Image (*fn)(const gfx::Image &))
{
    gfx::Image *im = ed_->image();
    if (!im)
        return;
    if (!floating_ && !sel_.isEmpty() && sel_ != QRect(0, 0, im->w, im->h)) {
        /* Con una selección, solo ella: se levanta y se cambia. */
        ed_->begin();
        float_ = gfx::cropped(*im, sel_.x(), sel_.y(), sel_.width(), sel_.height(), ed_->background());
        gfx::drawRect(*im, sel_.left(), sel_.top(), sel_.right(), sel_.bottom(), ed_->background(), true);
        floatPos_ = liftFrom_ = sel_.topLeft();
        lifted_ = true;
        floating_ = true;
        sel_ = QRect();
    }
    if (floating_) {
        float_ = fn(float_);
        update();
        return;
    }
    gfx::Image t = fn(*im);
    if ((t.w != im->w || t.h != im->h) && ed_->section() != Section::Sprites)
        return;                         /* los tiles y las texturas no cambian de tamaño */
    ed_->begin();
    *im = t;
    sel_ = QRect();
    ed_->changed();
}

void PixelCanvas::leaveEvent(QEvent *e)
{
    hover_ = QPoint(-1, -1);
    update();
    Canvas::leaveEvent(e);
}

int PixelCanvas::replaceColor(int from, int to)
{
    gfx::Image *im = ed_->image();
    if (!im || from == to)
        return 0;
    int n = 0;
    auto swap = [&](gfx::Image &g, const QRect &area) {
        for (int y = area.top(); y <= area.bottom(); y++)
            for (int x = area.left(); x <= area.right(); x++)
                if (g.at(x, y) == from) {
                    g.set(x, y, to);
                    n++;
                }
    };
    if (floating_) {                    /* lo que se mueve o se pega: en ello, que aún no está puesto */
        swap(float_, QRect(0, 0, float_.w, float_.h));
    } else {
        ed_->begin();
        swap(*im, sel_.isEmpty() ? QRect(0, 0, im->w, im->h) : sel_);
        ed_->end();
    }
    update();
    return n;
}

/* --- MapCanvas -------------------------------------------------------------------- */

QImage tileImage(const gfx::Document &doc, int side, uint16_t cell)
{
    const auto &set = doc.tiles(side);
    int t = cell & gfx::CELL_TILE;
    if (t >= int(set.size())) {
        QImage q(side, side, QImage::Format_ARGB32);
        q.fill(0xFFFFFFFF);
        for (int i = 0; i < side; i++) {
            q.setPixel(i, i, 0xFFD70000);
            q.setPixel(side - 1 - i, i, 0xFFD70000);
        }
        return q;
    }
    QImage q = gfx::toQImage(set[t], cell & gfx::CELL_TRANSP);
    if (cell & (gfx::CELL_FLIP_H | gfx::CELL_FLIP_V))
        q = q.mirrored(cell & gfx::CELL_FLIP_H, cell & gfx::CELL_FLIP_V);
    return q;
}

MapCanvas::MapCanvas(Editor *ed, QWidget *parent) : Canvas(ed, parent)
{
    zoom_ = 2;
    connect(ed_, &Editor::leaving, this, &MapCanvas::commit);
    connect(ed_, &Editor::selectionChanged, this, [this] {
        sel_ = QRect();
        button_ = -1;
        selecting_ = false;
    });
    connect(ed_, &Editor::toolChanged, this, [this] {
        if (ed_->tool() != Tool::Select)
            commit();
        update();
    });
    /* Si el mapa encoge, la selección que ya no cabe se va. */
    connect(ed_, &Editor::documentChanged, this, [this] {
        gfx::Map *m = ed_->map();
        if (!m || !QRect(0, 0, m->w, m->h).contains(sel_))
            sel_ = QRect();
    });
    connect(ed_, &Editor::brushChanged, this, QOverload<>::of(&QWidget::update));
    connect(ed_, &Editor::viewChanged, this, QOverload<>::of(&QWidget::update));
    setMouseTracking(true);
    updateSize();
}

void MapCanvas::setShowFront(bool on)
{
    front_ = on;
    update();
}

QString MapCanvas::emptyText() const
{
    return tr("El mapa %1 está vacío: créalo en Propiedades, o importa un nivel desde una imagen.").arg(ed_->index());
}

QSize MapCanvas::contentSize() const
{
    gfx::Map *m = const_cast<Editor *>(ed_)->map();
    return m ? QSize(m->w * m->tile, m->h * m->tile) : QSize(0, 0);
}

QPoint MapCanvas::cellAt(QPoint p) const
{
    gfx::Map *m = const_cast<Editor *>(ed_)->map();
    int s = (m ? m->tile : 8) * zoom_;
    QPoint q = p - QPoint(margin(), margin());
    return QPoint(q.x() >= 0 ? q.x() / s : -1, q.y() >= 0 ? q.y() / s : -1);
}

void MapCanvas::stampAt(gfx::Map &m, QPoint c) const
{
    Cells st = ed_->stamp();
    for (int y = 0; y < st.h; y++)
        for (int x = 0; x < st.w; x++)
            m.set(c.x() + x, c.y() + y, st.tiled(c.x() + x - start_.x(), c.y() + y - start_.y()));
}

void MapCanvas::paintEvent(QPaintEvent *e)
{
    QPainter p(this);
    p.fillRect(rect(), BACK);
    gfx::Map *m = ed_->map();
    if (!m) {
        paintEmpty(p);
        return;
    }
    int s = m->tile, cs = s * zoom_;
    QRect r = contentRect();
    QRect vis = e->rect() & r;
    int x0 = (vis.left() - r.left()) / cs, x1 = std::min(m->w - 1, (vis.right() - r.left()) / cs);
    int y0 = (vis.top() - r.top()) / cs, y1 = std::min(m->h - 1, (vis.bottom() - r.top()) / cs);
    QHash<uint16_t, QImage> cache;
    auto cellRect = [&](int cx, int cy) { return QRect(r.left() + cx * cs, r.top() + cy * cs, cs, cs); };
    auto drawCell = [&](int cx, int cy, uint16_t v) {
        QRect cr = cellRect(cx, cy);
        auto hit = cache.find(v & ~gfx::CELL_PRIO);
        if (hit == cache.end())
            hit = cache.insert(v & ~gfx::CELL_PRIO, tileImage(ed_->doc(), s, v));
        if (v & gfx::CELL_TRANSP)
            checker(p, cr);
        p.drawImage(cr, *hit);
        if (front_ && (v & gfx::CELL_PRIO)) {
            QPolygon tri({ cr.topRight() + QPoint(1, 0), cr.topRight() + QPoint(1 - cs / 3, 0),
                           cr.topRight() + QPoint(1, cs / 3) });
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0xFF, 0xD7, 0));
            p.drawPolygon(tri);
        }
    };
    auto visible = [&](int cx, int cy) { return cx >= x0 && cx <= x1 && cy >= y0 && cy <= y1; };
    /* Un trozo en celdas, como rectángulo del widget. */
    auto area = [&](const QRect &c) { return QRect(r.topLeft() + c.topLeft() * cs, c.size() * cs); };

    /* Lo que se está pintando con una caja, encima: el sello repetido
     * desde su esquina, o el 0 con el botón derecho. */
    bool boxing = button_ >= 0 && ed_->tool() == Tool::FilledRect;
    QRect box = span(start_, last_);
    Cells st = ed_->stamp();
    for (int cy = y0; cy <= y1; cy++)
        for (int cx = x0; cx <= x1; cx++) {
            uint16_t v = m->at(cx, cy);
            if (boxing && box.contains(cx, cy))
                v = button_ == 0 ? st.tiled(cx - box.left(), cy - box.top()) : 0;
            drawCell(cx, cy, v);
        }
    /* Lo flotante, por encima del mapa. */
    if (floating_)
        for (int y = 0; y < float_.h; y++)
            for (int x = 0; x < float_.w; x++)
                if (visible(floatPos_.x() + x, floatPos_.y() + y))
                    drawCell(floatPos_.x() + x, floatPos_.y() + y, float_.at(x, y));
    /* Lo que se va a pintar, bajo el puntero y antes de pintarlo. */
    bool paints = ed_->tool() == Tool::Pen || ed_->tool() == Tool::FilledRect || ed_->tool() == Tool::Fill;
    QRect whole(0, 0, m->w, m->h);
    if (button_ < 0 && !floating_ && paints && whole.contains(hover_)) {
        p.setOpacity(0.65);
        for (int y = 0; y < st.h; y++)
            for (int x = 0; x < st.w; x++)
                if (visible(hover_.x() + x, hover_.y() + y))
                    drawCell(hover_.x() + x, hover_.y() + y, st.at(x, y));
        p.setOpacity(1.0);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(Qt::white, 1));
        p.drawRect(area(QRect(hover_, QSize(st.w, st.h)) & whole).adjusted(0, 0, -1, -1));
    }
    if (grid_) {
        p.setPen(QColor(255, 255, 255, 60));
        for (int x = x0 + 1; x <= x1; x++)
            p.drawLine(r.left() + x * cs, vis.top(), r.left() + x * cs, vis.bottom());
        for (int y = y0 + 1; y <= y1; y++)
            p.drawLine(vis.left(), r.top() + y * cs, vis.right(), r.top() + y * cs);
    }
    /* La guía de pantallas: una línea cada tantas celdas. */
    if (ed_->guides()) {
        QSize g = ed_->guide(ed_->index());
        p.setPen(QPen(QColor(0xFF, 0xD7, 0x00), 2));
        for (int x = g.width(); x < m->w; x += g.width())
            if (x >= x0 && x <= x1 + 1)
                p.drawLine(r.left() + x * cs, vis.top(), r.left() + x * cs, vis.bottom());
        for (int y = g.height(); y < m->h; y += g.height())
            if (y >= y0 && y <= y1 + 1)
                p.drawLine(vis.left(), r.top() + y * cs, vis.right(), r.top() + y * cs);
    }
    /* El trozo que se está cogiendo para sello. */
    p.setBrush(Qt::NoBrush);
    if (button_ >= 0 && ed_->tool() == Tool::Pick) {
        p.setPen(QPen(Qt::white, 2));
        p.drawRect(area(box).adjusted(1, 1, -1, -1));
    }
    /* La selección: más gruesa que en las imágenes, que aquí hay rejilla y
     * las celdas son pequeñas. */
    QRect sl = selection();
    if (!sl.isEmpty()) {
        QRect sr = area(sl).adjusted(1, 1, -1, -1);
        p.setPen(QPen(Qt::white, 2));
        p.drawRect(sr);
        QPen dash(Qt::black, 2);
        dash.setDashPattern({ 3, 3 });   /* mitad y mitad: se ve sobre lo claro y sobre lo oscuro */
        p.setPen(dash);
        p.drawRect(sr);
    }
}

void MapCanvas::showHover(QPoint pos)
{
    gfx::Map *m = ed_->map();
    QPoint c = cellAt(pos);
    bool inside = m && c.x() >= 0 && c.y() >= 0 && c.x() < m->w && c.y() < m->h;
    QPoint h = inside ? c : QPoint(-1, -1);
    if (h != hover_) {
        hover_ = h;
        update();
    }
    if (!inside) {
        emit hover(QString());
        return;
    }
    uint16_t v = m->at(c.x(), c.y());
    QString t = tr("x %1, y %2: tile %3").arg(c.x()).arg(c.y()).arg(v & gfx::CELL_TILE);
    if (v & gfx::CELL_FLIP_H)
        t += tr(", espejo H");
    if (v & gfx::CELL_FLIP_V)
        t += tr(", espejo V");
    if (v & gfx::CELL_TRANSP)
        t += tr(", transparente");
    if (v & gfx::CELL_PRIO)
        t += tr(", delante");
    emit hover(t);
}

void MapCanvas::leaveEvent(QEvent *e)
{
    hover_ = QPoint(-1, -1);
    update();
    Canvas::leaveEvent(e);
}

void MapCanvas::lift(gfx::Map &m)
{
    ed_->begin();
    float_ = cellsOf(m, sel_);
    putCells(m, Cells(sel_.width(), sel_.height()), sel_.left(), sel_.top());
    floatPos_ = liftFrom_ = sel_.topLeft();
    lifted_ = true;
    floating_ = true;
    sel_ = QRect();
}

void MapCanvas::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::MiddleButton) {
        panFrom_ = e->globalPosition().toPoint();
        return;
    }
    gfx::Map *m = ed_->map();
    int b = e->button() == Qt::LeftButton ? 0 : e->button() == Qt::RightButton ? 1 : -1;
    if (!m || b < 0 || button_ >= 0)
        return;
    QPoint c = cellAt(e->position().toPoint());
    bool inside = c.x() >= 0 && c.y() >= 0 && c.x() < m->w && c.y() < m->h;
    if (ed_->tool() == Tool::Select) {
        if (floating_ && QRect(floatPos_, QSize(float_.w, float_.h)).contains(c)) {
            moving_ = true;
            grab_ = c - floatPos_;
        } else if (!floating_ && sel_.contains(c)) {
            lift(*m);                   /* se levanta lo seleccionado para moverlo */
            moving_ = true;
            grab_ = c - floatPos_;
        } else {
            commit();
            selecting_ = true;
            start_ = QPoint(std::clamp(c.x(), 0, m->w - 1), std::clamp(c.y(), 0, m->h - 1));
            sel_ = QRect(start_, QSize(1, 1));
        }
        button_ = b;
        update();
        return;
    }
    if (!inside)
        return;
    commit();
    button_ = b;
    start_ = last_ = c;
    switch (ed_->tool()) {
    case Tool::Pick:                    /* al soltar: un tile, o un trozo como sello */
    case Tool::Rect:
    case Tool::FilledRect:
        break;
    case Tool::Fill: {
        /* Rellena las celdas iguales que se tocan: con el sello repetido
         * desde donde se pulsa, o con el 0. */
        button_ = -1;
        uint16_t from = m->at(c.x(), c.y());
        Cells st = ed_->stamp();
        std::vector<QPoint> region, stack{ c };
        std::vector<bool> seen(size_t(m->w) * m->h, false);
        while (!stack.empty()) {
            QPoint q = stack.back();
            stack.pop_back();
            if (q.x() < 0 || q.y() < 0 || q.x() >= m->w || q.y() >= m->h || seen[size_t(q.y()) * m->w + q.x()] ||
                m->at(q.x(), q.y()) != from)
                continue;
            seen[size_t(q.y()) * m->w + q.x()] = true;
            region.push_back(q);
            stack.push_back(q + QPoint(1, 0));
            stack.push_back(q - QPoint(1, 0));
            stack.push_back(q + QPoint(0, 1));
            stack.push_back(q - QPoint(0, 1));
        }
        ed_->begin();
        for (QPoint q : region)
            m->set(q.x(), q.y(), b == 0 ? st.tiled(q.x() - c.x(), q.y() - c.y()) : 0);
        ed_->end();                     /* si no ha cambiado nada, no cuenta */
        break;
    }
    default:                            /* el lápiz (y lo que no sirve en los mapas) */
        ed_->begin();
        if (b == 0)
            stampAt(*m, c);
        else
            m->set(c.x(), c.y(), 0);
        break;
    }
    update();
}

void MapCanvas::mouseMoveEvent(QMouseEvent *e)
{
    if (e->buttons() & Qt::MiddleButton) {
        pan(e);
        return;
    }
    QPoint pos = e->position().toPoint();
    showHover(pos);
    gfx::Map *m = ed_->map();
    if (button_ < 0 || !m)
        return;
    QPoint c = cellAt(pos);
    if (ed_->tool() == Tool::Select) {
        if (moving_)
            floatPos_ = c - grab_;
        else if (selecting_)
            sel_ = span(start_, QPoint(std::clamp(c.x(), 0, m->w - 1), std::clamp(c.y(), 0, m->h - 1)));
        update();
        return;
    }
    c = QPoint(std::clamp(c.x(), 0, m->w - 1), std::clamp(c.y(), 0, m->h - 1));
    if (c == last_)
        return;
    if (ed_->tool() != Tool::Rect && ed_->tool() != Tool::FilledRect && ed_->tool() != Tool::Pick) {
        /* Todas las celdas entre la anterior y esta. */
        int n = std::max(std::abs(c.x() - last_.x()), std::abs(c.y() - last_.y()));
        for (int i = 1; i <= n; i++) {
            QPoint q(last_.x() + (c.x() - last_.x()) * i / n, last_.y() + (c.y() - last_.y()) * i / n);
            if (button_ == 0)
                stampAt(*m, q);
            else
                m->set(q.x(), q.y(), 0);
        }
    }
    last_ = c;
    update();
}

void MapCanvas::mouseReleaseEvent(QMouseEvent *e)
{
    int b = e->button() == Qt::LeftButton ? 0 : e->button() == Qt::RightButton ? 1 : -1;
    if (b != button_ || b < 0)
        return;
    button_ = -1;
    gfx::Map *m = ed_->map();
    if (ed_->tool() == Tool::Select) {
        moving_ = selecting_ = false;
        if (sel_.width() == 1 && sel_.height() == 1 && !floating_)
            sel_ = QRect();             /* un clic quita la selección */
        update();
        return;
    }
    if (!m)
        return;
    QRect r = span(start_, last_);
    if (ed_->tool() == Tool::Pick) {
        ed_->setStamp(cellsOf(*m, r));  /* de una celda, el tile y sus atributos */
        update();
        return;
    }
    if (ed_->tool() == Tool::Rect || ed_->tool() == Tool::FilledRect) {
        ed_->begin();
        Cells st = ed_->stamp();
        for (int y = r.top(); y <= r.bottom(); y++)
            for (int x = r.left(); x <= r.right(); x++)
                m->set(x, y, b == 0 ? st.tiled(x - r.left(), y - r.top()) : 0);
    }
    ed_->changed();
}

/* --- La selección de los mapas ------------------------------------------------------ */

QRect MapCanvas::selection() const
{
    return floating_ ? QRect(floatPos_, QSize(float_.w, float_.h)) : sel_;
}

void MapCanvas::selectAll()
{
    commit();
    if (gfx::Map *m = ed_->map())
        sel_ = QRect(0, 0, m->w, m->h);
    update();
}

void MapCanvas::clearSelection()
{
    commit();
    sel_ = QRect();
    update();
}

Cells MapCanvas::selected() const
{
    if (floating_)
        return float_;
    gfx::Map *m = const_cast<Editor *>(ed_)->map();
    if (!m)
        return Cells();
    return cellsOf(*m, sel_.isEmpty() ? QRect(0, 0, m->w, m->h) : sel_);
}

void MapCanvas::erase()
{
    gfx::Map *m = ed_->map();
    if (!m)
        return;
    if (floating_) {                    /* lo que se movía o se pegaba, fuera */
        floating_ = moving_ = false;
        ed_->end();
    } else {
        QRect r = sel_.isEmpty() ? QRect(0, 0, m->w, m->h) : sel_;
        ed_->begin();
        putCells(*m, Cells(r.width(), r.height()), r.left(), r.top());
        ed_->end();
    }
    update();
}

void MapCanvas::paste(const Cells &c)
{
    gfx::Map *m = ed_->map();
    if (!m || c.empty())
        return;
    commit();
    ed_->begin();
    float_ = c;
    /* En la selección, o en la esquina de lo que se ve. */
    QPoint at = sel_.isEmpty() ? QPoint(0, 0) : sel_.topLeft();
    if (QScrollArea *area = scrollArea())
        if (sel_.isEmpty()) {
            QPoint v = cellAt(mapFrom(area->viewport(), QPoint(0, 0)) + QPoint(m->tile * zoom_ - 1, m->tile * zoom_ - 1));
            at = QPoint(std::clamp(v.x(), 0, m->w - 1), std::clamp(v.y(), 0, m->h - 1));
        }
    floatPos_ = at;
    floating_ = true;
    lifted_ = false;
    sel_ = QRect();
    ed_->setTool(Tool::Select);
    update();
}

void MapCanvas::commit()
{
    if (!floating_)
        return;
    floating_ = moving_ = false;
    if (gfx::Map *m = ed_->map()) {
        putCells(*m, float_, floatPos_.x(), floatPos_.y());
        sel_ = QRect(floatPos_, QSize(float_.w, float_.h)) & QRect(0, 0, m->w, m->h);
    }
    ed_->end();                         /* dejado donde estaba: no ha cambiado nada */
    update();
}

void MapCanvas::discard()
{
    if (!floating_)
        return;
    floating_ = moving_ = false;
    /* Lo levantado vuelve a su sitio; lo pegado, nada: no ha cambiado nada. */
    if (lifted_)
        if (gfx::Map *m = ed_->map())
            putCells(*m, float_, liftFrom_.x(), liftFrom_.y());
    ed_->cancel();
    update();
}

void MapCanvas::flip(bool horizontal)
{
    gfx::Map *m = ed_->map();
    if (!m)
        return;
    if (!floating_ && !sel_.isEmpty() && sel_ != QRect(0, 0, m->w, m->h))
        lift(*m);                       /* con una selección, solo ella */
    if (floating_) {
        float_ = flippedCells(float_, horizontal);
        update();
        return;
    }
    ed_->begin();
    putCells(*m, flippedCells(cellsOf(*m, QRect(0, 0, m->w, m->h)), horizontal), 0, 0);
    sel_ = QRect();
    ed_->changed();
}
