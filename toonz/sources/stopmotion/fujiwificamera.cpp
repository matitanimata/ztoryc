#include "fujiwificamera.h"

#include <QElapsedTimer>
#include <QHostAddress>
#include <QMutexLocker>
#include <QNetworkInterface>
#include <QNetworkProxy>
#include <QTcpSocket>
#include <QtEndian>

#include <algorithm>

#ifdef Q_OS_MACOS
#include <netinet/in.h>
#include <sys/socket.h>
#endif

namespace {

const char *const CameraAddress = "192.168.0.1";
const quint16 CommandPort       = 55740;
const quint16 EventPort         = 55741;
const quint16 VideoPort         = 55742;

// PTP operations
const quint16 OpenSession    = 0x1002;
const quint16 CloseSession   = 0x1003;
const quint16 GetObjectInfo  = 0x1008;
const quint16 Capture        = 0x100E;
const quint16 GetProperty    = 0x1015;
const quint16 SetProperty    = 0x1016;
const quint16 EndOpenCapture = 0x1018;
const quint16 GetPartial     = 0x101B;
const quint16 OpenCapture    = 0x101C;
const quint16 GetPreview     = 0x9022;
const quint16 Ok             = 0x2001;
const quint16 StepShutterSpeed = 0x902C;
const quint16 StepFNumber      = 0x902D;
const quint16 StepExposureBias = 0x902E;
const quint16 LockFocus        = 0x9026;
const quint16 UnlockFocus      = 0x9027;
const quint16 Capabilities     = 0x902B;

// event on the event socket: the preview of a shot is waiting to be fetched
const quint16 PreviewReady = 0xC001;

// camera properties
const quint16 Events        = 0xD212;
const quint16 ObjectCount   = 0xD222;
const quint16 FullSize      = 0xD227;
const quint16 CameraState   = 0xDF00;
const quint16 ClientState   = 0xDF01;
const quint16 ImageVersion  = 0xDF22;
const quint16 RemoteVersion = 0xDF24;
const quint16 ViewVersion   = 0xDF25;

const quint32 RemoteMode       = 5;
const quint32 GalleryMode      = 11;
const quint32 RemoteState      = 6;
const quint32 OurRemoteVersion = 0x2000C;
const quint32 OurViewVersion   = 5;

const int ChunkSize = 0x100000;
const int MaxPacket = 32 * 1024 * 1024;

struct Failure {
  QString message;
};

quint32 le32(const QByteArray &data, int offset) {
  if (data.size() < offset + 4) return 0;
  return qFromLittleEndian<quint32>(data.constData() + offset);
}

quint16 le16(const QByteArray &data, int offset) {
  if (data.size() < offset + 2) return 0;
  return qFromLittleEndian<quint16>(data.constData() + offset);
}

QByteArray pack(quint32 value, int size) {
  uchar bytes[4];
  qToLittleEndian<quint32>(value, bytes);
  return QByteArray(reinterpret_cast<const char *>(bytes), size);
}

// True if the camera's address belongs to the network of this entry. The camera
// gives out addresses such as 192.168.177.2 with a 255.255.0.0 mask.
bool onCameraNetwork(const QNetworkAddressEntry &entry) {
  return entry.ip().protocol() == QAbstractSocket::IPv4Protocol &&
         entry.prefixLength() > 0 &&
         QHostAddress(CameraAddress)
             .isInSubnet(entry.ip(), entry.prefixLength());
}

// Index of the Wi-Fi interface joined to the camera, 0 if none. A home network
// often uses the same addresses as the camera: without naming the interface the
// connection would leave through the cable and never reach it.
int wifiInterfaceIndex() {
  for (const QNetworkInterface &net : QNetworkInterface::allInterfaces()) {
    if (net.type() != QNetworkInterface::Wifi) continue;
    for (const QNetworkAddressEntry &entry : net.addressEntries())
      if (onCameraNetwork(entry)) return net.index();
  }
  return 0;
}

// PTP string: one byte of length, then UTF-16 with a final zero.
QString ptpString(const QByteArray &data, int offset, int *next) {
  *next = offset;
  if (offset >= data.size()) return QString();
  int length = static_cast<uchar>(data[offset]);
  *next      = offset + 1 + length * 2;
  QString text;
  for (int i = 0; i < length; i++) {
    ushort c = le16(data, offset + 1 + i * 2);
    if (c) text += QChar(c);
  }
  return text;
}

}  // namespace

