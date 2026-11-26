
#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);

  app.setDesktopFileName("dev.qt.DeviceMonitor");

  MainWindow window;
  window.show();

  return app.exec();
}
