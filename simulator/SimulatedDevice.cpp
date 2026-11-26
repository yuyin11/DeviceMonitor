
#include "SimulatedDevice.h"

SimulatedDevice::SimulatedDevice(QObject* parent) : QObject(parent) {
  timer_.setInterval(1000);
  connect(&timer_, &QTimer::timeout, this, [this]() {
    temperature_ += 0.5;
    emit temperatureChanged(temperature_);
  });
}

void SimulatedDevice::setRunning(bool running) {
  if (running_ == running) return;

  running_ = running;
  if (running_) {
    timer_.start();
  } else {
    timer_.stop();
  }
  emit runningChanged(running_);
}