//=============================================================================
// Session: one connection to the camera, living inside the thread.
//-----------------------------------------------------------------------------

class FujiWifiCamera::Session {
public:
  explicit Session(FujiWifiCamera *owner) : m_owner(owner) {
    // a system proxy must not get in the way of a camera on the local network
    for (QTcpSocket *socket : {&m_command, &m_event, &m_video})
      socket->setProxy(QNetworkProxy::NoProxy);
  }

  void open();
  void close();
  void readFrame();
  void pollEvents() { events(); }
  void apply(Change what, quint32 value);
  QByteArray shoot(bool previewOnly, int *cardCount);
  QString downloadLast(int count, int baseCount);

private:
  FujiWifiCamera *m_owner;
  QTcpSocket m_command, m_event, m_video;
  quint32 m_transaction = 0;
  quint32 m_openCapture = 0;  // transaction of the running live view
  int m_cardCount       = 0;  // photos on the card, as last reported
  bool m_closing        = false;

  void pause(int ms) { QThread::msleep(ms); }
  void checkQuit() {
    if (m_owner->m_quit && !m_closing) throw Failure{QString()};
  }

  bool connectTo(QTcpSocket &socket, quint16 port);
  void send(const QByteArray &body);
  QByteArray read(QTcpSocket &socket, int count, int timeout);
  QByteArray packet(QTcpSocket &socket, int timeout);
  quint16 command(quint16 code, const QList<quint32> &params = {},
                  const QByteArray &data = QByteArray(),
                  QByteArray *received = nullptr, int timeout = 10000);
  bool get(quint16 property, quint32 *value);
  void set(quint16 property, quint32 value, int size, int timeout = 10000);
  QMap<quint16, quint32> events();
  QList<quint16> drainEvents(int wait);

  bool hello();
  void startRemote();
  void startLiveView();
  void stopLiveView();
  quint32 openGallery();
  quint32 newestPhoto(quint32 count);
  QByteArray download(quint32 handle);
  void leaveGallery();
  void readChoices();
  void lockFocus(quint32 point);
};

//-----------------------------------------------------------------------------

bool FujiWifiCamera::Session::connectTo(QTcpSocket &socket, quint16 port) {
  socket.abort();
#ifdef Q_OS_MACOS
  int index = wifiInterfaceIndex();
  if (index && socket.bind(QHostAddress(QHostAddress::AnyIPv4)))
    setsockopt(static_cast<int>(socket.socketDescriptor()), IPPROTO_IP,
               IP_BOUND_IF, &index, sizeof(index));
#endif
  socket.connectToHost(QHostAddress(CameraAddress), port);
  return socket.waitForConnected(3000);
}

void FujiWifiCamera::Session::send(const QByteArray &body) {
  QByteArray message = pack(body.size() + 4, 4) + body;
  m_command.write(message);
  if (!m_command.waitForBytesWritten(5000) && m_command.bytesToWrite())
    throw Failure{tr("The camera does not accept commands.")};
}

QByteArray FujiWifiCamera::Session::read(QTcpSocket &socket, int count,
                                         int timeout) {
  QElapsedTimer clock;
  clock.start();
  while (socket.bytesAvailable() < count) {
    checkQuit();
    if (!socket.waitForReadyRead(100)) {
      if (socket.state() != QAbstractSocket::ConnectedState)
        throw Failure{tr("The camera closed the connection.")};
      if (clock.elapsed() > timeout)
        throw Failure{tr("The camera stopped answering.")};
    }
  }
  return socket.read(count);
}

