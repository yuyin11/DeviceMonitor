
#include "TemperaturePlot.h"

#include <qpainterpath.h>
#include <qpoint.h>
#include <qtypes.h>

#include <QPainter>
#include <QPainterPath>
#include <algorithm>

TemperaturePlot::TemperaturePlot(QWidget* parent) : QWidget(parent) {
  setMinimumHeight(160);
  clock_.start();
}

void TemperaturePlot::beginSegment() { nextStartsSegment_ = true; }

void TemperaturePlot::addSample(double temperature) {
  qint64 const now = clock_.elapsed();
  samples_.push_back({now, temperature, nextStartsSegment_});
  nextStartsSegment_ = false;

  while (!samples_.isEmpty() && samples_.front().timeMs < now - windowMs_) {
    samples_.removeFirst();
  }

  update();
}

void TemperaturePlot::paintEvent(QPaintEvent*) {
  QPainter painter(this);

  painter.setRenderHint(QPainter::Antialiasing);

  QRectF const area = QRectF(rect()).adjusted(52, 12, -14, -28);
  if (area.isEmpty()) return;

  QColor const ink = palette().color(QPalette::WindowText);
  painter.setPen(ink);

  painter.drawLine(area.bottomLeft(), area.bottomRight());
  painter.drawLine(area.topLeft(), area.bottomLeft());

  if (samples_.isEmpty()) {
    painter.drawText(area, Qt::AlignCenter, "等待温度数据");
    return;
  }

  double low = samples_.front().temperature;
  double high = low;
  for (auto const& sample : samples_) {
    low = std::min(low, sample.temperature);
    high = std::max(high, sample.temperature);
  }
  low -= 0.5;
  high += 0.5;

  painter.drawText(QPointF(4, area.top() + 10), QString::number(high, 'f', 1));
  painter.drawText(QPointF(4, area.bottom()), QString::number(low, 'f', 1));

  painter.drawText(area.bottomLeft() + QPointF(0, 20), "-60 s");

  painter.drawText(area.bottomRight() + QPointF(-30, 20), "0 s");

  qint64 const rightMs = samples_.back().timeMs;
  qint64 const leftMs = rightMs - windowMs_;
  QPainterPath path;
  painter.setPen(QPen(ink, 2));

  for (qsizetype i = 0; i < samples_.size(); ++i) {
    auto const& sample = samples_[i];
    double const x = area.left() + area.width() * double(sample.timeMs - leftMs) / windowMs_;
    double const y = area.bottom() - area.height() * (sample.temperature - low) / (high - low);
    QPointF const point(x, y);

    if (i == 0 || sample.startsSegment) {
      path.moveTo(point);
      painter.drawPoint(point);
    } else {
      path.lineTo(point);
    }
  }
  painter.drawPath(path);
}
