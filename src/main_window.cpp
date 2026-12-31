// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#include "main_window.h"
#include "settings_dialog.h"
#include "theme.h"
#include "ui_main.h"

#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QStyle>
#include <algorithm>
#include <chrono>

#ifndef APP_VERSION
#define APP_VERSION "1.0.0"
#endif

namespace {
constexpr int kHeartbeatIntervalSec = 60;
}

WinKeyerWindow::WinKeyerWindow(QWidget* parent)
    : QMainWindow(parent),
      ui_(new Ui::MainWindow),
      lastTxTime_(std::chrono::steady_clock::now()) {
  ui_->setupUi(this);
  ui_->outputbox->setMaximumBlockCount(1000);
  setStatusBadge("IDLE", false);

  settings_ = QJsonObject{
      {"device", "/dev/ttyUSB0"},
      {"1", "CQ CQ DE N0CALL N0CALL K"},
      {"2", "N0CALL"},
      {"3", "599"},
      {"4", "73"},
      {"5", "TU"},
      {"6", "QRZ?"},
      {"7", ""},
      {"8", ""},
      {"9", ""},
      {"10", ""},
      {"msg_count", 6},
      {"mode_register", "11001110"},
      {"weight", 50},
      {"ptt_lead", 0},
      {"ptt_tail", 0},
      {"farnsworth_wpm", 0},
      {"sidetone_freq", 6},
      {"theme", "dark"},
      {"rpc_port", 8000},
      {"rpc_listen_all", false},
  };

  refreshDevices();

  const QFont monoFont("JetBrains Mono");
  for (int i = 0; i < kMaxMessages; ++i) {
    auto* row = new QWidget(this);
    auto* rowLayout = new QHBoxLayout(row);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    auto* edit = new QLineEdit(row);
    edit->setFont(monoFont);
    auto* btn = new QPushButton(QString("msg %1").arg(i + 1), row);
    btn->setMaximumWidth(70);
    btn->setFont(monoFont);
    rowLayout->addWidget(edit);
    rowLayout->addWidget(btn);
    ui_->messagesLayout->addWidget(row);
    msgRows_[i] = row;
    msgEdits_[i] = edit;
    connect(btn, &QPushButton::clicked, this, [this, edit]() { sendMsg(edit->text()); });
  }

  connect(ui_->comboBox_device, &QComboBox::currentIndexChanged, this, &WinKeyerWindow::changeSerial);
  connect(ui_->refresh_devices_button, &QPushButton::clicked, this, &WinKeyerWindow::refreshDevices);
  connect(ui_->settings_gear, &QPushButton::clicked, this, &WinKeyerWindow::editConfigurationSettings);
  connect(ui_->theme_button, &QPushButton::clicked, this, &WinKeyerWindow::toggleTheme);
  connect(ui_->about_button, &QPushButton::clicked, this, &WinKeyerWindow::showAbout);
  connect(ui_->tune_button, &QPushButton::toggled, this, &WinKeyerWindow::toggleTune);
  connect(ui_->inputbox, &QPlainTextEdit::textChanged, this, &WinKeyerWindow::handleTextChange);
  connect(ui_->spinBox_speed, &QSpinBox::valueChanged, this, &WinKeyerWindow::spinBoxSpeed);
  ui_->spinBox_speed->setValue(20);

  connect(&pollTimer_, &QTimer::timeout, this, &WinKeyerWindow::getWaiting);

  loadSaved();
  hostInit();
}

WinKeyerWindow::~WinKeyerWindow() {
  shutdown();
  delete ui_;
}

quint16 WinKeyerWindow::rpcPort() const {
  return static_cast<quint16>(std::clamp(settings_.value("rpc_port").toInt(8000), 1, 65535));
}

bool WinKeyerWindow::rpcListenAll() const {
  return settings_.value("rpc_listen_all").toBool(false);
}

int WinKeyerWindow::msgCount() const {
  return std::clamp(settings_.value("msg_count").toInt(6), 0, kMaxMessages);
}

void WinKeyerWindow::applyMessageCount() {
  const int count = msgCount();
  for (int i = 0; i < kMaxMessages; ++i) {
    if (msgRows_[i]) msgRows_[i]->setVisible(i < count);
  }
}

void WinKeyerWindow::applyThemeIfChanged(bool force) {
  const bool dark = settings_.value("theme").toString("dark") != "light";
  if (force || dark != appliedDarkTheme_) {
    if (auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
      applyModernTheme(*app, dark);
    }
    appliedDarkTheme_ = dark;
  }
  ui_->theme_button->setText(dark ? "Light" : "Dark");
  ui_->theme_button->setToolTip(dark ? "Switch to Light theme" : "Switch to Dark theme");
}

