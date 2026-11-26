
#pragma once

#include <QObject>
#include <QTimer>

class SimulatedDevice : public QObject {
  Q_OBJECT

public:
  explicit SimulatedDevice(QObject* parent = nullptr);

  bool isRunning() const { return running_; }
  double temperature() const { return temperature_; }
  void setRunning(bool running);

signals:
  void runningChanged(bool running);
  void temperatureChanged(double temperature);

private:
  QTimer timer_;
  bool running_ = false;
  double temperature_ = 25.0;
};
