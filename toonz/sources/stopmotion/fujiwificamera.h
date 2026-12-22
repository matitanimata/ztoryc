#pragma once

#ifndef FUJIWIFICAMERA_H
#define FUJIWIFICAMERA_H

#include <QByteArray>
#include <QMutex>
#include <QString>
#include <QThread>

#include <atomic>

//=============================================================================
// FujiWifiCamera
//
// Remote shooting over Wi-Fi with a Fujifilm camera (tried on an X-E2,
// firmware 4.01). The camera is the access point and always answers at
// 192.168.0.1. libgphoto2 cannot drive it (it repeats the greeting and does
// not wait for the camera before changing mode), so the protocol is spoken
// here. The start-up sequence follows libfuji (MIT, Daniel Cook,
// https://github.com/petabyt/libfuji); no code of it is used.
//
// All the network work happens in this thread, with blocking sockets.
// The interface only asks for a shot and picks up the latest live view frame.
//-----------------------------------------------------------------------------

class FujiWifiCamera final : public QThread {
  Q_OBJECT

public:
  explicit FujiWifiCamera(QObject *parent = nullptr);
  ~FujiWifiCamera();

  // True if this computer has an address on the camera's subnet.
  // Nothing is sent on the network.
  static bool mayBeReachable();
  static QString cameraName() { return QStringLiteral("Fuji X (Wi-Fi)"); }

  void connectCamera();
  void disconnectCamera();

  bool isReady() const { return m_ready; }
  // taking a shot or fetching the photos left on the card
  bool isBusy() const { return m_shootRequested || m_downloadCount > 0; }
  void shoot();

  // A shot brings only the camera's small preview: live view comes back much
  // sooner, and the photos are fetched together with downloadLast().
  void setPreviewOnly(bool on) { m_previewOnly = on; }

  // Fetches the photos taken since the card held baseCount of them, if they are
  // exactly count: otherwise which is which cannot be told.
  void downloadLast(int count, int baseCount);

  // JPEG of the latest live view frame; empty if there is no new one.
  QByteArray takeFrame();

signals:
  void statusChanged(QString status);
  // cardCount is the number of photos on the card before the shot
  void photoReady(QByteArray jpeg, bool preview, int cardCount);
  // the originals arrive from the oldest to the newest
  void originalReady(QByteArray jpeg);
  void downloadFinished(QString error);
  void failed(QString message);

protected:
  void run() override;

private:
  class Session;

  std::atomic<bool> m_quit{false};
  std::atomic<bool> m_ready{false};
  std::atomic<bool> m_shootRequested{false};
  std::atomic<bool> m_previewOnly{false};
  std::atomic<int> m_downloadCount{0};
  std::atomic<int> m_downloadBase{0};

  QMutex m_frameMutex;
  QByteArray m_frame;
};

#endif  // FUJIWIFICAMERA_H