void WinKeyerWindow::appendNotice(const QString& text) {
  ui_->outputbox->appendPlainText(text);
}

QString WinKeyerWindow::settingsFilePath() const {
  const QString cfg = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
  return cfg + "/linwinkey/settings.json";
}

void WinKeyerWindow::refreshDevices() {
  ui_->comboBox_device->blockSignals(true);
  const QString cur = device_.isEmpty() ? ui_->comboBox_device->currentText() : device_;
  ui_->comboBox_device->clear();
  for (const QString& dev : SerialPort::listDevices()) {
    ui_->comboBox_device->addItem(dev);
  }
  if (!cur.isEmpty()) {
    const int idx = ui_->comboBox_device->findText(cur);
    if (idx >= 0) ui_->comboBox_device->setCurrentIndex(idx);
    else ui_->comboBox_device->setCurrentText(cur);
  }
  ui_->comboBox_device->blockSignals(false);
}

void WinKeyerWindow::loadSaved() {
  const QString path = settingsFilePath();
  const QString legacyPath = QDir::homePath() + "/.pywinkeyer.json";
  QDir().mkpath(QFileInfo(path).absolutePath());

  if (!QFile::exists(path) && QFile::exists(legacyPath)) {
    QFile::copy(legacyPath, path);
  }

  QFile f(path);
  if (f.exists() && f.open(QIODevice::ReadOnly)) {
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (doc.isObject()) {
      const QJsonObject loaded = doc.object();
      for (auto it = loaded.begin(); it != loaded.end(); ++it) {
        settings_[it.key()] = it.value();
      }
    }
    f.close();
  } else if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    f.write(QJsonDocument(settings_).toJson(QJsonDocument::Indented));
    f.close();
  }

  device_ = settings_.value("device").toString("/dev/ttyUSB0");
  applyThemeIfChanged(true);
  for (int i = 0; i < kMaxMessages; ++i) {
    msgEdits_[i]->setText(settings_.value(QString::number(i + 1)).toString());
    connect(msgEdits_[i], &QLineEdit::textChanged, this, &WinKeyerWindow::saveSettingsFile);
  }
  applyMessageCount();
  adjustSize();
}

void WinKeyerWindow::saveSettingsFile() {
  for (int i = 0; i < kMaxMessages; ++i) {
    settings_[QString::number(i + 1)] = msgEdits_[i]->text();
  }

  const QString path = settingsFilePath();
  QDir().mkpath(QFileInfo(path).absolutePath());
  QFile f(path);
  if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    f.write(QJsonDocument(settings_).toJson(QJsonDocument::Indented));
    f.close();
  }
  applyThemeIfChanged(false);
}

void WinKeyerWindow::applyKeyerSettings() {
  if (!port_.isOpen()) return;
  setMode();
  applyKeyerExtras();
}

void WinKeyerWindow::changeSerial() {
  device_ = ui_->comboBox_device->currentText();
  settings_["device"] = device_;
  saveSettingsFile();
  hostInit();
}

void WinKeyerWindow::hostInit() {
  ++openEpoch_;
  pollTimer_.stop();
  setStatusBadge("IDLE", false);
  ui_->outputbox->clear();
  ui_->comboBox_device->blockSignals(true);
  int idx = ui_->comboBox_device->findText(device_);
  if (idx >= 0) {
    ui_->comboBox_device->setCurrentIndex(idx);
  } else {
    ui_->comboBox_device->setCurrentText(device_);
  }
  ui_->comboBox_device->blockSignals(false);

  QString err;
  if (!port_.open(device_, &err)) {
    ui_->outputbox->insertPlainText("Unable to open serial port: " + device_ + " (" + err + ")");
    return;
  }
  hostOpen();
}

void WinKeyerWindow::hostOpen() {
  const uint64_t epoch = openEpoch_;
  hostClose();
  // Non-blocking reset wait (1000 ms), then Host Open (0x00 0x02), then 500 ms version check.
  QTimer::singleShot(1000, this, [this, epoch]() {
    if (shuttingDown_ || epoch != openEpoch_ || !port_.isOpen()) return;
    portWrite(QByteArray("\x00\x02", 2));
    QTimer::singleShot(500, this, [this, epoch]() {
      if (shuttingDown_ || epoch != openEpoch_ || !port_.isOpen()) return;
      const QByteArray ver = port_.readAvailable(255);
      if (ver.isEmpty()) {
        ui_->outputbox->clear();
        ui_->outputbox->insertPlainText(device_ + " is open but WinKeyer is not responding");
      }
      pollTimer_.start(100);
      // POTSET: min=5 WPM, range=50 WPM (5-55 WPM)
      portWrite(QByteArray("\x05\x05\x32\x00", 4));
      // Request current pot speed
      portWrite(QByteArray("\x07", 1));
      applyKeyerSettings();
    });
  });
}

