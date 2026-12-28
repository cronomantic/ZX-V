/*
 * editor.cpp - Lo que se edita en zxv-gfx (ver editor.h).
 */
#include "editor.h"

#include <QStringList>
#include <algorithm>

/* Lo que se recuerda para deshacer: hasta estos pasos. */
static const size_t UNDO_STEPS = 500;

Editor::Editor(QObject *parent) : QObject(parent) {}

int Editor::count(Section s) const
{
    switch (s) {
    case Section::Sprites: return gfx::SPRITES;
    case Section::Tiles8: return int(doc_.tiles8.size());
    case Section::Tiles16: return int(doc_.tiles16.size());
    case Section::Maps: return gfx::MAPS;
    case Section::Textures: return gfx::TEXTURES;
    case Section::Screens: return gfx::SCREENS;
    }
    return 0;
}

void Editor::select(Section s, int index)
{
    int n = count(s);
    index = n ? std::clamp(index, 0, n - 1) : 0;
    if (s == section_ && index == index_[int(s)])
        return;
    emit leaving();
    section_ = s;
    index_[int(s)] = index;
    if (playing_ >= 0) {                /* al elegir otra cosa, la animación se para */
        playing_ = -1;
        emit viewChanged();
    }
    emit selectionChanged();
}

gfx::Image *Editor::image()
{
    int i = index();
    switch (section_) {
    case Section::Sprites:
        return doc_.sprites[i].empty() ? nullptr : &doc_.sprites[i];
    case Section::Tiles8:
    case Section::Tiles16: {
        auto &set = doc_.tiles(tileSide());
        return i < int(set.size()) ? &set[i] : nullptr;
    }
    case Section::Textures:
        return doc_.textures[i].empty() ? nullptr : &doc_.textures[i].img;
    case Section::Screens:
        return doc_.screens[i].empty() ? nullptr : &doc_.screens[i].img;
    case Section::Maps:
        break;
    }
    return nullptr;
}

gfx::Map *Editor::map()
{
    if (section_ != Section::Maps || doc_.maps[index()].empty())
        return nullptr;
    return &doc_.maps[index()];
}

gfx::Screen *Editor::screen()
{
    if (section_ != Section::Screens || doc_.screens[index()].empty())
        return nullptr;
    return &doc_.screens[index()];
}

void Editor::setColor(int button, int c)
{
    if (color_[button] == c)
        return;
    color_[button] = c;
    emit colorsChanged();
}

void Editor::setTool(Tool t)
{
    if (tool_ == t)
        return;
    tool_ = t;
    emit toolChanged();
}

void Editor::setMapTile(int t)
{
    if (mapTile_ == t && stamp_.empty())
        return;
    mapTile_ = t;
    stamp_ = Cells();                   /* elegir un tile quita el sello */
    emit brushChanged();
}

void Editor::setMapFlags(int f)
{
    if (mapFlags_ == f)
        return;
    mapFlags_ = f;
    emit brushChanged();
}

/* --- El dibujo: el pincel, la simetría y la imagen de referencia (D268) ----------------- */

void Editor::setBrush(int side)
{
    side = std::clamp(side, 1, int(MAX_BRUSH));
    if (brush_ == side)
        return;
    brush_ = side;
    emit drawingChanged();
}

void Editor::setSymmetry(int bits)
{
    bits &= SYM_H | SYM_V;
    if (symmetry_ == bits)
        return;
    symmetry_ = bits;
    emit drawingChanged();
}

QString Editor::reference() const
{
    return refs_.value(int(section_) * 4096 + index());
}

void Editor::setReference(const QString &path)
{
    int key = int(section_) * 4096 + index();
    if (refs_.value(key) == path)
        return;
    if (path.isEmpty())
        refs_.remove(key);
    else
        refs_[key] = path;
    emit referencesChanged();
    emit viewChanged();
}

void Editor::setShowReference(bool on)
{
    if (showReference_ == on)
        return;
    showReference_ = on;
    emit viewChanged();
}

QStringList Editor::referencesList() const
{
    QList<int> keys = refs_.keys();
    std::sort(keys.begin(), keys.end());
    QStringList out;
    for (int k : keys)
        out << QStringLiteral("%1,%2,%3").arg(k / 4096).arg(k % 4096).arg(refs_[k]);
    return out;
}

void Editor::setReferencesList(const QStringList &list)
{
    refs_.clear();
    for (const QString &item : list) {
        /* La ruta puede llevar comas: solo cuentan las dos primeras. */
        int a = item.indexOf(QLatin1Char(',')), b = a < 0 ? -1 : item.indexOf(QLatin1Char(','), a + 1);
        if (b < 0)
            continue;
        bool ok1 = false, ok2 = false;
        int s = item.left(a).toInt(&ok1), i = item.mid(a + 1, b - a - 1).toInt(&ok2);
        QString path = item.mid(b + 1);
        if (ok1 && ok2 && s >= 0 && s < SECTIONS && s != int(Section::Maps) && i >= 0 && i < count(Section(s)) &&
            !path.isEmpty())
            refs_[s * 4096 + i] = path;
    }
    emit referencesChanged();
    emit viewChanged();
}