QByteArray FujiWifiCamera::Session::packet(QTcpSocket &socket, int timeout) {
  int size = static_cast<int>(le32(read(socket, 4, timeout), 0));
  if (size < 4 || size > MaxPacket)
    throw Failure{tr("Unreadable answer from the camera.")};
  return read(socket, size - 4, timeout);
}

quint16 FujiWifiCamera::Session::command(quint16 code,
                                         const QList<quint32> &params,
                                         const QByteArray &data,
                                         QByteArray *received, int timeout) {
  m_transaction++;
  QByteArray body = pack(1, 2) + pack(code, 2) + pack(m_transaction, 4);
  for (quint32 param : params) body += pack(param, 4);
  send(body);
  if (!data.isEmpty())
    send(pack(2, 2) + pack(code, 2) + pack(m_transaction, 4) + data);

  if (received) received->clear();
  while (true) {
    QByteArray reply = packet(m_command, timeout);
    quint16 kind     = le16(reply, 0);
    if (kind == 2) {  // data, the result follows
      if (received) *received = reply.mid(8);
      continue;
    }
    return le16(reply, 2);
  }
}

bool FujiWifiCamera::Session::get(quint16 property, quint32 *value) {
  QByteArray data;
  if (command(GetProperty, {property}, QByteArray(), &data) != Ok ||
      data.size() < 2)
    return false;
  if (value) *value = data.size() >= 4 ? le32(data, 0) : le16(data, 0);
  return true;
}

void FujiWifiCamera::Session::set(quint16 property, quint32 value, int size,
                                  int timeout) {
  command(SetProperty, {property}, pack(value, size), nullptr, timeout);
}

QMap<quint16, quint32> FujiWifiCamera::Session::events() {
  QByteArray data;
  QMap<quint16, quint32> found;
  if (command(GetProperty, {Events}, QByteArray(), &data) != Ok) return found;
  int count = le16(data, 0);
  for (int i = 0; i < count && data.size() >= 8 + i * 6; i++)
    found.insert(le16(data, 2 + i * 6), le32(data, 4 + i * 6));
  if (found.contains(ObjectCount))
    m_cardCount = static_cast<int>(found.value(ObjectCount));

  bool changed = false;
  {
    QMutexLocker lock(&m_owner->m_settingsMutex);
    Settings &s = m_owner->m_settings;
    auto take   = [&](quint16 property, quint32 &field) {
      if (!found.contains(property) || found.value(property) == field) return;
      field   = found.value(property);
      changed = true;
    };
    take(0xD240, s.shutter);
    take(0x5007, s.aperture);
    take(0xD02A, s.iso);
    take(0xD001, s.filmSimulation);
    take(0x5005, s.whiteBalance);
    take(0xD17C, s.focusPoint);
    take(0xD209, s.focusState);
    if (found.contains(0x5010)) {
      int exposure = static_cast<qint16>(found.value(0x5010));
      changed      = changed || !s.hasExposure || exposure != s.exposure;
      s.exposure    = exposure;
      s.hasExposure = true;
    }
  }
  if (changed) emit m_owner->settingsChanged();
  return found;
}

// Reads what the camera sent on the event socket, returns the event codes.
QList<quint16> FujiWifiCamera::Session::drainEvents(int wait) {
  QList<quint16> codes;
  while (m_event.bytesAvailable() || m_event.waitForReadyRead(wait)) {
    QByteArray data = m_event.readAll();
    // two events may arrive together
    for (int at = 0; at + 8 <= data.size();) {
      codes << le16(data, at + 6);
      at += std::max(static_cast<int>(le32(data, at)), 8);
    }
    wait = 0;
  }
  return codes;
}

//-----------------------------------------------------------------------------

