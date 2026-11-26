
#pragma once

#include <QDateTime>
#include <QMainWindow>
#include <QVector>

class QLabel;
class QPushButton;
class DeviceClient;
class QPlainTextEdit;

class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);

private:
  void appendLog(QString const& message);
  void updateTemperatureAlarm(double temperature);
  void exportCsv();

  QLabel* temperatureLabel_;
  QLabel* connectionLabel_;
  QLabel* runningLabel_;
  QLabel* alarmLabel_;

  QPushButton* connectButton_;
  QPushButton* disconnectButton_;
  QPushButton* startButton_;
  QPushButton* stopButton_;

  QPlainTextEdit* logEdit_;

  DeviceClient* client_;

  enum class AlarmState { Unknown, Normal, High };
  AlarmState alarmState_ = AlarmState::Unknown;

  struct TemperatureRecord {
    QDateTime receiveAtUtc;
    double temperature;
  };
  QVector<TemperatureRecord> records_;
};
