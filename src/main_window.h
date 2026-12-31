// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#pragma once

#include <QJsonObject>
#include <QMainWindow>
#include <QTimer>
#include <array>
#include <chrono>
#include <cstdint>

#include "serial_port.h"

class QLineEdit;
class QWidget;

namespace Ui {
class MainWindow;
}

class WinKeyerWindow : public QMainWindow {
  Q_OBJECT
 public:
  explicit WinKeyerWindow(QWidget* parent = nullptr);
  ~WinKeyerWindow() override;

  void shutdown();
  quint16 rpcPort() const;
  bool rpcListenAll() const;
  int msgCount() const;
  void appendNotice(const QString& text);

 signals:
  void rpcConfigChanged(quint16 port, bool listenAll);

 public slots:
  void send(const QString& msg);
  void setSpeed(int speed);
  void sendBlended(const QString& msg);
  void toggleTune(bool checked);
  void tuneOn();
  void tuneOff();
  void clearBuffer();

 protected:
  void closeEvent(QCloseEvent* event) override;

 private slots:
  void changeSerial();
  void refreshDevices();
  void spinBoxSpeed(int value);
  void handleTextChange();
  void getWaiting();
  void editConfigurationSettings();
  void toggleTheme();
  void showAbout();
  void saveSettingsFile();

 private:
  void loadSaved();
  void hostInit();
  void hostOpen();
  void hostClose();
  void portWrite(const QByteArray& data);
  void potSpeed(quint8 raw);
  void setMode();
  void applyKeyerExtras();
  void applyKeyerSettings();
  void setStatusBadge(const QString& text, bool tx);
  void applyMessageCount();
  void applyThemeIfChanged(bool force = false);
  void sendBackspace();
  void sendMsg(const QString& text);
  QString settingsFilePath() const;

  static constexpr int kMaxMessages = 10;

  Ui::MainWindow* ui_ = nullptr;
  SerialPort port_;
  QTimer pollTimer_;
  QJsonObject settings_;
  QString device_;
  QString oldText_;
  std::array<QWidget*, kMaxMessages> msgRows_{};
  std::array<QLineEdit*, kMaxMessages> msgEdits_{};
  std::chrono::steady_clock::time_point lastTxTime_;
  uint64_t openEpoch_ = 0;
  bool shuttingDown_ = false;
  bool writeTimeoutLogged_ = false;
  bool appliedDarkTheme_ = true;
};