/* --- Los mapas: el sello, los tiles y la guía (D266) ---------------------------------- */

Cells cellsOf(const gfx::Map &m, const QRect &r)
{
    Cells c(r.width(), r.height());
    for (int y = 0; y < c.h; y++)
        for (int x = 0; x < c.w; x++) {
            int mx = r.left() + x, my = r.top() + y;
            if (mx >= 0 && my >= 0 && mx < m.w && my < m.h)
                c.v[size_t(y) * c.w + x] = m.at(mx, my);
        }
    return c;
}

void putCells(gfx::Map &m, const Cells &c, int x, int y)
{
    for (int cy = 0; cy < c.h; cy++)
        for (int cx = 0; cx < c.w; cx++)
            m.set(x + cx, y + cy, c.at(cx, cy));
}

Cells flippedCells(const Cells &c, bool horizontal)
{
    Cells out(c.w, c.h);
    uint16_t bit = horizontal ? gfx::CELL_FLIP_H : gfx::CELL_FLIP_V;
    for (int y = 0; y < c.h; y++)
        for (int x = 0; x < c.w; x++)
            out.v[size_t(y) * c.w + x] = c.at(horizontal ? c.w - 1 - x : x, horizontal ? y : c.h - 1 - y) ^ bit;
    return out;
}

QByteArray cellsToBytes(const Cells &c, int tileSide)
{
    QByteArray raw;
    raw.append(char(tileSide)).append(char(c.w & 255)).append(char(c.w >> 8)).append(char(c.h & 255)).append(char(c.h >> 8));
    for (uint16_t v : c.v)
        raw.append(char(v & 255)).append(char(v >> 8));
    return raw;
}

Cells cellsFromBytes(const QByteArray &raw, int *tileSide)
{
    if (raw.size() < 5)
        return Cells();
    int side = uint8_t(raw[0]);
    int w = uint8_t(raw[1]) | uint8_t(raw[2]) << 8, h = uint8_t(raw[3]) | uint8_t(raw[4]) << 8;
    if ((side != 8 && side != 16) || w < 1 || h < 1 || raw.size() != 5 + qsizetype(w) * h * 2)
        return Cells();
    Cells c(w, h);
    for (size_t i = 0; i < c.v.size(); i++)
        c.v[i] = uint16_t(uint8_t(raw[5 + qsizetype(i) * 2]) | uint8_t(raw[6 + qsizetype(i) * 2]) << 8);
    if (tileSide)
        *tileSide = side;
    return c;
}

Cells Editor::stamp() const
{
    return stamp_.empty() ? Cells(1, 1, uint16_t(mapTile_ | mapFlags_)) : stamp_;
}

void Editor::setStamp(const Cells &c)
{
    if (c.empty())
        return;
    if (c.w == 1 && c.h == 1) {         /* de una celda: el tile y sus atributos */
        stamp_ = Cells();
        mapTile_ = c.v[0] & gfx::CELL_TILE;
        mapFlags_ = c.v[0] & ~gfx::CELL_TILE;
    } else {
        stamp_ = c;
    }
    emit brushChanged();
}

void Editor::clearStamp()
{
    if (stamp_.empty())
        return;
    stamp_ = Cells();
    emit brushChanged();
}

std::vector<int> Editor::tileUses(int side) const
{
    std::vector<int> uses(doc_.tiles(side).size(), 0);
    for (const gfx::Map &m : doc_.maps)
        if (!m.empty() && m.tile == side)
            for (uint16_t v : m.cells)
                if (size_t(v & gfx::CELL_TILE) < uses.size())
                    uses[v & gfx::CELL_TILE]++;
    return uses;
}

int Editor::replaceTile(int from, int to, bool allMaps)
{
    gfx::Map *cur = map();
    if (!cur || from == to || from < 0 || to < 0 || from > gfx::CELL_TILE || to > gfx::CELL_TILE)
        return 0;
    int side = cur->tile, n = 0;
    begin();
    for (gfx::Map &m : doc_.maps) {
        if (m.empty() || m.tile != side || (!allMaps && &m != cur))
            continue;
        for (uint16_t &v : m.cells)
            if ((v & gfx::CELL_TILE) == from) {
                v = uint16_t((v & ~gfx::CELL_TILE) | to);
                n++;
            }
    }
    if (n)
        changed();
    else
        cancel();
    return n;
}

void Editor::setGuides(bool on)
{
    if (guides_ == on)
        return;
    guides_ = on;
    emit viewChanged();
}

