// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#pragma once

#include <QApplication>
#include <QPalette>

inline void applyModernTheme(QApplication& app, bool dark) {
  app.setStyle("Fusion");

  QPalette pal;
  if (dark) {
    // Adwaita / GTTY Dark
    pal.setColor(QPalette::Window, QColor("#242424"));
    pal.setColor(QPalette::WindowText, QColor("#ffffff"));
    pal.setColor(QPalette::Base, QColor("#1e1e1e"));
    pal.setColor(QPalette::AlternateBase, QColor("#2a2a2a"));
    pal.setColor(QPalette::Text, QColor("#ffffff"));
    pal.setColor(QPalette::Button, QColor("#363636"));
    pal.setColor(QPalette::ButtonText, QColor("#ffffff"));
    pal.setColor(QPalette::Highlight, QColor("#3584e4"));
    pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    pal.setColor(QPalette::PlaceholderText, QColor("#8e8e93"));
    app.setPalette(pal);

    app.setStyleSheet(R"(
      QMainWindow, QDialog { background-color: #242424; }
      QLabel { color: #b5b5b5; font-size: 12px; }
      QGroupBox {
        border: 1px solid #3c3c3c; border-radius: 8px;
        margin-top: 10px; padding: 10px 8px 8px 8px;
        color: #ffffff; font-weight: 600;
      }
      QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; }
      QLineEdit, QPlainTextEdit, QSpinBox, QComboBox {
        background-color: #1e1e1e; color: #ffffff;
        border: 1px solid #3c3c3c; border-radius: 6px;
        padding: 4px 8px; selection-background-color: #3584e4;
      }
      QPlainTextEdit#inputbox {
        background-color: rgba(255, 204, 0, 0.10);
      }
      QLineEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QComboBox:focus {
        border: 1px solid #3584e4;
      }
      QPushButton {
        background-color: #363636; color: #ffffff;
        border: 1px solid #454545; border-radius: 6px;
        padding: 5px 10px; font-weight: 500;
      }
      QPushButton:hover { background-color: #424242; border-color: #555555; }
      QPushButton:pressed { background-color: #2d2d2d; }
      QPushButton#tune_button:checked {
        background-color: #e0a000; border-color: #c88e00;
        color: #000000; font-weight: 700;
      }
      QPushButton#settings_gear { padding: 2px; font-size: 15px; }
      QPushButton#theme_button { padding: 3px 8px; font-size: 12px; }
      QPushButton#refresh_devices_button, QPushButton#about_button { padding: 2px; font-size: 13px; }
      QLabel#status_badge {
        background-color: #2e2e2e; color: #9aa4b2;
        border: 1px solid #3c3c3c; border-radius: 5px;
        padding: 2px 8px; font-weight: 700; font-size: 11px;
      }
      QLabel#status_badge[tx="true"] {
        background-color: #c01c28; border-color: #e01b24; color: #ffffff;
      }
      QCheckBox { color: #ffffff; spacing: 6px; }
    )");
  } else {
    // Adwaita / GTTY Light
    pal.setColor(QPalette::Window, QColor("#fafafa"));
    pal.setColor(QPalette::WindowText, QColor("#2e3436"));
    pal.setColor(QPalette::Base, QColor("#ffffff"));
    pal.setColor(QPalette::AlternateBase, QColor("#f2f2f2"));
    pal.setColor(QPalette::Text, QColor("#2e3436"));
    pal.setColor(QPalette::Button, QColor("#ebebeb"));
    pal.setColor(QPalette::ButtonText, QColor("#2e3436"));
    pal.setColor(QPalette::Highlight, QColor("#1c71d8"));
    pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    pal.setColor(QPalette::PlaceholderText, QColor("#77767b"));
    app.setPalette(pal);

    app.setStyleSheet(R"(
      QMainWindow, QDialog { background-color: #fafafa; }
      QLabel { color: #5e5c64; font-size: 12px; }
      QGroupBox {
        border: 1px solid #dcdcdc; border-radius: 8px;
        margin-top: 10px; padding: 10px 8px 8px 8px;
        color: #2e3436; font-weight: 600;
      }
      QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; }
      QLineEdit, QPlainTextEdit, QSpinBox, QComboBox {
        background-color: #ffffff; color: #2e3436;
        border: 1px solid #d0d0d0; border-radius: 6px;
        padding: 4px 8px; selection-background-color: #1c71d8;
      }
      QPlainTextEdit#inputbox {
        background-color: rgba(255, 204, 0, 0.10);
      }
      QLineEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QComboBox:focus {
        border: 1px solid #1c71d8;
      }
      QPushButton {
        background-color: #ebebeb; color: #2e3436;
        border: 1px solid #d0d0d0; border-radius: 6px;
        padding: 5px 10px; font-weight: 500;
      }
      QPushButton:hover { background-color: #e0e0e0; border-color: #bdbdbd; }
      QPushButton:pressed { background-color: #d5d5d5; }
      QPushButton#tune_button:checked {
        background-color: #e0a000; border-color: #c88e00;
        color: #000000; font-weight: 700;
      }
      QPushButton#settings_gear { padding: 2px; font-size: 15px; }
      QPushButton#theme_button { padding: 3px 8px; font-size: 12px; }
      QPushButton#refresh_devices_button, QPushButton#about_button { padding: 2px; font-size: 13px; }
      QLabel#status_badge {
        background-color: #e6e6e6; color: #5e5c64;
        border: 1px solid #d0d0d0; border-radius: 5px;
        padding: 2px 8px; font-weight: 700; font-size: 11px;
      }
      QLabel#status_badge[tx="true"] {
        background-color: #c01c28; border-color: #a51d2d; color: #ffffff;
      }
      QCheckBox { color: #2e3436; spacing: 6px; }
    )");
  }
}
