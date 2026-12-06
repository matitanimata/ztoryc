#include "ztorycharacterreview.h"
#include "ztoryrenderqueue.h"

#include "ztorycharacter.h"
#include "ztorymodel.h"
#include "ztoryshotops.h"
#include "ztorytaskflow.h"
#include "kitsuclient.h"
#include "kitsuconnectdialog.h"
#include "tapp.h"

#include "toonz/tframehandle.h"
#include "toonz/tscenehandle.h"
#include "toonz/txsheethandle.h"
#include "toonz/toonzscene.h"
#include "toonz/txsheet.h"
#include "toonz/sceneproperties.h"
#include "toonz/tproject.h"
#include "toutputproperties.h"
#include "toonzqt/dvdialog.h"
#include "toonzqt/gutil.h"
#include "toonzqt/icongenerator.h"
#include "tfilepath.h"
#include "tlevel_io.h"
#include "trasterimage.h"

#include <algorithm>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QMainWindow>
#include <QObject>
#include <QApplication>
#include <QFontMetrics>
#include <QPainter>
#include <QPixmap>
#include <QProgressDialog>
#include <QRegularExpression>
#include <QTimer>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPointer>
#include <QProgressBar>
#include <QPlainTextEdit>
#include <QTextOption>
#include <QToolButton>
#include <QVBoxLayout>
#include <QCryptographicHash>
#include <QSettings>
#include <memory>