QSize Editor::guide(int i) const
{
    if (i < 0 || i >= gfx::MAPS)
        return QSize();
    return guide_[size_t(i)].isValid() ? guide_[size_t(i)] : defaultGuide(doc_.maps[size_t(i)].tile);
}

void Editor::setGuide(int i, QSize cells)
{
    if (i < 0 || i >= gfx::MAPS || cells.width() < 1 || cells.height() < 1 || guide(i) == cells)
        return;
    /* La de salida no se apunta: si el mapa cambia de tiles, cambia con él. */
    guide_[size_t(i)] = cells == defaultGuide(doc_.maps[size_t(i)].tile) ? QSize() : cells;
    emit guidesChanged();
    emit viewChanged();
}

QString Editor::guidesText() const
{
    QStringList parts;
    for (int i = 0; i < gfx::MAPS; i++)
        if (guide_[size_t(i)].isValid())
            parts << QStringLiteral("%1:%2,%3").arg(i).arg(guide_[size_t(i)].width()).arg(guide_[size_t(i)].height());
    return parts.join(QLatin1Char(';'));
}

void Editor::setGuidesText(const QString &text)
{
    guide_.fill(QSize());
    for (const QString &part : text.split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        QStringList kv = part.split(QLatin1Char(':'));
        QStringList wh = kv.size() == 2 ? kv[1].split(QLatin1Char(',')) : QStringList();
        bool ok1 = false, ok2 = false, ok3 = false;
        int i = kv.value(0).toInt(&ok1), w = wh.value(0).toInt(&ok2), h = wh.value(1).toInt(&ok3);
        if (ok1 && ok2 && ok3 && wh.size() == 2 && i >= 0 && i < gfx::MAPS && w >= 1 && h >= 1 && w <= 32767 && h <= 32767)
            guide_[size_t(i)] = QSize(w, h);
    }
    emit guidesChanged();
    emit viewChanged();
}

void Editor::begin()
{
    undo_.push_back({ doc_, anims_ });
    if (undo_.size() > UNDO_STEPS)
        undo_.pop_front();
    redo_.clear();
}

void Editor::changed()
{
    modified_ = true;
    emit documentChanged();
    emit stateChanged();
}

void Editor::cancel()
{
    if (!undo_.empty() && undo_.back().doc == doc_ && undo_.back().anims == anims_)
        undo_.pop_back();
    emit stateChanged();
}

void Editor::end()
{
    if (!undo_.empty() && undo_.back().doc == doc_ && undo_.back().anims == anims_)
        cancel();
    else
        changed();
}

void Editor::undo()
{
    if (undo_.empty())
        return;
    redo_.push_back({ doc_, anims_ });
    doc_ = undo_.back().doc;
    bool anims = anims_ != undo_.back().anims;
    anims_ = undo_.back().anims;
    undo_.pop_back();
    select(section_, index());          /* lo elegido puede haber dejado de existir */
    changed();
    if (anims)
        emit animationsChanged();
}

void Editor::redo()
{
    if (redo_.empty())
        return;
    undo_.push_back({ doc_, anims_ });
    doc_ = redo_.back().doc;
    bool anims = anims_ != redo_.back().anims;
    anims_ = redo_.back().anims;
    redo_.pop_back();
    select(section_, index());
    changed();
    if (anims)
        emit animationsChanged();
}

void Editor::setDocument(const gfx::Document &doc, const QString &path)
{
    emit leaving();
    doc_ = doc;
    undo_.clear();
    redo_.clear();
    path_ = path;
    modified_ = false;
    for (int s = 0; s < SECTIONS; s++)
        index_[s] = 0;
    anims_.clear();
    playing_ = -1;
    stamp_ = Cells();
    guide_.fill(QSize());
    refs_.clear();
    emit animationsChanged();
    emit guidesChanged();
    emit referencesChanged();
    emit brushChanged();
    emit documentChanged();
    emit selectionChanged();
    emit stateChanged();
}

void Editor::setSaved(const QString &path)
{
    path_ = path;
    modified_ = false;
    emit stateChanged();
}

/* --- Las animaciones ---------------------------------------------------------------- */

int Editor::animationAt(int sprite) const
{
    for (size_t i = 0; i < anims_.size(); i++)
        if (anims_[i].has(sprite))
            return int(i);
    return -1;
}

const Animation *Editor::animation() const
{
    if (section_ != Section::Sprites)
        return nullptr;
    int i = animationAt(index());
    return i < 0 ? nullptr : &anims_[size_t(i)];
}