void WinKeyerWindow::hostClose() {
  if (port_.isOpen()) {
    portWrite(QByteArray("\x00\x03", 2));
  }
}

void WinKeyerWindow::portWrite(const QByteArray& data) {
  if (!port_.isOpen()) return;
  QString err;
  if (!port_.writeBytes(data, &err)) {
    if (!writeTimeoutLogged_) {
      qWarning("portWrite failed: %s", qPrintable(err));
      writeTimeoutLogged_ = true;
    }
    return;
  }
  writeTimeoutLogged_ = false;
  lastTxTime_ = std::chrono::steady_clock::now();
}

void WinKeyerWindow::setSpeed(int speed) {
  if (!port_.isOpen()) return;
  const quint8 wpm = static_cast<quint8>(std::clamp(speed, 5, 55));
  QByteArray cmd;
  cmd.append(char(0x02));
  cmd.append(static_cast<char>(wpm));
  portWrite(cmd);
  ui_->spinBox_speed->blockSignals(true);
  ui_->spinBox_speed->setValue(wpm);
  ui_->spinBox_speed->blockSignals(false);
}

void WinKeyerWindow::potSpeed(quint8 raw) {
  setSpeed(static_cast<int>(raw) - 123);
}

void WinKeyerWindow::spinBoxSpeed(int value) {
  setSpeed(value);
}

void WinKeyerWindow::setMode() {
  if (!port_.isOpen()) return;
  const QString bin = settings_.value("mode_register").toString("11001110");
  bool ok = false;
  const quint8 reg = static_cast<quint8>(bin.toInt(&ok, 2));
  if (!ok) return;
  QByteArray cmd;
  cmd.append(char(0x0E));
  cmd.append(static_cast<char>(reg));
  portWrite(cmd);
}

void WinKeyerWindow::applyKeyerExtras() {
  if (!port_.isOpen()) return;
  // Enable KeyOut 1 (bit 2) and PTT output (bit 0) -> 0x05
  portWrite(QByteArray("\x09\x05", 2));

  const int weight = settings_.value("weight").toInt(50);
  if (weight >= 10 && weight <= 90) {
    QByteArray cmd;
    cmd.append(char(0x03));
    cmd.append(static_cast<char>(weight));
    portWrite(cmd);
  }

  const int pttLead = std::clamp(settings_.value("ptt_lead").toInt(0) / 10, 0, 250);
  const int pttTail = std::clamp(settings_.value("ptt_tail").toInt(0) / 10, 0, 250);
  QByteArray pttCmd;
  pttCmd.append(char(0x04));
  pttCmd.append(static_cast<char>(pttLead));
  pttCmd.append(static_cast<char>(pttTail));
  portWrite(pttCmd);

  const int farns = settings_.value("farnsworth_wpm").toInt(0);
  if (farns == 0 || (farns >= 10 && farns <= 99)) {
    QByteArray cmd;
    cmd.append(char(0x0D));
    cmd.append(static_cast<char>(farns));
    portWrite(cmd);
  }

  const int sidetone = settings_.value("sidetone_freq").toInt(6);
  if (sidetone >= 0 && sidetone <= 15) {
    QByteArray cmd;
    cmd.append(char(0x01));
    cmd.append(static_cast<char>(sidetone));
    portWrite(cmd);
  }
}

void WinKeyerWindow::setStatusBadge(const QString& text, bool tx) {
  ui_->status_badge->setText(text);
  if (ui_->status_badge->property("tx").toBool() != tx) {
    ui_->status_badge->setProperty("tx", tx);
    ui_->status_badge->style()->unpolish(ui_->status_badge);
    ui_->status_badge->style()->polish(ui_->status_badge);
  }
}

void WinKeyerWindow::sendBlended(const QString& msg) {
  if (!port_.isOpen() || msg.isEmpty()) return;
  QByteArray cmd;
  cmd.append(char(0x1B));
  cmd.append(msg.toUpper().toLatin1());
  portWrite(cmd);
}

void WinKeyerWindow::send(const QString& msg) {
  if (!port_.isOpen() || msg.isEmpty()) return;
  portWrite(msg.toUpper().toLatin1());
}

void WinKeyerWindow::sendBackspace() {
  if (!port_.isOpen()) return;
  portWrite(QByteArray("\x08", 1));
}

void WinKeyerWindow::toggleTune(bool checked) {
  if (checked) tuneOn();
  else tuneOff();
}

void WinKeyerWindow::tuneOn() {
  if (!port_.isOpen()) return;
  portWrite(QByteArray("\x0B\x01", 2));
  setStatusBadge("TUNE", true);
}