namespace {

// The frames sent for approval: the scene's In/Out markers (Franco,
// 2026-12-05: a short turnaround clip instead of one frame). Without markers,
// the current frame of the top xsheet as before — from inside a sub-scene the
// current row belongs to the child, so the first frame. Rows are 0-based.
bool previewRows(ToonzScene *scene, int &r0, int &r1) {
  TXsheet *top     = scene->getTopXsheet();
  const int frames = top->getFrameCount();
  int step         = 1;
  scene->getProperties()->getPreviewProperties()->getRange(r0, r1, step);
  if (r0 <= r1 && r0 >= 0 && r0 < frames) {
    r1 = qMin(r1, frames - 1);
    return r1 > r0;  // one marked frame is a still, not a clip
  }
  TApp *app = TApp::instance();
  r0 = app->getCurrentXsheet()->getXsheet() == top
           ? app->getCurrentFrame()->getFrame()
           : 0;
  if (r0 < 0 || r0 >= frames) r0 = 0;
  r1 = r0;
  return false;
}

// One frame on a mid grey, whatever the scene's background: the rig is
// judged on its shapes, and white hides the white parts of a character. The
// production data is burnt in only here — the scene itself is not touched.
QImage previewFrame(ToonzScene *scene, int row, const QSize &size,
                    const QStringList &topLeft, const QString &bottomLeft,
                    const QString &bottomRight) {
  TSceneProperties *props = scene->getProperties();
  const TPixel32 bg       = props->getBgColor();
  props->setBgColor(TPixel32(128, 128, 128, 255));
  const QPixmap px = IconGenerator::renderXsheetFrame(
      scene->getTopXsheet(), row, TDimension(size.width(), size.height()));
  props->setBgColor(bg);
  if (px.isNull()) return QImage();

  QImage img = px.toImage().convertToFormat(QImage::Format_ARGB32);
  QPainter p(&img);
  p.setRenderHint(QPainter::TextAntialiasing);
  QFont font = p.font();
  font.setPixelSize(qMax(12, size.height() / 32));
  p.setFont(font);
  const int pad  = font.pixelSize();
  const int line = QFontMetrics(font).height();
  auto text = [&](int x, int y, int flags, const QString &s) {
    const QRect r(x, y, size.width() - 2 * pad, line);
    p.setPen(QColor(0, 0, 0, 160));  // a shadow keeps it readable on any line
    p.drawText(r.translated(1, 1), flags, s);
    p.setPen(Qt::white);
    p.drawText(r, flags, s);
  };
  for (int i = 0; i < topLeft.size(); i++)
    text(pad, pad + i * line, Qt::AlignLeft, topLeft.at(i));
  text(pad, size.height() - pad - line, Qt::AlignLeft, bottomLeft);
  text(pad, size.height() - pad - line, Qt::AlignRight, bottomRight);
  return img;
}

// Renders the preview — an mp4 of the In/Out markers, or a png of one frame —
// 1280 wide on the camera's aspect, in <project>/previews/ (the scene's folder
// without a project). Returns the file, or empty on failure or cancel.
QString renderPreview(ToonzScene *scene, const Asset &a, const QString &task) {
  TXsheet *top = scene->getTopXsheet();
  int r0, r1;
  const bool clip = previewRows(scene, r0, r1);
  const int w     = 1280;
  // Even: H.264 refuses odd sizes.
  const int h =
      qMax(2, qRound(w / ZtoryShotOps::xsheetCameraAspect(top)) / 2 * 2);

  const QString db = ZtoryModel::instance()->projectDbPath();
  const QString base =
      db.isEmpty()
          ? QFileInfo(QString::fromStdWString(
                          scene->getScenePath().getWideString()))
                .absolutePath()
          : QFileInfo(db).absolutePath();
  const QString dir = base + "/previews";
  if (!QDir().mkpath(dir)) return QString();
  // A name is not a file name: «/» breaks the path, «:» and «?» are not
  // allowed on Windows.
  auto safe = [](QString n) {
    return n.replace(QRegularExpression("[^A-Za-z0-9_-]"), "_");
  };
  const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
  const QString file  = dir + "/" + safe(a.name) + "_" + safe(task) + "_" +
                       stamp + (clip ? ".mp4" : ".png");

  QString project = ZtoryModel::instance()->kitsuProjectName();
  if (project.isEmpty())
    project = QString::fromStdWString(TProjectManager::instance()
                                          ->getCurrentProject()
                                          ->getName()
                                          .getWideString());
  const QStringList topLeft = {
      project, a.name + " — " + task,
      QString::fromStdWString(scene->getScenePath().getWideName())};
  const QString date =
      QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm");
  const QSize size(w, h);

  if (!clip) {
    const QImage img = previewFrame(scene, r0, size, topLeft, date,
                                    QObject::tr("frame %1").arg(r0 + 1));
    return !img.isNull() && img.save(file, "PNG") ? file : QString();
  }

  const int count = r1 - r0 + 1;
  QProgressDialog progress(
      QObject::tr("Rendering the preview of %1…").arg(a.name),
      QObject::tr("Cancel"), 0, count);
  progress.setWindowModality(Qt::ApplicationModal);
  progress.setMinimumDuration(0);
  bool ok = true;
  try {
    TLevelWriterP lw(TFilePath(file.toStdWString()));
    lw->setFrameRate(
        scene->getProperties()->getOutputProperties()->getFrameRate());
    for (int i = 0; i < count && ok; i++) {
      progress.setValue(i);
      QApplication::processEvents();
      if (progress.wasCanceled()) {
        ok = false;
        break;
      }
      const QImage img = previewFrame(
          scene, r0 + i, size, topLeft, date,
          QObject::tr("frame %1  (%2/%3)").arg(r0 + i + 1).arg(i + 1).arg(count));
      if (img.isNull()) {
        ok = false;
        break;
      }
      TRasterImageP ri(rasterFromQImage(img));
      lw->getFrameWriter(TFrameId(i + 1))->save(ri);
    }
    // The writer encodes when released, here at the end of the scope.
  } catch (...) {
    ok = false;
  }
  progress.close();
  if (!ok || !QFileInfo(file).isFile() || QFileInfo(file).size() == 0) {
    QFile::remove(file);
    return QString();
  }
  return file;
}

// Uploads `png` to the asset's Kitsu task, in a comment that sets WFA there.
// Waits for the answer (bounded): the scene — or the whole app — is closing,
// and an upload left running would be cut off. Returns true if it arrived.
bool uploadAndWait(const Asset &a, const QString &task, const QString &png,
                   QString *message) {
  // The scene is closing: no question here. Maybe a copy of the project, so
  // nothing leaves on its own (ZtoryKitsuSync::confirmProjectFolder).
  if (!ZtoryModel::instance()->kitsuLinkFolderMatches()) {
    *message = QObject::tr("Not sent: this project was linked to Kitsu from "
                           "another folder. A Sync asks about it.");
    return false;
  }
  KitsuClient *kc = KitsuClient::instance();
  QProgressDialog progress(
      QObject::tr("Sending the preview of %1 to Kitsu…").arg(a.name),
      QString(), 0, 0);
  progress.setWindowModality(Qt::ApplicationModal);
  progress.setMinimumDuration(0);
  progress.show();

  bool done = false, ok = false;
  int token = -1;  // the answer is ours only if it carries our token
  QEventLoop loop;
  const QMetaObject::Connection c = QObject::connect(
      kc, &KitsuClient::reviewPreviewUploaded, &loop,
      [&](int tok, bool okUpload, const QString &msg) {
        if (tok != token) return;
        ok       = okUpload;
        *message = msg;
        done     = true;
        loop.quit();
      });
  // Closing the progress window stops the wait: the task stays in WIP.
  QObject::connect(&progress, &QProgressDialog::canceled, &loop,
                   &QEventLoop::quit);
  QTimer::singleShot(90000, &loop, &QEventLoop::quit);
  token = kc->uploadReviewPreview(1, a.kitsuAssetId, task, png,
                                  TaskStatus::Wfa);
  if (!done) loop.exec();
  QObject::disconnect(c);
  progress.close();
  if (!done) *message = QObject::tr("no answer from Kitsu");
  return done && ok;
}

}  // namespace

