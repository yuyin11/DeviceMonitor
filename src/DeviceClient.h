
#pragma once

#include <QByteArray>
#include <QObject>
#include <QTimer>

class QTcpSocket;

class DeviceClient : public QObject {
  Q_OBJECT

public:
  explicit DeviceClient(QObject* parent = nullptr);

  void connectToDevice(QString const& host, quint16 port);
  void disconnectFromDevice();

  void startDevice();
  void stopDevice();

signals:
  void temperatureChanged(double temperature);
  void connected();
  void disconnected();
  void errorOccurred(QString const& message);
  void runningChanged(bool running);
  void logMessage(QString const& message);
  void commandPending(QString const& command);
  void commandTimedOut(QString const& command);

private:
  void onReadyRead();
  void processMessage(QByteArray const& message);
  void sendCommand(QByteArray const& command);

  QTcpSocket* socket_;
  QByteArray receiveBuffer_;
  QTimer commandTimer_;
  QString pendingCommand_;
};
