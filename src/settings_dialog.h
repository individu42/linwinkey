// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#pragma once

#include <QDialog>
#include <QJsonObject>

namespace Ui {
class Dialog;
}

class SettingsDialog : public QDialog {
  Q_OBJECT
 public:
  explicit SettingsDialog(QJsonObject& prefs, QWidget* parent = nullptr);
  ~SettingsDialog() override;

  void saveChanges();

 private:
  void setupFromPrefs();

  QJsonObject& prefs_;
  Ui::Dialog* ui_ = nullptr;
};
