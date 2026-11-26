
#include "DeviceClient.h"

#include <qabstractsocket.h>
#include <qtypes.h>

#include <QAbstractSocket>
#include <QTcpSocket>

DeviceClient::DeviceClient(QObject* parent) : QObject(parent), socket_(new QTcpSocket(this)) {
  commandTimer_.setSingleShot(true);
  commandTimer_.setInterval(3000);

  connect(socket_, &QTcpSocket::connected, this, &DeviceClient::connected);

  connect(socket_, &QTcpSocket::disconnected, this, [this]() {
    receiveBuffer_.clear();
    commandTimer_.stop();
    pendingCommand_.clear();
    emit disconnected();
  });

  connect(socket_, &QTcpSocket::readyRead, this, &DeviceClient::onReadyRead);

  connect(socket_, &QTcpSocket::errorOccurred, this, [this]() { emit errorOccurred(socket_->errorString()); });

  connect(&commandTimer_, &QTimer::timeout, this, [this]() { emit commandTimedOut(pendingCommand_); });
}

void DeviceClient::connectToDevice(const QString& host, quint16 port) { socket_->connectToHost(host, port); }

void DeviceClient::disconnectFromDevice() { socket_->disconnectFromHost(); }

void DeviceClient::onReadyRead() {
  receiveBuffer_.append(socket_->readAll());

  while (true) {
    qsizetype pos = receiveBuffer_.indexOf('\n');
    if (pos == -1) break;

    QByteArray message = receiveBuffer_.left(pos);
    receiveBuffer_.remove(0, pos + 1);
    processMessage(message);
  }
}

void DeviceClient::processMessage(QByteArray const& message) {
  emit logMessage("RX <- " + QString::fromUtf8(message));

  if (message.startsWith("TEMP:")) {
    bool ok = false;

    double temperature = message.mid(5).toDouble(&ok);

    if (ok) emit temperatureChanged(temperature);
  } else if (message == "STATE:RUNNING" || message == "STATE:STOPPED") {
    commandTimer_.stop();
    pendingCommand_.clear();
    emit runningChanged(message == "STATE:RUNNING");
  } else {
    emit errorOccurred("Unknown message: " + QString::fromUtf8(message));
  }
}

void DeviceClient::startDevice() { sendCommand("START"); }

void DeviceClient::stopDevice() { sendCommand("STOP"); }

void DeviceClient::sendCommand(QByteArray const& command) {
  if (socket_->state() != QAbstractSocket::ConnectedState || !pendingCommand_.isEmpty()) {
    return;
  }

  QByteArray const line = command + '\n';

  if (socket_->write(line) != line.size()) {
    emit logMessage("命令写入失败：" + QString::fromLatin1(command));
    socket_->abort();
    return;
  }

  pendingCommand_ = QString::fromLatin1(command);
  commandTimer_.start();
  emit logMessage("TX -> " + pendingCommand_);
  emit commandPending(pendingCommand_);
}