void WinKeyerWindow::tuneOff() {
  if (!port_.isOpen()) return;
  portWrite(QByteArray("\x0B\x00", 2));
  setStatusBadge("IDLE", false);
}

void WinKeyerWindow::clearBuffer() {
  if (ui_->tune_button->isChecked()) {
    ui_->tune_button->blockSignals(true);
    ui_->tune_button->setChecked(false);
    ui_->tune_button->blockSignals(false);
  }
  setStatusBadge("IDLE", false);
  if (!port_.isOpen()) return;
  portWrite(QByteArray("\x0A", 1));
}

void WinKeyerWindow::sendMsg(const QString& text) {
  if (!port_.isOpen() || text.isEmpty()) return;
  portWrite(text.toUpper().toLatin1());
}

void WinKeyerWindow::handleTextChange() {
  const QString newText = ui_->inputbox->toPlainText();
  qsizetype common = 0;
  const qsizetype lim = std::min(oldText_.size(), newText.size());
  while (common < lim && oldText_[common] == newText[common]) {
    ++common;
  }
  const qsizetype deleted = oldText_.size() - common;
  for (qsizetype i = 0; i < deleted; ++i) {
    sendBackspace();
  }
  if (common < newText.size()) {
    send(newText.mid(common));
  }
  oldText_ = newText;
}

void WinKeyerWindow::getWaiting() {
  if (shuttingDown_ || !port_.isOpen()) return;

  const auto now = std::chrono::steady_clock::now();
  if (std::chrono::duration_cast<std::chrono::seconds>(now - lastTxTime_).count() >= kHeartbeatIntervalSec) {
    portWrite(QByteArray("\x15", 1));
  }

  const int waiting = port_.bytesWaiting();
  if (waiting < 0) {
    if (!shuttingDown_) hostInit();
    return;
  }
  if (waiting == 0) return;

  const QByteArray bytes = port_.readAvailable(waiting);
  for (unsigned char b : bytes) {
    if ((b & 0xC0) == 0xC0) {
      if (b & 0x04) setStatusBadge("TX", true);
      else if (b & 0x01) setStatusBadge("BUSY", true);
      else if (!ui_->tune_button->isChecked()) setStatusBadge("IDLE", false);
    } else if ((b & 0xC0) == 0x80) {
      potSpeed(b);
    } else if (b >= 0x20 && b <= 0x7E) {
      ui_->outputbox->insertPlainText(QString(QChar(b)));
    }
  }
}

void WinKeyerWindow::toggleTheme() {
  const bool wasDark = settings_.value("theme").toString("dark") != "light";
  settings_["theme"] = wasDark ? "light" : "dark";
  saveSettingsFile();
}

void WinKeyerWindow::showAbout() {
  QMessageBox::about(
      this, "About LinWinKey",
      QString("<h3>LinWinKey %1</h3>"
              "<p>CW serial keyer controller and XML-RPC bridge for Linux.</p>"
              "<p>Compatible with the K1EL WinKeyer serial protocol (1200 8N2).</p>"
              "<p>Based on <a href=\"https://github.com/mbridak/PyWinKeyerSerial\">PyWinKeyerSerial</a> "
              "by Michael Bridak (K6GTE).<br>"
              "Copyright &copy; 2021-2026 Michael Bridak (K6GTE)<br>"
              "Copyright &copy; 2026 Stephane Montpetit (VE2SG)<br>"
              "Licensed under GPL-3.0-or-later</p>")
          .arg(APP_VERSION));
}

void WinKeyerWindow::editConfigurationSettings() {
  const bool oldLan = rpcListenAll();
  const quint16 oldPort = rpcPort();
  const int oldCount = msgCount();
  auto* dlg = new SettingsDialog(settings_, this);
  dlg->setAttribute(Qt::WA_DeleteOnClose);
  connect(dlg, &QDialog::accepted, this, [this, dlg, oldLan, oldPort, oldCount]() {
    dlg->saveChanges();
    saveSettingsFile();
    applyKeyerSettings();
    if (msgCount() != oldCount) {
      applyMessageCount();
      adjustSize();
    }
    if (rpcPort() != oldPort || rpcListenAll() != oldLan) {
      emit rpcConfigChanged(rpcPort(), rpcListenAll());
    }
  });
  dlg->open();
}

void WinKeyerWindow::shutdown() {
  if (shuttingDown_) return;
  shuttingDown_ = true;
  ++openEpoch_;
  pollTimer_.stop();
  hostClose();
  port_.close();
}

void WinKeyerWindow::closeEvent(QCloseEvent* event) {
  shutdown();
  QMainWindow::closeEvent(event);
}
