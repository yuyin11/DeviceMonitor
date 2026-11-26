
#include "MainWindow.h"

#include <qlabel.h>
#include <qnamespace.h>
#include <qobject.h>
#include <qpushbutton.h>

#include <QDateTime>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "DeviceClient.h"
#include "TemperaturePlot.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  setWindowTitle("Device Monitor");
  resize(600, 450);

  auto* central = new QWidget(this);
  auto* layout = new QVBoxLayout(central);
  auto* plot = new TemperaturePlot(central);
  auto* hostEdit = new QLineEdit("127.0.0.1", central);
  auto* exportButton = new QPushButton("导出温度 CSV", central);

  auto* portSpin = new QSpinBox(central);
  portSpin->setRange(1, 65535);
  portSpin->setValue(9000);

  auto* connectionForm = new QFormLayout;
  connectionForm->addRow("主机地址", hostEdit);
  connectionForm->addRow("端口", portSpin);
  layout->addLayout(connectionForm);

  connectionLabel_ = new QLabel("连接状态：未连接", central);
  runningLabel_ = new QLabel("设备状态：未知", central);
  temperatureLabel_ = new QLabel("温度：-- °C", central);
  alarmLabel_ = new QLabel("温度报警：等待采样", central);
  connectButton_ = new QPushButton("连接设备", central);
  disconnectButton_ = new QPushButton("断开设备", central);
  startButton_ = new QPushButton("启动设备", central);
  stopButton_ = new QPushButton("停止设备", central);
  logEdit_ = new QPlainTextEdit(central);

  startButton_->setEnabled(false);
  stopButton_->setEnabled(false);
  disconnectButton_->setEnabled(false);
  logEdit_->setReadOnly(true);
  logEdit_->setMaximumBlockCount(1000);

  layout->addWidget(connectionLabel_);
  layout->addWidget(temperatureLabel_);
  layout->addWidget(alarmLabel_);
  layout->addWidget(plot);
  layout->addWidget(runningLabel_);
  layout->addWidget(connectButton_);
  layout->addWidget(disconnectButton_);
  layout->addWidget(startButton_);
  layout->addWidget(stopButton_);
  layout->addWidget(logEdit_);
  layout->addWidget(exportButton);

  setCentralWidget(central);

  client_ = new DeviceClient(this);

  connect(client_, &DeviceClient::logMessage, this, &MainWindow::appendLog);

  // connect Button
  connect(connectButton_, &QPushButton::clicked, this, [this, hostEdit, portSpin]() {
    QString const host = hostEdit->text().trimmed();
    if (host.isEmpty()) {
      connectionLabel_->setText("请输入主机地址");
      hostEdit->setFocus();
      return;
    }

    auto const port = static_cast<quint16>(portSpin->value());
    QString const target = QString("%1:%2").arg(host).arg(port);

    connectButton_->setEnabled(false);
    connectionLabel_->setText("连接状态：连接中" + target);
    client_->connectToDevice(host, port);
  });

  // disconnectButton
  connect(disconnectButton_, &QPushButton::clicked, client_, [this]() {
    disconnectButton_->setEnabled(false);
    startButton_->setEnabled(false);
    connectionLabel_->setText("连接状态：正在断开");

    client_->disconnectFromDevice();
  });

  // start Button
  connect(startButton_, &QPushButton::clicked, client_, &DeviceClient::startDevice);

  // stop Button
  connect(stopButton_, &QPushButton::clicked, client_, &DeviceClient::stopDevice);

  // client connected
  connect(client_, &DeviceClient::connected, this, [this]() {
    disconnectButton_->setEnabled(true);
    connectionLabel_->setText("连接状态：已连接");
    runningLabel_->setText("设备状态：等待反馈");
    appendLog("连接设备成功");
  });

  // client disconnected
  connect(client_, &DeviceClient::disconnected, this, [this]() {
    connectionLabel_->setText("连接状态：已断开");
    runningLabel_->setText("设备状态：未知");
    temperatureLabel_->setText("温度：-- °C");
    startButton_->setEnabled(false);
    stopButton_->setEnabled(false);
    connectButton_->setEnabled(true);
    disconnectButton_->setEnabled(false);
    appendLog("设备连接已断开");

    alarmState_ = AlarmState::Unknown;
    alarmLabel_->setText("温度报警：等待采样");
  });

  // status chamessage == "STATE:RUNNING"
  connect(client_, &DeviceClient::runningChanged, this, [this](bool running) {
    runningLabel_->setText(running ? "设备状态：运行中" : "设备状态：已停止");
    startButton_->setEnabled(!running);
    stopButton_->setEnabled(running);
  });

  // temperature changed
  connect(client_, &DeviceClient::temperatureChanged, this, [this](double temperature) {
    temperatureLabel_->setText(QString("温度：%1 °C").arg(temperature, 0, 'f', 1));
    records_.push_back({QDateTime::currentDateTimeUtc(), temperature});
  });

  // error
  connect(client_, &DeviceClient::errorOccurred, this, [this](QString const& message) {
    connectionLabel_->setText("错误：" + message);
    connectButton_->setEnabled(true);
    appendLog("错误：" + message);
  });

  connect(client_, &DeviceClient::commandPending, this, [this](QString const& command) {
    startButton_->setEnabled(false);
    stopButton_->setEnabled(false);
    runningLabel_->setText("设备状态：等待 " + command + " 确认");
  });

  connect(client_, &DeviceClient::commandTimedOut, this, [this](QString const& command) {
    appendLog(command + " 确认超时");
    runningLabel_->setText("设备状态：未知（确认超时）");
  });

  // Plot
  connect(client_, &DeviceClient::temperatureChanged, plot, &TemperaturePlot::addSample);
  connect(client_, &DeviceClient::disconnected, plot, &TemperaturePlot::beginSegment);

  // Alarm
  connect(client_, &DeviceClient::temperatureChanged, this, &MainWindow::updateTemperatureAlarm);

  // CSV
  connect(exportButton, &QPushButton::clicked, this, &MainWindow::exportCsv);

  // for (double t : {29.5, 30.0, 30.5, 29.5, 29.0}) {
  //   updateTemperatureAlarm(t);
  // }
}