bool FujiWifiCamera::Session::hello() {
  // the identifier libfuji uses, always the same so that the camera recognises
  // this program
  QByteArray body = pack(1, 4) + pack(0x8F53E4F2, 4) + pack(0x5D48A5AD, 4) +
                    pack(0x0B7FB287, 4) + pack(0xD0DED5D3, 4) + pack(0, 4);
  for (QChar c : QStringLiteral("Ztoryc")) body += pack(c.unicode(), 2);
  body = body.leftJustified(78, '\0');

  // while the camera shows its "launch the application" screen it may refuse
  // the first greetings
  for (int attempt = 0; attempt < 5; attempt++) {
    checkQuit();
    if (connectTo(m_command, CommandPort)) {
      try {
        send(body);
        if (le16(packet(m_command, 5000), 0) == 2) return true;
      } catch (const Failure &) {
        checkQuit();
      }
    }
    pause(1000);
  }
  return false;
}

void FujiWifiCamera::Session::startRemote() {
  pause(50);  // a pause is needed before opening the session
  m_transaction = 0;
  command(OpenSession, {1});

  emit m_owner->statusChanged(
      tr("Waiting for the camera (press OK on it if asked)..."));
  quint32 state = 0;
  QElapsedTimer clock;
  clock.start();
  while (!state && clock.elapsed() < 60000) {
    state = events().value(CameraState, 0);
    pause(100);
  }
  if (!state) throw Failure{tr("The camera did not become ready.")};

  get(ViewVersion, nullptr);
  quint32 version   = 0;
  bool knowsVersion = get(RemoteVersion, &version);
  set(ClientState, RemoteMode, 2, 60000);
  events();
  if (knowsVersion)
    set(RemoteVersion, OurRemoteVersion, 4);
  else if (get(ImageVersion, &version))
    set(ImageVersion, version, 4);
  startLiveView();
  readChoices();
}

// The values the camera accepts for what can be chosen from a list. Each record
// is: size, property, type, writable, default, current, form, count, values.
void FujiWifiCamera::Session::readChoices() {
  QByteArray data;
  if (command(Capabilities, {}, QByteArray(), &data, 20000) != Ok) return;
  QMap<quint16, QList<quint32>> found;
  for (int at = 4; at + 4 <= data.size();) {
    int size = static_cast<int>(le32(data, at));
    if (size < 9 || size > data.size() - at) break;
    QByteArray item = data.mid(at + 4, size - 4);
    at += size;
    int type  = le16(item, 2);
    int width = type == 1 || type == 2 ? 1 : type <= 4 ? 2 : 4;
    int form  = 5 + 2 * width;
    if (type < 1 || type > 6 || form >= item.size() ||
        static_cast<uchar>(item[form]) != 2)
      continue;
    int count = le16(item, form + 1);
    for (int i = 0; i < count; i++) {
      int offset = form + 3 + i * width;
      if (offset + width > item.size()) break;
      found[le16(item, 0)] << (width == 4   ? le32(item, offset)
                               : width == 2 ? le16(item, offset)
                                            : static_cast<uchar>(item[offset]));
    }
  }
  {
    QMutexLocker lock(&m_owner->m_settingsMutex);
    m_owner->m_settings.isoValues          = found.value(0xD02A);
    m_owner->m_settings.filmValues         = found.value(0xD001);
    m_owner->m_settings.whiteBalanceValues = found.value(0x5005);
  }
  emit m_owner->settingsChanged();
}

void FujiWifiCamera::Session::apply(Change what, quint32 value) {
  // while a focus is held, as during a half press, the camera takes no new
  // settings: let it go first
  if (what != Focus && m_owner->settings().focusState) {
    command(UnlockFocus);
    events();
  }
  switch (what) {
  case StepShutter:
    command(StepShutterSpeed, {value});
    break;
  case StepAperture:
    command(StepFNumber, {value});
    break;
  case StepExposure:
    command(StepExposureBias, {value});
    break;
  case Iso:
    set(0xD02A, value, 4);
    break;
  case FilmSimulation:
    set(0xD001, value, 2);
    break;
  case WhiteBalance:
    set(0x5005, value, 2);
    break;
  case Focus: {
    Settings now  = m_owner->settings();
    quint32 point = now.pickedPoint ? now.pickedPoint : now.focusPoint;
    // a focus already held has to be let go first
    command(UnlockFocus);
    events();
    lockFocus(point);
    break;
  }
  }
  drainEvents(0);
  events();
}