void Editor::normalize()
{
    std::sort(anims_.begin(), anims_.end(), [](const Animation &a, const Animation &b) { return a.first < b.first; });
    std::vector<Animation> ok;
    for (Animation a : anims_) {
        a.delay = std::clamp(a.delay, 1, 60);
        int from = ok.empty() ? 0 : ok.back().first + ok.back().count;
        if (a.first < from || a.first >= gfx::SPRITES || a.count < 1)
            continue;                   /* pisa a la anterior, o no cabe */
        a.count = std::min(a.count, gfx::SPRITES - a.first);
        ok.push_back(a);
    }
    anims_ = ok;
}

int Editor::maxFrames(int i) const
{
    if (i < 0 || i >= int(anims_.size()))
        return 0;
    int end = i + 1 < int(anims_.size()) ? anims_[size_t(i) + 1].first : gfx::SPRITES;
    return end - anims_[size_t(i)].first;
}

void Editor::addAnimation(int first)
{
    if (first < 0 || first >= gfx::SPRITES || animationAt(first) >= 0)
        return;
    Animation a;
    a.first = first;
    a.count = 1;
    while (first + a.count < gfx::SPRITES && !doc_.sprites[first + a.count].empty() && animationAt(first + a.count) < 0)
        a.count++;
    anims_.push_back(a);
    normalize();
    emit animationsChanged();
}

void Editor::setAnimation(int i, int count, int delay)
{
    if (i < 0 || i >= int(anims_.size()))
        return;
    Animation a = anims_[size_t(i)];
    a.count = std::clamp(count, 1, maxFrames(i));
    a.delay = std::clamp(delay, 1, 60);
    if (a == anims_[size_t(i)])
        return;
    anims_[size_t(i)] = a;
    emit animationsChanged();
}

void Editor::removeAnimation(int i)
{
    if (i < 0 || i >= int(anims_.size()))
        return;
    anims_.erase(anims_.begin() + i);
    setPlaying(-1);
    emit animationsChanged();
}

void Editor::setAnimations(const std::vector<Animation> &list)
{
    anims_ = list;
    normalize();
    emit animationsChanged();
}

QString Editor::animationsText() const
{
    QStringList parts;
    for (const Animation &a : anims_)
        parts << QStringLiteral("%1,%2,%3").arg(a.first).arg(a.count).arg(a.delay);
    return parts.join(QLatin1Char(';'));
}

std::vector<Animation> Editor::animationsFromText(const QString &text)
{
    std::vector<Animation> list;
    for (const QString &part : text.split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
        QStringList n = part.split(QLatin1Char(','));
        bool a = false, b = false, c = false;
        Animation anim;
        if (n.size() == 3) {
            anim.first = n[0].toInt(&a);
            anim.count = n[1].toInt(&b);
            anim.delay = n[2].toInt(&c);
        }
        if (a && b && c)
            list.push_back(anim);
    }
    return list;
}

void Editor::stepFrame(int dir)
{
    if (section_ != Section::Sprites)
        return;
    int i = index();
    if (const Animation *a = animation())
        i = a->first + (i - a->first + dir + a->count) % a->count;
    else
        i += dir;
    select(i);
}

int Editor::duplicateGap() const
{
    if (section_ != Section::Sprites || doc_.sprites[index()].empty())
        return -1;
    for (int j = index() + 1; j < gfx::SPRITES; j++)
        if (doc_.sprites[j].empty())
            return j;
    return -1;
}

bool Editor::duplicateFrame()
{
    int i = index(), gap = duplicateGap();
    if (gap < 0)
        return false;
    begin();
    /* Abre hueco: los que hay entre el elegido y el hueco suben uno. */
    for (int j = gap; j > i + 1; j--)
        doc_.sprites[j] = doc_.sprites[j - 1];
    doc_.sprites[i + 1] = doc_.sprites[i];
    /* Las animaciones: la suya gana un fotograma (salvo que el hueco fuera
     * suyo) y las que empiezan entre medias suben con sus sprites (y
     * pierden el hueco, si lo tenían dentro). */
    for (Animation &a : anims_) {
        bool had = a.has(gap);
        if (a.has(i)) {
            if (!had)
                a.count++;
        } else if (a.first > i && a.first <= gap) {
            a.first++;
            if (had)
                a.count--;
        }
    }
    normalize();
    select(i + 1);
    changed();
    emit animationsChanged();
    return true;
}

void Editor::setOnion(bool on, bool next)
{
    if (onion_ == on && onionNext_ == next)
        return;
    onion_ = on;
    onionNext_ = next;
    emit viewChanged();
}

void Editor::onionFrames(int &prev, int &next) const
{
    prev = next = -1;
    const Animation *a = animation();
    if (!onion_ || !a || a->count < 2)
        return;
    int at = index() - a->first;
    prev = a->first + (at + a->count - 1) % a->count;
    if (onionNext_ && a->count > 2)
        next = a->first + (at + 1) % a->count;
}

void Editor::setPlaying(int sprite)
{
    if (playing_ == sprite)
        return;
    playing_ = sprite;
    emit viewChanged();
}
