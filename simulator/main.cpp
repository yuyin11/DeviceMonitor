
#include <QCoreApplication>
#include <QDebug>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>

#include "DeviceSession.h"
#include "SimulatedDevice.h"

int main(int argc, char* argv[]) {
  QCoreApplication app(argc, argv);

  SimulatedDevice device;
  QTcpServer server;

  if (!server.listen(QHostAddress::LocalHost, 9000)) {
    qCritical() << server.errorString();
    return 1;
  }

  qDebug() << "Listening on port 9000";

  QObject::connect(&server, &QTcpServer::newConnection, &server, [&server, &device]() {
    while (server.hasPendingConnections()) {
      auto* peerSocket = server.nextPendingConnection();
      new DeviceSession(peerSocket, device, &server);
    }
  });

  return app.exec();
}
