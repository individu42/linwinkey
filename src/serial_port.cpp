// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#include "serial_port.h"

#include <QDir>
#include <QFileInfo>

#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <thread>
#include <unistd.h>

SerialPort::~SerialPort() { close(); }

bool SerialPort::open(const QString& device, QString* err) {
  close();
  const QByteArray path = device.toLocal8Bit();
  int fd = ::open(path.constData(), O_RDWR | O_NOCTTY | O_NONBLOCK);
  if (fd < 0) {
    if (err) *err = QString::fromLocal8Bit(std::strerror(errno));
    return false;
  }

  termios tio{};
  if (::tcgetattr(fd, &tio) != 0) {
    if (err) *err = QString::fromLocal8Bit(std::strerror(errno));
    ::close(fd);
    return false;
  }

  ::cfmakeraw(&tio);
  tio.c_cflag &= ~static_cast<tcflag_t>(CSIZE | PARENB | CRTSCTS);
  tio.c_cflag |= CS8 | CSTOPB | CLOCAL | CREAD;  // 1200 8N2
  tio.c_iflag &= ~static_cast<tcflag_t>(IXON | IXOFF | IXANY);
  tio.c_cc[VMIN] = 0;
  tio.c_cc[VTIME] = 0;

  if (::cfsetispeed(&tio, B1200) != 0 || ::cfsetospeed(&tio, B1200) != 0 ||
      ::tcsetattr(fd, TCSANOW, &tio) != 0) {
    if (err) *err = QString::fromLocal8Bit(std::strerror(errno));
    ::close(fd);
    return false;
  }

  int dtr = TIOCM_DTR;
  int rts = TIOCM_RTS;
  ::ioctl(fd, TIOCMBIS, &dtr);
  ::ioctl(fd, TIOCMBIC, &rts);
  ::ioctl(fd, TIOCEXCL);  // exclusive access so a second instance cannot grab the same port

  fd_ = fd;
  return true;
}

void SerialPort::close() {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

bool SerialPort::writeBytes(const QByteArray& data, QString* err) {
  if (fd_ < 0) {
    if (err) *err = "port not open";
    return false;
  }
  const char* p = data.constData();
  qsizetype off = 0;
  auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(50);
  while (off < data.size()) {
    ssize_t n = ::write(fd_, p + off, static_cast<size_t>(data.size() - off));
    if (n > 0) {
      off += n;
      continue;
    }
    if (n < 0 && errno == EINTR) continue;
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK) &&
        std::chrono::steady_clock::now() < deadline) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      continue;
    }
    if (err) *err = QString::fromLocal8Bit(std::strerror(errno));
    return false;
  }
  return true;
}

int SerialPort::bytesWaiting() const {
  if (fd_ < 0) return -1;
  pollfd p{fd_, 0, 0};
  if (::poll(&p, 1, 0) > 0 && (p.revents & (POLLERR | POLLHUP | POLLNVAL))) {
    return -1;
  }
  int bytes = 0;
  if (::ioctl(fd_, FIONREAD, &bytes) != 0) return -1;
  return bytes;
}

QByteArray SerialPort::readAvailable(int maxBytes) {
  QByteArray out;
  if (fd_ < 0 || maxBytes <= 0) return out;
  out.resize(maxBytes);
  ssize_t n = ::read(fd_, out.data(), static_cast<size_t>(maxBytes));
  if (n <= 0) return {};
  out.resize(static_cast<qsizetype>(n));
  return out;
}

QStringList SerialPort::listDevices() {
  QStringList list;
  QDir byId("/dev/serial/by-id");
  if (byId.exists()) {
    const auto entries = byId.entryInfoList(QDir::Files | QDir::System, QDir::Name);
    for (const QFileInfo& fi : entries) {
      list << fi.canonicalFilePath();
    }
  }
  QDir dev("/dev");
  const auto ttys = dev.entryInfoList({"ttyUSB*", "ttyACM*"}, QDir::System, QDir::Name);
  for (const QFileInfo& fi : ttys) {
    if (!list.contains(fi.absoluteFilePath())) {
      list << fi.absoluteFilePath();
    }
  }
  list.removeDuplicates();
  return list;
}