void MainWindow::appendLog(QString const& message) {
  QString const time = QDateTime::currentDateTime().toString("HH:mm::ss.zzz");

  logEdit_->appendPlainText(QString("[%1] %2").arg(time).arg(message));
}

void MainWindow::updateTemperatureAlarm(double temperature) {
  constexpr double triggerTemperature = 30.0;
  constexpr double recoveryTemperature = 29.0;

  AlarmState next;
  if (temperature >= triggerTemperature) {
    next = AlarmState::High;
  } else if (alarmState_ == AlarmState::High && temperature > recoveryTemperature) {
    next = AlarmState::High;
  } else {
    next = AlarmState::Normal;
  }

  if (next == alarmState_) return;

  AlarmState const previous = alarmState_;
  alarmState_ = next;
  QString const value = QString::number(temperature, 'f', 1);

  if (next == AlarmState::High) {
    alarmLabel_->setText("温度报警：高温");
    appendLog(QString("高温报警：%1°C").arg(value));
  } else {
    alarmLabel_->setText("温度报警：正常");
    if (previous == AlarmState::High) {
      appendLog(QString("高温解除：%1°C").arg(value));
    }
  }
}

void MainWindow::exportCsv() {
  if (records_.isEmpty()) {
    appendLog("暂无温度采样，请连接设备后再导出");
    return;
  }

  auto const snapshot = records_;

  QString const path = QFileDialog::getSaveFileName(this, "导出温度采样", "temperature.csv", "CSV 文件(*.csv)");
  if (path.isEmpty()) return;

  QSaveFile file(path);
  if (!file.open(QIODevice::WriteOnly)) {
    appendLog("无法创建 CSV：" + file.errorString());
    return;
  }

  QByteArray csv = "received_at_utc,temperature_c\n";
  for (auto const& record : snapshot) {
    csv += record.receiveAtUtc.toString(Qt::ISODateWithMs).toUtf8();
    csv += ',';
    csv += QByteArray::number(record.temperature, 'f', 1);
    csv += '\n';
  }

  if (file.write(csv) != csv.size()) {
    appendLog("写入 CSV 失败：" + file.errorString());
    return;
  }

  if (!file.commit()) {
    appendLog("保存 CSV 失败：" + file.errorString());
    return;
  }

  appendLog(QString("已导出 %1 条温度记录：%2").arg(snapshot.size()).arg(path));
}