namespace ZtoryCharacterReview {

// The Kitsu leg: WFA goes with its preview or not at all. Returns why it did
// not go, or empty if it did.
static QString sendViaKitsu(const Asset &a, const QString &task,
                            const QString &png) {
  if (!KitsuClient::instance()->isLoggedIn())
    return QObject::tr("not connected to Kitsu");
  if (a.kitsuAssetId.isEmpty())
    return QObject::tr("%1 is not on Kitsu yet").arg(a.name);
  QString why;
  if (!uploadAndWait(a, task, png, &why))
    return why.isEmpty() ? QObject::tr("upload failed") : why;
  return QString();
}

void offerWfaOnClose(bool changesDiscarded) {
  if (changesDiscarded) return;
  // The wait for Kitsu runs an event loop inside the scene's closing: a
  // second close reaching here meanwhile must not ask again.
  static bool running = false;
  if (running) return;
  struct Guard {
    bool &f;
    explicit Guard(bool &b) : f(b) { f = true; }
    ~Guard() { f = false; }
  } guard(running);
  ToonzScene *scene = TApp::instance()->getCurrentScene()->getScene();
  if (!scene || scene->isUntitled()) return;
  const QString tnz =
      QString::fromStdWString(scene->getScenePath().getWideString());
  if (ZtoryCharacter::roleOf(tnz) != QLatin1String("character")) return;

  QString uuid, name;
  ZtoryCharacter::characterRef(tnz, &uuid, &name);
  ZtoryModel *m = ZtoryModel::instance();
  const Asset *found = m->assetByUuid(uuid);
  if (!found) return;
  Asset a            = *found;  // a copy: the model may change under the dialogs
  const QString task = ZtoryTaskFlow::characterSceneTask(uuid);
  if (task.isEmpty() ||
      m->taskStatusOf(static_cast<int>(ZtoryTaskFlow::Entity::Asset), uuid,
                      task) != TaskStatus::Wip)
    return;

  // Says what will be sent: a clip of the In/Out markers or one frame, and
  // how to get the clip, so the markers are not a hidden rule.
  int r0, r1;
  const QString what =
      previewRows(scene, r0, r1)
          ? QObject::tr("a clip of frames %1-%2 (the In/Out markers)")
                .arg(r0 + 1)
                .arg(r1 + 1)
          : QObject::tr("a preview of frame %1 (set the In/Out markers to "
                        "send a clip)")
                .arg(r0 + 1);
  // «Not now» is the default: Enter pressed without reading must not send
  // anything anywhere.
  const int answer = DVGui::MsgBox(
      QObject::tr("%1 — %2 is in progress (WIP).\n\n"
                  "Send it for approval (WFA), with %3?")
          .arg(a.name, task, what),
      QObject::tr("Send for approval"), QObject::tr("Not now"), 1);
  if (answer != 1) return;

  const QString png = renderPreview(scene, a, task);
  if (png.isEmpty()) {
    DVGui::warning(QObject::tr("The preview of %1 could not be made: the "
                               "task stays in WIP.")
                       .arg(a.name));
    return;
  }

  // A project without Kitsu: WFA here, the preview on disk.
  if (!m->useKitsu() || m->kitsuProjectId().isEmpty()) {
    ZtoryTaskFlow::setStatus(ZtoryTaskFlow::Entity::Asset, uuid, task,
                             TaskStatus::Wfa, ZtoryTaskFlow::Origin::App);
    DVGui::info(QObject::tr("%1 — %2 is waiting for approval.\nPreview:\n%3")
                    .arg(a.name, task, png));
    return;
  }

  // Said yes but not connected: offer the connection instead of failing.
  // The dialog logs in by itself when the password is saved.
  if (!KitsuClient::instance()->isLoggedIn()) {
    const int connectNow = DVGui::MsgBox(
        QObject::tr("You are not connected to Kitsu, so %1 cannot be sent "
                    "for approval yet.\n\nConnect now?")
            .arg(a.name),
        QObject::tr("Connect…"), QObject::tr("Not now"), 0);
    if (connectNow == 1) {
      KitsuConnectDialog dlg(TApp::instance()->getMainWindow());
      dlg.exec();
      // Connecting can link the asset to Kitsu meanwhile: take its id from
      // the model, not from the copy made before the dialog.
      const Asset *now = m->assetByUuid(uuid);
      if (!now) return;
      a.kitsuAssetId = now->kitsuAssetId;
    }
  }

  const QString why = sendViaKitsu(a, task, png);
  if (!why.isEmpty()) {
    DVGui::warning(QObject::tr("Not sent for approval: %1.\nThe task stays in "
                               "WIP; the preview is saved in:\n%2")
                       .arg(why, png));
    return;
  }
  // The comment set WFA on Kitsu: mirrored here as a raw write, not a
  // transition — the automatic push must not send it again.
  ZtoryTaskFlow::markSynced(ZtoryTaskFlow::Entity::Asset, uuid, task,
                            TaskStatus::Wfa);
  ZtoryTaskFlow::applyFromServer(ZtoryTaskFlow::Entity::Asset, uuid, task,
                                 TaskStatus::Wfa);
}

}  // namespace ZtoryCharacterReview

