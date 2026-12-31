// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#include "settings_dialog.h"
#include "ui_settings.h"

#include <algorithm>

SettingsDialog::SettingsDialog(QJsonObject& prefs, QWidget* parent)
    : QDialog(parent), prefs_(prefs), ui_(new Ui::Dialog) {
  ui_->setupUi(this);
  setupFromPrefs();
}

SettingsDialog::~SettingsDialog() { delete ui_; }

void SettingsDialog::setupFromPrefs() {
  QString reg = prefs_.value("mode_register").toString("11001110");
  if (reg.size() < 8) reg = "11001110";

  ui_->disable_paddle_watchdog->setChecked(reg[0] == '1');
  ui_->paddle_echo_back->setChecked(reg[1] == '1');

  const QString keyModeBits = reg.mid(2, 2);
  if (keyModeBits == "00") ui_->key_mode->setCurrentText("Iambic B");
  else if (keyModeBits == "01") ui_->key_mode->setCurrentText("Iambic A");
  else if (keyModeBits == "10") ui_->key_mode->setCurrentText("Ultimatic");
  else if (keyModeBits == "11") ui_->key_mode->setCurrentText("Bug Mode");

  ui_->paddle_swap->setChecked(reg[4] == '1');
  ui_->serial_echo_back->setChecked(reg[5] == '1');
  ui_->auto_space->setChecked(reg[6] == '1');
  ui_->ct_spacing->setChecked(reg[7] == '1');

  ui_->weight->setValue(prefs_.value("weight").toInt(50));
  ui_->ptt_lead->setValue(prefs_.value("ptt_lead").toInt(0));
  ui_->ptt_tail->setValue(prefs_.value("ptt_tail").toInt(0));
  ui_->farnsworth_wpm->setValue(prefs_.value("farnsworth_wpm").toInt(0));
  ui_->sidetone_freq->setValue(prefs_.value("sidetone_freq").toInt(6));
  const bool isLight = prefs_.value("theme").toString("dark") == "light";
  ui_->theme_combo->setCurrentText(isLight ? "Light" : "Dark");
  ui_->msg_count->setValue(std::clamp(prefs_.value("msg_count").toInt(6), 0, 10));
  ui_->rpc_port->setValue(std::clamp(prefs_.value("rpc_port").toInt(8000), 1, 65535));
  ui_->rpc_listen_all->setChecked(prefs_.value("rpc_listen_all").toBool(false));
}

void SettingsDialog::saveChanges() {
  QString reg = "00000000";
  if (ui_->disable_paddle_watchdog->isChecked()) reg[0] = '1';
  if (ui_->paddle_echo_back->isChecked()) reg[1] = '1';

  const QString km = ui_->key_mode->currentText();
  QString kmBits = "00";
  if (km == "Iambic A") kmBits = "01";
  else if (km == "Ultimatic") kmBits = "10";
  else if (km == "Bug Mode") kmBits = "11";
  reg[2] = kmBits[0];
  reg[3] = kmBits[1];

  if (ui_->paddle_swap->isChecked()) reg[4] = '1';
  if (ui_->serial_echo_back->isChecked()) reg[5] = '1';
  if (ui_->auto_space->isChecked()) reg[6] = '1';
  if (ui_->ct_spacing->isChecked()) reg[7] = '1';

  prefs_["mode_register"] = reg;
  prefs_["weight"] = ui_->weight->value();
  prefs_["ptt_lead"] = ui_->ptt_lead->value();
  prefs_["ptt_tail"] = ui_->ptt_tail->value();
  const int farns = ui_->farnsworth_wpm->value();
  prefs_["farnsworth_wpm"] = (farns >= 1 && farns <= 9) ? 0 : farns;
  prefs_["sidetone_freq"] = ui_->sidetone_freq->value();
  prefs_["theme"] = (ui_->theme_combo->currentText() == "Light") ? "light" : "dark";
  prefs_["msg_count"] = std::clamp(ui_->msg_count->value(), 0, 10);
  prefs_["rpc_port"] = std::clamp(ui_->rpc_port->value(), 1, 65535);
  prefs_["rpc_listen_all"] = ui_->rpc_listen_all->isChecked();
}