// State 1 means the focus is held. It is reported at once, and turns into 2
// within about half a second if the camera could not focus (seen by listening
// to Fuji's own app).
void FujiWifiCamera::Session::lockFocus(quint32 point) {
  if (!point) return;
  {
    QMutexLocker lock(&m_owner->m_settingsMutex);
    m_owner->m_settings.focusFailed  = false;
    m_owner->m_settings.focusPending = true;
    m_owner->m_settings.focusPoint   = point;
    m_owner->m_settings.pickedPoint = 0;
  }
  emit m_owner->settingsChanged();
  bool accepted = command(LockFocus, {point}) == Ok;
  events();
  QElapsedTimer clock;
  clock.start();
  // only time says that it did not fail
  while (accepted && m_owner->settings().focusState != 2 &&
         clock.elapsed() < 1500) {
    checkQuit();
    pause(100);
    events();
  }
  {
    QMutexLocker lock(&m_owner->m_settingsMutex);
    m_owner->m_settings.focusPending = false;
    m_owner->m_settings.focusFailed  = !accepted;
  }
  emit m_owner->settingsChanged();
}

void FujiWifiCamera::Session::startLiveView() {
  quint32 transaction = m_transaction + 1;
  if (command(OpenCapture, {0, 0}, QByteArray(), nullptr, 20000) != Ok)
    throw Failure{tr("The camera refused to start live view.")};
  m_openCapture = transaction;
  events();
}

void FujiWifiCamera::Session::stopLiveView() {
  if (!m_openCapture) return;
  events();
  command(EndOpenCapture, {m_openCapture});
  m_openCapture = 0;
}

void FujiWifiCamera::Session::open() {
  // now and then the camera ignores one of the start-up commands: a new
  // connection gets through
  for (int attempt = 1;; attempt++) {
    emit m_owner->statusChanged(tr("Connecting to the camera..."));
    try {
      if (!hello())
        throw Failure{
            tr("No answer. Turn on the wireless function of the camera, join "
               "its Wi-Fi network and unplug other networks that use the "
               "same addresses.")};
      startRemote();
      break;
    } catch (const Failure &) {
      checkQuit();
      m_command.abort();
      if (attempt == 3) throw;
      pause(2000);
    }
  }
  if (!connectTo(m_event, EventPort) || !connectTo(m_video, VideoPort))
    throw Failure{tr("Unable to open the live view channel.")};
}

void FujiWifiCamera::Session::close() {
  m_closing = true;
  try {
    if (m_command.state() == QAbstractSocket::ConnectedState) {
      if (m_openCapture)
        command(EndOpenCapture, {m_openCapture}, QByteArray(), nullptr, 2000);
      command(CloseSession, {}, QByteArray(), nullptr, 2000);
    }
  } catch (const Failure &) {
  }
  m_command.abort();
  m_event.abort();
  m_video.abort();
}

void FujiWifiCamera::Session::readFrame() {
  QByteArray frame = packet(m_video, 10000);
  int jpeg         = frame.indexOf("\xff\xd8");
  if (jpeg < 0) return;
  QMutexLocker lock(&m_owner->m_frameMutex);
  m_owner->m_frame = frame.mid(jpeg);
}

//-----------------------------------------------------------------------------

quint32 FujiWifiCamera::Session::openGallery() {
  stopLiveView();
  set(CameraState, RemoteState, 2);
  events();
  events();
  set(ClientState, GalleryMode, 2, 60000);
  events();
  get(ViewVersion, nullptr);
  set(ViewVersion, OurViewVersion, 4);
  events();
  return m_cardCount;
}