namespace ZtoryShotReview {

namespace {
// The upload's own box, at the bottom right of the main window, like the
// Animatic's: it shows the bytes going up and stays through scene and
// project changes (the main window does). Green and gone after a few seconds
// when it arrives; red, and left open, when it does not.
struct UploadBox {
  QPointer<QFrame> frame;
  QLabel *title = nullptr;
  // Not a QLabel: an error carries a long path, which a label cut off at the
  // bottom of the window (Franco, 2026-11-25). Scrolls, wraps inside paths,
  // and can be selected and copied.
  QPlainTextEdit *line = nullptr;
  QProgressBar *bar = nullptr;
};

UploadBox showUploadBox(const QString &what) {
  UploadBox b;
  QWidget *mw = TApp::instance()->getMainWindow();
  if (!mw) return b;
  QFrame *box = new QFrame(mw);
  box->setAttribute(Qt::WA_DeleteOnClose);
  box->setObjectName("ztoryShotUploadBox");
  box->setStyleSheet(
      "#ztoryShotUploadBox{background:#2a2a2a;border:1px solid #5a8fd0;}"
      "QLabel{color:#ddd;font-size:11px;border:none;}");
  auto *lay = new QVBoxLayout(box);
  lay->setContentsMargins(10, 8, 10, 8);
  auto *top = new QHBoxLayout();
  b.title   = new QLabel(QObject::tr("Uploading to Kitsu — %1").arg(what), box);
  b.title->setStyleSheet("font-weight:bold;");
  QToolButton *closeBtn = new QToolButton(box);
  closeBtn->setText(QString::fromUtf8("\u00d7"));
  closeBtn->setToolTip(QObject::tr("Hide (the upload goes on)"));
  closeBtn->setStyleSheet("QToolButton{color:#aaa;border:none;font-size:14px;}"
                          "QToolButton:hover{color:#fff;}");
  top->addWidget(b.title);
  top->addStretch(1);
  top->addWidget(closeBtn);
  lay->addLayout(top);
  b.bar = new QProgressBar(box);
  b.bar->setRange(0, 0);  // busy until the file starts going up
  b.bar->setTextVisible(false);
  b.bar->setFixedHeight(6);
  lay->addWidget(b.bar);
  b.line = new QPlainTextEdit(QObject::tr("Preparing…"), box);
  b.line->setReadOnly(true);
  b.line->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  b.line->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
  b.line->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  b.line->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  b.line->setFrameShape(QFrame::NoFrame);
  b.line->setStyleSheet(
      "QPlainTextEdit{background:transparent;color:#ddd;font-size:11px;}");
  b.line->setFixedHeight(40);
  lay->addWidget(b.line);
  box->setFixedWidth(320);
  box->adjustSize();
  box->move(mw->width() - box->width() - 16, mw->height() - box->height() - 40);
  box->show();
  box->raise();
  QObject::connect(closeBtn, &QToolButton::clicked, box, &QWidget::close);
  b.frame = box;
  return b;
}

void finishUploadBox(const UploadBox &b, bool ok, const QString &title,
                     const QString &text) {
  if (!b.frame) return;  // hidden by the user meanwhile
  b.title->setText(title);
  b.title->setStyleSheet(ok ? "font-weight:bold;color:#22D160;"
                            : "font-weight:bold;color:#FF3860;");
  b.bar->setRange(0, 1);
  b.bar->setValue(1);
  b.line->setPlainText(text);
  // Tall enough for the message, up to 120 px; beyond that it scrolls.
  b.line->setFixedHeight(qMin(120, int(b.line->document()->size().height() *
                                        b.line->fontMetrics().lineSpacing()) +
                                       12));
  b.frame->adjustSize();
  if (QWidget *mw = b.frame->parentWidget())
    b.frame->move(mw->width() - b.frame->width() - 16,
                  mw->height() - b.frame->height() - 40);
  if (ok) QTimer::singleShot(5000, b.frame.data(), &QWidget::close);
}
}  // namespace

static const char *kRenderUploads = "ZtorycRenderUploads";

static int g_uploadsInProgress = 0;
int uploadsInProgress() { return g_uploadsInProgress; }

static QString renderUploadKey(const QString &file) {
  return QString::fromLatin1(
      QCryptographicHash::hash(file.toUtf8(), QCryptographicHash::Md5).toHex());
}

void setRenderUpload(const QString &file, const QString &shotUuid,
                     const QString &taskType) {
  QSettings s;
  s.beginGroup(kRenderUploads);
  const QString key = renderUploadKey(file);
  if (taskType.isEmpty() || shotUuid.isEmpty()) {
    s.remove(key);
  } else {
    s.setValue(key, QStringList() << file << shotUuid << taskType);
  }
  s.endGroup();
}

// The marked output that `rendered` is a render of: {file, shot, task}, or
// empty. `cleanName` gets the name actually written, without «#RENDERID…»
// (a sequence/timestamp suffix stays: the name only has to start alike).
static QStringList findRenderUpload(const TFilePath &rendered,
                                    QString *cleanName) {
  QString name = QString::fromStdWString(rendered.getWideName());
  const int rid = name.indexOf("#RENDERID");
  if (rid != -1) name = name.left(rid);
  if (cleanName) *cleanName = name;
  QSettings s;
  s.beginGroup(kRenderUploads);
  for (const QString &key : s.childKeys()) {
    const QStringList v = s.value(key).toStringList();
    if (v.size() != 3) continue;
    const TFilePath want(v[0].toStdWString());
    if (rendered.getParentDir() == want.getParentDir() &&
        rendered.getType() == want.getType() &&
        name.startsWith(QString::fromStdWString(want.getWideName())))
      return v;
  }
  return QStringList();
}

bool isMarkedForUpload(const TFilePath &fp) {
  return !findRenderUpload(fp, nullptr).isEmpty();
}

void renderStarting(const TFilePath &fp) {
  if (!findRenderUpload(fp, nullptr).isEmpty()) ensureConnected();
}

void renderCompleted(const TFilePath &rendered) {
  QString name;
  const QStringList v = findRenderUpload(rendered, &name);
  if (v.isEmpty()) return;
  const QString file = QString::fromStdWString(
      rendered.withName(name.toStdWString()).getWideString());
  uploadShotRender(file, v[1], v[2]);
}

// Ztoryc: «Render, Then Quit» — nobody is there to answer a dialog, and a
// modal one would let the automatic quit fire under it (review 2026-12-02,
// B1). Unattended, nothing asks: the outcome goes to the queue report.
static bool g_unattended = false;
void setUnattended(bool on) { g_unattended = on; }
bool isUnattended() { return g_unattended; }

bool ensureConnected() {
  KitsuClient *kc = KitsuClient::instance();
  if (kc->isLoggedIn()) return true;
  if (g_unattended) return false;
  const int answer = DVGui::MsgBox(
      QObject::tr("You are not connected to Kitsu.\n\nConnect now?"),
      QObject::tr("Connect…"), QObject::tr("Not now"), 0);
  if (answer != 1) return false;
  KitsuConnectDialog dlg(TApp::instance()->getMainWindow());
  dlg.exec();
  return kc->isLoggedIn();
}

void uploadShotRender(const QString &file, const QString &shotUuid,
                      const QString &taskType) {
  ZtoryModel *m = ZtoryModel::instance();
  const int i   = m->projectShotIndex(shotUuid);
  if (i < 0) return;
  const ProjectShot ps = m->projectShots()[i];
  const QString what   = QObject::tr("%1 — %2").arg(ps.label, taskType);
  auto notSent = [&](const QString &why) {
    ZtoryRenderQueue::noteUpload(
        file, QObject::tr("not sent to Kitsu: %1").arg(why));
    if (g_unattended) return;
    DVGui::warning(QObject::tr("%1: the render was not sent to Kitsu (%2).\n"
                               "It is saved in:\n%3")
                       .arg(what, why, file));
  };
  if (!m->useKitsu() || m->kitsuProjectId().isEmpty())
    return notSent(QObject::tr("the project is not linked to Kitsu"));
  if (ps.kitsuShotId.isEmpty())
    return notSent(QObject::tr("the shot is not on Kitsu yet"));
  KitsuClient *kc = KitsuClient::instance();
  // Asked before the render too; the connection can have dropped meanwhile.
  if (!ensureConnected())
    return notSent(QObject::tr("not connected to Kitsu"));
  if (!m->kitsuLinkFolderMatches())
    return notSent(QObject::tr(
        "this project was linked to Kitsu from another folder; a Sync asks "
        "about it"));

  // Asynchronous: the app stays open, and a movie takes a while to go up.
  // The answer is ours only if it carries our token.
  // It goes on in the background whatever is opened meanwhile: it carries
  // only Kitsu ids and the file. The tracker it reports to is the one open
  // NOW, remembered, so a project opened meanwhile is not written into.
  QObject *ctx = new QObject(kc);
  auto token   = std::make_shared<int>(-1);
  const QString uuid = shotUuid, task = taskType;
  const QString projectDb = m->projectDbPath();
  const UploadBox box     = showUploadBox(what);
  QObject::connect(
      kc, &KitsuClient::reviewPreviewProgress, ctx,
      [token, box](int tok, qint64 sent, qint64 total) {
        if (tok != *token || !box.frame || total <= 0) return;
        box.bar->setRange(0, 1000);
        box.bar->setValue(int(sent * 1000 / total));
        box.line->setPlainText(QObject::tr("%1 of %2 MB")
                              .arg(sent / 1048576.0, 0, 'f', 1)
                              .arg(total / 1048576.0, 0, 'f', 1));
      });
  QObject::connect(
      kc, &KitsuClient::reviewPreviewUploaded, ctx,
      [ctx, token, uuid, task, what, file, projectDb, box](
          int tok, bool ok, const QString &msg) {
        if (tok != *token) return;
        ctx->deleteLater();
        g_uploadsInProgress = std::max(0, g_uploadsInProgress - 1);
        ZtoryRenderQueue::noteUpload(
            file, ok ? QObject::tr("sent to Kitsu")
                     : QObject::tr("Kitsu upload FAILED: %1").arg(msg));
        if (!ok) {
          finishUploadBox(box, false, QObject::tr("Kitsu upload stopped"),
                          QObject::tr("%1: %2\nThe render is saved in:\n%3")
                              .arg(what, msg, file));
          return;
        }
        if (ZtoryModel::instance()->projectDbPath() != projectDb) {
          // Another project is open now: its tracker is not touched; this
          // shot's gets WFA from Kitsu at its next Sync.
          finishUploadBox(box, true, QObject::tr("On Kitsu, waiting for approval"),
                          QObject::tr("%1. Its project gets the status at the "
                                      "next Sync.")
                              .arg(what));
          return;
        }
        // The comment set WFA on Kitsu: mirrored as a raw write, not a
        // transition — the automatic push must not send it again.
        ZtoryTaskFlow::markSynced(ZtoryTaskFlow::Entity::Shot, uuid, task,
                                  TaskStatus::Wfa);
        ZtoryTaskFlow::applyFromServer(ZtoryTaskFlow::Entity::Shot, uuid,
                                       task, TaskStatus::Wfa);
        // An animation in review means the layout is finished, even if
        // nobody closed it (Franco, 2026-12-06: it stayed in WIP).
        if (ZtoryTaskFlow::earlierTasksDone(uuid, task))
          ZtoryModel::instance()->saveAndNotifyTasks();
        finishUploadBox(box, true, QObject::tr("On Kitsu, waiting for approval"),
                        what);
      });
  QObject::connect(kc, &KitsuClient::reviewPreviewSkipped, ctx,
                   [ctx, token, what, file, box](int tok, const QString &why) {
                     if (tok != *token) return;
                     ctx->deleteLater();
                     g_uploadsInProgress = std::max(0, g_uploadsInProgress - 1);
                     ZtoryRenderQueue::noteUpload(
                         file, QObject::tr("not sent to Kitsu: %1").arg(why));
                     finishUploadBox(box, false, QObject::tr("Not sent to Kitsu"),
                                     QObject::tr("%1: %2\nThe render is saved "
                                                 "in:\n%3")
                                         .arg(what, why, file));
                   });
  g_uploadsInProgress++;
  *token = kc->uploadReviewPreview(0, ps.kitsuShotId, task, file,
                                   TaskStatus::Wfa,
                                   QObject::tr("Render from Ztoryc"));
}

}  // namespace ZtoryShotReview
