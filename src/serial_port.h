// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

class SerialPort {
 public:
  SerialPort() = default;
  ~SerialPort();

  SerialPort(const SerialPort&) = delete;
  SerialPort& operator=(const SerialPort&) = delete;

  bool open(const QString& device, QString* err = nullptr);
  void close();
  bool isOpen() const { return fd_ >= 0; }

  bool writeBytes(const QByteArray& data, QString* err = nullptr);
  int bytesWaiting() const;
  QByteArray readAvailable(int maxBytes = 256);

  static QStringList listDevices();

 private:
  int fd_ = -1;
};