// The number of a photo does not say whether it is the last one (on the X-E2
// the newest is number 1): the dates at both ends of the list are compared.
quint32 FujiWifiCamera::Session::newestPhoto(quint32 count) {
  set(FullSize, 1, 2);
  QList<quint32> handles = {1, 2, 3};
  if (count > 3) handles << count - 2 << count - 1 << count;

  QString newestDate;
  quint32 newest = 0;
  for (quint32 handle : handles) {
    if (handle > count) continue;
    QByteArray info;
    if (command(GetObjectInfo, {handle}, QByteArray(), &info, 30000) != Ok)
      continue;
    int next;
    QString name = ptpString(info, 52, &next);
    QString date = ptpString(info, next, &next);
    // with RAW+JPEG only the JPEG can be read here
    if (!name.endsWith(".JPG", Qt::CaseInsensitive)) continue;
    if (date > newestDate) {
      newestDate = date;
      newest     = handle;
    }
  }
  set(FullSize, 0, 2);
  return newest;
}

QByteArray FujiWifiCamera::Session::download(quint32 handle) {
  set(FullSize, 1, 2);
  QByteArray info, photo;
  if (command(GetObjectInfo, {handle}, QByteArray(), &info, 30000) == Ok) {
    int size = static_cast<int>(le32(info, 8));
    if (size > 0 && size < 4 * MaxPacket) {
      photo.reserve(size);
      while (photo.size() < size) {
        QByteArray piece;
        quint32 wanted = std::min(ChunkSize, int(size - photo.size()));
        if (command(GetPartial,
                    {handle, static_cast<quint32>(photo.size()), wanted},
                    QByteArray(), &piece, 60000) != Ok ||
            piece.isEmpty())
          break;
        photo += piece;
      }
      if (photo.size() < size) photo.clear();
    }
  }
  set(FullSize, 0, 2);
  return photo;
}

QByteArray FujiWifiCamera::Session::shoot(bool previewOnly, int *cardCount) {
  emit m_owner->statusChanged(tr("Shooting..."));
  drainEvents(0);
  events();
  *cardCount = m_cardCount;
  if (command(Capture, {0, 0}, QByteArray(), nullptr, 20000) != Ok)
    throw Failure{tr("The camera refused to shoot.")};

  QElapsedTimer clock;
  clock.start();
  bool ready = false;
  while (!ready && clock.elapsed() < 10000) {
    checkQuit();
    ready = drainEvents(250).contains(PreviewReady);
  }
  // without it no picture was taken (focus, full card): an older photo must
  // not be imported in its place
  if (!ready) throw Failure{tr("The camera did not take the picture.")};
  // the camera waits until the preview of the shot has been fetched
  QByteArray preview;
  command(GetPreview, {}, QByteArray(), &preview, 20000);
  if (previewOnly) {
    drainEvents(200);
    events();
    // the X-E2 does not report the new number of photos on the card here
    if (m_cardCount == *cardCount) ++m_cardCount;
    return preview;
  }
  drainEvents(1000);

  emit m_owner->statusChanged(tr("Downloading the photo..."));
  quint32 count  = openGallery();
  quint32 handle = count ? newestPhoto(count) : 0;
  QByteArray photo = handle ? download(handle) : QByteArray();
  leaveGallery();
  return photo;
}

// Back from the photos on the card to live view.
void FujiWifiCamera::Session::leaveGallery() {
  set(CameraState, RemoteState, 2);
  events();
  set(ClientState, RemoteMode, 2, 60000);
  get(RemoteVersion, nullptr);
  set(RemoteVersion, OurRemoteVersion, 4);
  events();
  startLiveView();
}

QString FujiWifiCamera::Session::downloadLast(int count, int baseCount) {
  emit m_owner->statusChanged(tr("Opening the photos on the card..."));
  int total = static_cast<int>(openGallery());
  QString error;
  quint32 newest = 0;
  if (total - baseCount != count)
    error = tr("The camera card does not hold exactly the photos taken here: "
               "nothing was replaced. The originals are on the card.");
  else
    newest = newestPhoto(total);
  if (error.isEmpty() && newest != 1 && newest != static_cast<quint32>(total))
    error = tr("Unable to tell the order of the photos on the card.");

  // the oldest first, so that what is left pending is always the newest ones
  for (int age = count - 1; error.isEmpty() && age >= 0; age--) {
    emit m_owner->statusChanged(
        tr("Downloading photo %1 of %2...").arg(count - age).arg(count));
    QByteArray photo = download(newest == 1 ? 1 + age : total - age);
    if (photo.isEmpty())
      error = tr("A photo could not be downloaded.");
    else
      emit m_owner->originalReady(photo);
  }
  leaveGallery();
  return error;
}

