// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#pragma once

#include <QObject>
#include <QTcpServer>
#include <QString>

class RpcServer : public QObject {
  Q_OBJECT
 public:
  explicit RpcServer(QObject* parent = nullptr);
  bool start(quint16 port = 8000, bool listenAll = false);
  void stop();
  QString errorString() const { return server_.errorString(); }
  bool isListening() const { return server_.isListening(); }

 signals:
  void sendTextRequested(const QString& text);
  void setSpeedRequested(int wpm);
  void sendBlendedRequested(const QString& text);
  void tuneOnRequested();
  void tuneOffRequested();
  void clearBufferRequested();

 private slots:
  void onNewConnection();

 private:
  void handleRequest(QTcpSocket* sock, const QByteArray& raw);
  QByteArray buildXmlReply(const QString& bodyXml);
  QByteArray buildFaultReply(int code, const QString& msg);

  QTcpServer server_;
};
