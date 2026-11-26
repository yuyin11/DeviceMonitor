
#pragma once

#include <QByteArray>
#include <QObject>

class QTcpSocket;
class QTimer;
class SimulatedDevice;

class DeviceSession : public QObject {
  Q_OBJECT

public:
  explicit DeviceSession(QTcpSocket* peerSocket, SimulatedDevice& device, QObject* parent = nullptr);
  ~DeviceSession() override;

private:
  void onReadyRead();
  void processCommand(QByteArray const& command);

  void sendState();
  void sendTemperature(double temperature);

  QTcpSocket* peerSocket_;
  SimulatedDevice& device_;

  QByteArray receiveBuffer_;
};
