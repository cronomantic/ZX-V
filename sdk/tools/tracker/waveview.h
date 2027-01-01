/*
 * waveview.h - Una muestra de los canales de muestras, a la vista: su onda
 * entera de izquierda a derecha y, en otro color, lo que se repite (el
 * bucle). Un clic (o arrastrar) pone dónde empieza el bucle; arrastrar con
 * el botón derecho selecciona un trozo, para retocarlo (D282).
 */
#ifndef ZXV_TRACKER_WAVEVIEW_H
#define ZXV_TRACKER_WAVEVIEW_H

#include <QWidget>

#include <cstdint>
#include <vector>

class Editor;

class WaveView : public QWidget
{
    Q_OBJECT

public:
    explicit WaveView(Editor *ed, QWidget *parent = nullptr);
    void setWave(int w);
    int wave() const { return wave_; }
    /* El trozo seleccionado: de selectionFrom() a selectionTo(), sin incluirla. */
    bool hasSelection() const { return selTo_ > selFrom_; }
    uint32_t selectionFrom() const { return selFrom_; }
    uint32_t selectionTo() const { return selTo_; }
    void select(uint32_t from, uint32_t to);
    void clearSelection() { select(0, 0); }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /* Dónde empieza el bucle: start, al pulsar (lo de después, arrastrando). */
    void loopChanged(uint32_t from, bool start);
    void selectionChanged();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;

private:
    void reload();
    uint32_t sampleAt(int x) const;

    Editor *ed_;
    int wave_ = -1;
    std::vector<int16_t> samples_;
    uint32_t selFrom_ = 0, selTo_ = 0, anchor_ = 0;
};

#endif // ZXV_TRACKER_WAVEVIEW_H
