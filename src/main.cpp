// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#include "main_window.h"
#include "rpc_server.h"
#include "theme.h"

#include <QApplication>
#include <QDir>
#include <QFontDatabase>
#include <QIcon>
#include <QMessageBox>
#include <QTimer>
#include <csignal>
#include <cstdio>
#include <cstring>

#ifndef APP_VERSION
#define APP_VERSION "1.0.0"
#endif

namespace {
volatile std::sig_atomic_t gQuitRequested = 0;

void handleSignal(int) {
  gQuitRequested = 1;
}

QString resolveAssetsDir() {
  const QString installed = QCoreApplication::applicationDirPath() + "/../share/linwinkey";
  if (QDir(installed).exists()) return installed;
  return QString(APP_ASSETS_DIR);
}
}  // namespace

int main(int argc, char* argv[]) {
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--version") == 0 || std::strcmp(argv[i], "-v") == 0) {
      std::printf("LinWinKey %s\n", APP_VERSION);
      return 0;
    }
  }

  QApplication app(argc, argv);
  QApplication::setApplicationName("LinWinKey");
  QApplication::setApplicationVersion(APP_VERSION);
  applyModernTheme(app, true);

  const QString assetsDir = resolveAssetsDir();
  QFontDatabase::addApplicationFont(assetsDir + "/JetBrainsMono-Regular.ttf");
  app.setWindowIcon(QIcon(assetsDir + "/linwinkey-128.png"));

  WinKeyerWindow win;
  RpcServer rpc;
  QObject::connect(&rpc, &RpcServer::sendTextRequested, &win, &WinKeyerWindow::send);
  QObject::connect(&rpc, &RpcServer::setSpeedRequested, &win, &WinKeyerWindow::setSpeed);
  QObject::connect(&rpc, &RpcServer::sendBlendedRequested, &win, &WinKeyerWindow::sendBlended);
  QObject::connect(&rpc, &RpcServer::tuneOnRequested, &win, &WinKeyerWindow::tuneOn);
  QObject::connect(&rpc, &RpcServer::tuneOffRequested, &win, &WinKeyerWindow::tuneOff);
  QObject::connect(&rpc, &RpcServer::clearBufferRequested, &win, &WinKeyerWindow::clearBuffer);

  auto startRpc = [&](quint16 port, bool listenAll) {
    if (!rpc.start(port, listenAll)) {
      const QString msg = QString("XML-RPC port %1 is unavailable (%2). Another instance of LinWinKey or another keyer daemon may already be running.")
                              .arg(port)
                              .arg(rpc.errorString());
      qWarning("%s", qPrintable(msg));
      win.appendNotice(msg);
      QMessageBox::warning(&win, QString("LinWinKey — Port %1 in use").arg(port), msg);
    }
  };
  startRpc(win.rpcPort(), win.rpcListenAll());
  QObject::connect(&win, &WinKeyerWindow::rpcConfigChanged, &rpc, startRpc);

  std::signal(SIGINT, handleSignal);
  std::signal(SIGTERM, handleSignal);
  QTimer sigTimer;
  QObject::connect(&sigTimer, &QTimer::timeout, &app, [&]() {
    if (gQuitRequested) {
      win.shutdown();
      rpc.stop();
      app.quit();
    }
  });
  sigTimer.start(100);

  QObject::connect(&app, &QCoreApplication::aboutToQuit, [&]() {
    win.shutdown();
    rpc.stop();
  });

  win.show();
  return app.exec();
}
