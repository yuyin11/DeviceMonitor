
#pragma once

#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

class TemperaturePlot : public QWidget {
public:
  explicit TemperaturePlot(QWidget* parent = nullptr);

  void addSample(double temperature);
  void beginSegment();

protected:
  void paintEvent(QPaintEvent* event) override;

private:
  struct Sample {
    qint64 timeMs;
    double temperature;
    bool startsSegment;
  };

  static constexpr qint64 windowMs_ = 60'000;
  QElapsedTimer clock_;
  QVector<Sample> samples_;
  bool nextStartsSegment_ = true;
};
