
#include "DeviceSession.h"

#include <QDebug>
#include <QTcpSocket>
#include <QTimer>

#include "SimulatedDevice.h"

DeviceSession::DeviceSession(QTcpSocket* peerSocket, SimulatedDevice& device, QObject* parent)
    : QObject(parent), peerSocket_(peerSocket), device_(device) {
  Q_ASSERT(peerSocket_);
  peerSocket_->setParent(this);

  connect(peerSocket_, &QTcpSocket::readyRead, this, &DeviceSession::onReadyRead);
  connect(peerSocket_, &QTcpSocket::disconnected, this, &QObject::deleteLater);
  connect(&device_, &SimulatedDevice::runningChanged, this, &DeviceSession::sendState);
  connect(&device_, &SimulatedDevice::temperatureChanged, this, &DeviceSession::sendTemperature);

  qDebug() << "DeviceSession created";

  sendState();
  sendTemperature(device_.temperature());
}

DeviceSession::~DeviceSession() { qDebug() << "DeviceSession destroyed"; }

void DeviceSession::onReadyRead() {
  receiveBuffer_.append(peerSocket_->readAll());
  while (true) {
    qsizetype pos = receiveBuffer_.indexOf('\n');
    if (pos == -1) break;

    QByteArray command = receiveBuffer_.left(pos);
    receiveBuffer_.remove(0, pos + 1);
    processCommand(command);
  }
}

void DeviceSession::processCommand(QByteArray const& command) {
  if (command != "START" && command != "STOP") {
    peerSocket_->write("ERROR:UNKNOWN_COMMAND\n");
    return;
  }

  bool const requestedRunning = (command == "START");
  if (device_.isRunning() == requestedRunning) {
    sendState();
    return;
  }

  device_.setRunning(requestedRunning);
}

void DeviceSession::sendState() { peerSocket_->write(device_.isRunning() ? "STATE:RUNNING\n" : "STATE:STOPPED\n"); }

void DeviceSession::sendTemperature(double temperature) {
  peerSocket_->write("TEMP:" + QByteArray::number(temperature, 'f', 1) + '\n');
}