//=============================================================================
// FujiWifiCamera
//-----------------------------------------------------------------------------

FujiWifiCamera::FujiWifiCamera(QObject *parent) : QThread(parent) {}

FujiWifiCamera::~FujiWifiCamera() { disconnectCamera(); }

bool FujiWifiCamera::mayBeReachable() {
  for (const QNetworkInterface &net : QNetworkInterface::allInterfaces())
    for (const QNetworkAddressEntry &entry : net.addressEntries())
      if (onCameraNetwork(entry)) return true;
  return false;
}

void FujiWifiCamera::connectCamera() {
  disconnectCamera();
  m_quit = false;
  start();
}

void FujiWifiCamera::disconnectCamera() {
  m_quit = true;
  wait();
  m_ready          = false;
  m_shootRequested = false;
  m_downloadCount  = 0;
  QMutexLocker lock(&m_frameMutex);
  m_frame.clear();
}

void FujiWifiCamera::shoot() {
  if (m_ready) m_shootRequested = true;
}

void FujiWifiCamera::downloadLast(int count, int baseCount) {
  if (!m_ready || isBusy() || count <= 0) return;
  m_downloadBase  = baseCount;
  m_downloadCount = count;
}

FujiWifiCamera::Settings FujiWifiCamera::settings() const {
  QMutexLocker lock(&m_settingsMutex);
  return m_settings;
}

void FujiWifiCamera::change(Change what, quint32 value) {
  if (!m_ready) return;
  QMutexLocker lock(&m_settingsMutex);
  m_changes << qMakePair(what, value);
}

void FujiWifiCamera::pickPoint(quint32 point) {
  {
    QMutexLocker lock(&m_settingsMutex);
    if (point == m_settings.pickedPoint) return;
    m_settings.pickedPoint = point;
  }
  emit settingsChanged();
}

QByteArray FujiWifiCamera::takeFrame() {
  QMutexLocker lock(&m_frameMutex);
  QByteArray frame;
  frame.swap(m_frame);
  return frame;
}

void FujiWifiCamera::run() {
  Session session(this);
  m_pickingFocus = false;
  {
    QMutexLocker lock(&m_settingsMutex);
    m_settings = Settings();
    m_changes.clear();
  }
  try {
    session.open();
    m_ready = true;
    emit statusChanged(tr("Camera connected."));

    QElapsedTimer sinceEvents;
    sinceEvents.start();
    while (!m_quit) {
      if (m_shootRequested) {
        bool preview  = m_previewOnly;
        int cardCount = 0;
        QByteArray photo = session.shoot(preview, &cardCount);
        m_shootRequested = false;
        emit statusChanged(tr("Camera connected."));
        // empty if the photo could not be fetched
        emit photoReady(photo, preview, cardCount);
        sinceEvents.restart();
        continue;
      }
      if (m_downloadCount > 0) {
        QString error = session.downloadLast(m_downloadCount, m_downloadBase);
        m_downloadCount = 0;
        emit statusChanged(tr("Camera connected."));
        emit downloadFinished(error);
        sinceEvents.restart();
        continue;
      }
      QList<QPair<Change, quint32>> changes;
      {
        QMutexLocker lock(&m_settingsMutex);
        changes.swap(m_changes);
      }
      for (const auto &change : changes)
        session.apply(change.first, change.second);
      session.readFrame();
      // the camera expects to be asked about its state now and then
      if (sinceEvents.elapsed() > 1000) {
        session.pollEvents();
        sinceEvents.restart();
      }
    }
  } catch (const Failure &failure) {
    if (!m_quit) emit failed(failure.message);
  }
  m_ready          = false;
  m_shootRequested = false;
  m_downloadCount  = 0;
  session.close();
}
