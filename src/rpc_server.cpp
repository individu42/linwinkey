// SPDX-License-Identifier: GPL-3.0-or-later
// Based on PyWinKeyerSerial: Copyright (C) 2021-2026 Michael Bridak (K6GTE)
// Copyright (C) 2026 Stephane Montpetit (VE2SG)
#include "rpc_server.h"

#include <QHostAddress>
#include <QTcpSocket>
#include <QXmlStreamReader>

namespace {
constexpr qsizetype kMaxRpcRequestBytes = 64 * 1024;
}

RpcServer::RpcServer(QObject* parent) : QObject(parent) {
  connect(&server_, &QTcpServer::newConnection, this, &RpcServer::onNewConnection);
}

bool RpcServer::start(quint16 port, bool listenAll) {
  stop();
  return server_.listen(listenAll ? QHostAddress::Any : QHostAddress::LocalHost, port);
}

void RpcServer::stop() {
  if (server_.isListening()) server_.close();
}

void RpcServer::onNewConnection() {
  while (QTcpSocket* sock = server_.nextPendingConnection()) {
    auto* buf = new QByteArray();
    connect(sock, &QTcpSocket::readyRead, this, [this, sock, buf]() {
      buf->append(sock->readAll());
      if (buf->size() > kMaxRpcRequestBytes) {
        sock->write("HTTP/1.1 413 Payload Too Large\r\nConnection: close\r\nContent-Length: 0\r\n\r\n");
        sock->flush();
        sock->disconnectFromHost();
        return;
      }
      const qsizetype hdrEnd = buf->indexOf("\r\n\r\n");
      if (hdrEnd < 0) return;

      const QByteArray hdr = buf->left(hdrEnd);
      qsizetype contentLen = 0;
      for (const QByteArray& line : hdr.split('\n')) {
        const QByteArray lower = line.trimmed().toLower();
        if (lower.startsWith("content-length:")) {
          contentLen = lower.mid(15).trimmed().toLongLong();
        }
      }
      if (contentLen < 0 || hdrEnd + 4 + contentLen > kMaxRpcRequestBytes) {
        sock->write("HTTP/1.1 413 Payload Too Large\r\nConnection: close\r\nContent-Length: 0\r\n\r\n");
        sock->flush();
        sock->disconnectFromHost();
        return;
      }
      const qsizetype totalNeed = hdrEnd + 4 + contentLen;
      if (buf->size() < totalNeed) return;

      const QByteArray body = buf->mid(hdrEnd + 4, contentLen);
      buf->remove(0, totalNeed);
      handleRequest(sock, body);
    });
    connect(sock, &QTcpSocket::disconnected, sock, [sock, buf]() {
      delete buf;
      sock->deleteLater();
    });
  }
}

void RpcServer::handleRequest(QTcpSocket* sock, const QByteArray& body) {
  QString methodName;
  QStringList stringArgs;
  int intArg = 0;
  bool hasIntArg = false;
  bool inValue = false;

  QXmlStreamReader xml(body);
  while (!xml.atEnd()) {
    xml.readNext();
    if (xml.isStartElement()) {
      const auto name = xml.name();
      if (name == u"methodName") {
        methodName = xml.readElementText().trimmed();
      } else if (name == u"string") {
        inValue = false;
        stringArgs << xml.readElementText();
      } else if (name == u"int" || name == u"i4") {
        inValue = false;
        bool ok = false;
        int v = xml.readElementText().trimmed().toInt(&ok);
        if (ok) {
          intArg = v;
          hasIntArg = true;
        }
      } else if (name == u"value") {
        inValue = true;
      }
    } else if (xml.isEndElement()) {
      if (xml.name() == u"value") inValue = false;
    } else if (xml.isCharacters() && inValue && !xml.isWhitespace()) {
      stringArgs << xml.text().toString();
      inValue = false;
    }
  }

  QByteArray resp;
  if (methodName == "k1elsendstring") {
    emit sendTextRequested(stringArgs.value(0));
    resp = buildXmlReply("<param><value><nil/></value></param>");
  } else if (methodName == "setspeed") {
    const int wpm = hasIntArg ? intArg : stringArgs.value(0).toInt();
    emit setSpeedRequested(wpm);
    resp = buildXmlReply("<param><value><nil/></value></param>");
  } else if (methodName == "sendblended") {
    emit sendBlendedRequested(stringArgs.value(0));
    resp = buildXmlReply("<param><value><nil/></value></param>");
  } else if (methodName == "tuneon") {
    emit tuneOnRequested();
    resp = buildXmlReply("<param><value><nil/></value></param>");
  } else if (methodName == "tuneoff") {
    emit tuneOffRequested();
    resp = buildXmlReply("<param><value><nil/></value></param>");
  } else if (methodName == "clearbuffer") {
    emit clearBufferRequested();
    resp = buildXmlReply("<param><value><nil/></value></param>");
  } else if (methodName == "system.listMethods") {
    resp = buildXmlReply(
        "<param><value><array><data>"
        "<value><string>k1elsendstring</string></value>"
        "<value><string>setspeed</string></value>"
        "<value><string>sendblended</string></value>"
        "<value><string>tuneon</string></value>"
        "<value><string>tuneoff</string></value>"
        "<value><string>clearbuffer</string></value>"
        "</data></array></value></param>");
  } else {
    resp = buildFaultReply(-32601, "Method not found: " + methodName);
  }

  sock->write(resp);
  sock->flush();
  sock->disconnectFromHost();
}

QByteArray RpcServer::buildXmlReply(const QString& paramsXml) {
  const QByteArray xml =
      "<?xml version=\"1.0\"?>\n"
      "<methodResponse><params>" +
      paramsXml.toUtf8() + "</params></methodResponse>\n";
  return "HTTP/1.1 200 OK\r\n"
         "Content-Type: text/xml\r\n"
         "Connection: close\r\n"
         "Content-Length: " +
         QByteArray::number(xml.size()) + "\r\n\r\n" + xml;
}

QByteArray RpcServer::buildFaultReply(int code, const QString& msg) {
  const QByteArray xml =
      "<?xml version=\"1.0\"?>\n"
      "<methodResponse><fault><value><struct>"
      "<member><name>faultCode</name><value><int>" +
      QByteArray::number(code) +
      "</int></value></member>"
      "<member><name>faultString</name><value><string>" +
      msg.toHtmlEscaped().toUtf8() +
      "</string></value></member>"
      "</struct></value></fault></methodResponse>\n";
  return "HTTP/1.1 200 OK\r\n"
         "Content-Type: text/xml\r\n"
         "Connection: close\r\n"
         "Content-Length: " +
         QByteArray::number(xml.size()) + "\r\n\r\n" + xml;
}
