#pragma once

#ifndef STOPMOTION_H
#define STOPMOTION_H

#ifdef WITH_CANON
// Canon Includes
#include "EDSDK.h"
#include "EDSDKErrors.h"
#include "EDSDKTypes.h"
#endif

#include "opencv2/opencv.hpp"
#include "turbojpeg.h"

// Toonz Includes
#include "traster.h"
#include "toonzqt/gutil.h"
#include "toonzqt/dvdialog.h"

#include "webcam.h"
#include "jpgconverter.h"
#include "canon.h"
#include "stopmotionserial.h"
#include "stopmotionlight.h"
#include "gphotocam.h"
#include "fujiwificamera.h"

#include "toonz/namebuilder.h"
#include "toonz/txshsimplelevel.h"

#include <QObject>
#include <QThread>
#include <QSoundEffect>

class QCamera;
class QCameraDevice;
class QTimer;

//=============================================================================
// FlexibleNameCreator
// Inherits NameCreator, added function for obtaining the previous name and
// setting the current name.

class FlexibleNameCreator final : public NameCreator {
public:
  FlexibleNameCreator() {}
  std::wstring getPrevious();
  bool setCurrent(std::wstring name);
};

//=============================================================================

enum ASPECT_RATIO { FOUR_THREE = 0, THREE_TWO, SIXTEEN_NINE, OTHER_RATIO };

enum CameraType { None = 0, Web, CanonDSLR, GPhoto, FujiWifi };

class StopMotion : public QObject {  // Singleton
  Q_OBJECT

public:
  static StopMotion* instance() {
    static StopMotion _instance;
    return &_instance;
  };
  // Photos still coming from the Fuji camera. Does not create the instance: at
  // startup this is asked before there is a scene, which the constructor needs.
  static bool isFujiBusy();

private:
  StopMotion();
  ~StopMotion();

  // file stuff
  int m_frameNumber           = 1;
  int m_xSheetFrameNumber     = 1;
  int m_captureNumberOfFrames = 1;
  QString m_levelName         = "";
  QString m_fileType          = "jpg";
  QString m_frameInfoText     = "";
  QString m_infoColorName     = "";
  QString m_frameInfoToolTip  = "";

  // options
  int m_opacity     = 255.0;
  int m_subsampling = 1;
  QSize m_allowedCameraSize;
  bool m_useNumpadShortcuts      = false;
  bool m_numpadForStyleSwitching = true;
  bool m_turnOnRewind            = false;

  std::map<std::string, QAction*> m_oldActionMap;
  std::map<int, TRaster32P> m_liveViewImageMap;

  bool m_playCaptureSound = false;
  QSoundEffect *m_camSnapSound = 0;

public:
  enum LiveViewStatus {
    LiveViewClosed = 0,
    LiveViewStarting,
    LiveViewOpen,
    LiveViewPaused
  };

  Webcam* m_webcam;
  Canon* m_canon;
  GPhotoCam* m_gphotocam;
  FujiWifiCamera* m_fuji;
  QString m_fujiStatus;
  // why the camera was lost: stays in the panel until another one connects
  QString m_fujiError;
  // width / height of the photos: the live view frame has black bands
  double m_fujiAspect = 1.5;
  // shots imported as previews, whose original is still on the camera card:
  TDimensionD fujiFocusArea();
  // one entry per shot, oldest first. An empty level means nothing to replace.
  struct FujiPending {
    std::wstring levelName;
    TFrameId fid;
    TFilePath fullResFile;
    bool corrected = false;  // the preview had the lens distortion removed
  };
  std::vector<FujiPending> m_fujiPending;
  int m_fujiBaseCount = 0;  // photos on the card before the first of them
  // Originals some frame is waiting for. The list also holds photos that have no
  // frame (test shots, retaken frames), only to keep their place on the card.
  int getFujiPendingCount() {
    int count = 0;
    for (const FujiPending &pending : m_fujiPending)
      if (!pending.fullResFile.isEmpty()) ++count;
    return count;
  }
  // whether the frame still holds the small preview instead of the photo
  bool isFujiPreviewFrame(TXshSimpleLevel *sl, const TFrameId &fid);
  // the list is kept beside the scene, to fetch the originals another day
  TFilePath fujiPendingFile();
  void saveFujiPending();
  void loadFujiPending();
  // the scene the list belongs to, and what is known about the originals
  ToonzScene *m_fujiPendingScene = nullptr;
  cv::Mat m_fujiCamera, m_fujiDistortion, m_fujiNewCamera, m_fujiMapX,
      m_fujiMapY;
  cv::Size m_fujiCalibSize, m_fujiMapSize;
  bool m_fujiUncorrected = false;  // an original kept its distortion
  // counts the scenes opened: originals asked for in one must not land in another
  int m_fujiSceneCount = 0, m_fujiDownloadScene = 0;
  QHash<QString, bool> m_fujiPreviewFiles;
  bool getFujiPreviews();
  FujiWifiCamera *getFujiCamera() { return m_fuji; }
  void setFujiPreviews(bool on);
  void downloadFujiOriginals();
  StopMotionSerial* m_serial;
  StopMotionLight* m_light;

  CameraType m_currentCameraType = CameraType::None;
  int m_currentCameraTypeIndex   = -1;

  bool m_placeOnXSheet     = true;
  bool m_alwaysLiveView    = false;
  bool m_userCalledPause   = false;
  bool m_drawBeneathLevels = true;
  bool m_isTimeLapse       = false;
  int m_reviewTimeDSec     = 20;
  bool m_isTestShot        = false;
  QString m_filePath       = "+stopmotion";
  QString m_tempFile, m_tempRaw;
  TXshSimpleLevel* m_sl;

  // timers
  QTimer* m_timer;
  int m_intervalDSec     = 100;
  bool m_intervalStarted = false;
  QTimer* m_reviewTimer;
  QTimer *m_intervalTimer, *m_countdownTimer, *m_webcamOverlayTimer;

  // live view and images
  int m_liveViewStatus = LiveViewClosed;
  bool m_hasLiveViewImage, m_hasLineUpImage, m_showLineUpImage;
  bool m_alwaysUseLiveViewImages = false;
  TRaster32P m_liveViewImage, m_newImage, m_lineUpImage;
  TDimension m_liveViewImageDimensions = TDimension(0, 0);

  // Live view for DSLR needs to be scaled to match the camera or
  // captured images.
  TPointD m_liveViewDpi = TPointD(0.0, 0.0);

  struct CalibrationData {
    // Parameters
    QString filePath;
    bool captureCue    = false;
    cv::Size boardSize = {10, 7};
    int refCaptured    = 0;
    std::vector<std::vector<cv::Point3f>> obj_points;
    std::vector<std::vector<cv::Point2f>> image_points;
    bool isValid   = false;
    bool isEnabled = false;
  } m_calibration;

  // Fuji lens calibration. It is measured on the live view, but the previews
  // and the photos are larger: it is scaled to whatever image it corrects.
  void setFujiCalibration(const cv::Mat &camera, const cv::Mat &distortion,
                          const cv::Mat &newCamera, const cv::Size &size);
  bool fujiUndistort(TRaster32P &image);

  // files and frames
  void setXSheetFrameNumber(int frameNumber);
  int getXSheetFrameNumber() { return m_xSheetFrameNumber; }
  void setCaptureNumberOfFrames(int frames);
  int getCaptureNumberOfFrames() { return m_captureNumberOfFrames; }
  void setFrameNumber(int frameNumber);
  int getFrameNumber() { return m_frameNumber; }
  void setLevelName(QString levelName);
  QString getLevelName() { return m_levelName; }
  void setFileType(QString fileType);
  QString getFileType() { return m_fileType; }
  void setFilePath(QString filePath);
  QString getFilePath() { return m_filePath; }
  void updateLevelNameAndFrame(std::wstring levelName);
  void setToNextNewLevel();
  void nextFrame();
  void previousFrame();
  void lastFrame();
  void nextName();
  void previousName();
  void refreshFrameInfo();
  QString getFrameInfoText() { return m_frameInfoText; }
  QString getInfoColorName() { return m_infoColorName; }
  QString getFrameInfoToolTip() { return m_frameInfoToolTip; }

  // cameras
  void setWebcamResolution(QString resolution);
  std::string getTEnvCameraName();
  void setTEnvCameraName(std::string name);
  std::string getTEnvCameraResolution();
  void setTEnvCameraResolution(std::string resolution);
  void disconnectAllCameras();
  void changeCameras(int comboIndex, CameraType cameraType, int cameraIndex);
  void refreshCameraList();

  // commands
  void jumpToCameraFrame();
  void removeStopMotionFrame();

  // live view and images
  bool toggleLiveView();
  void pauseLiveView();
  bool loadLineUpImage();
  bool loadLiveViewImage(int row, TRaster32P& image);
  void setLiveViewImage();
  void captureImage();
  void captureWebcamImage();
  void captureDslrImage();
  void postImportProcess();
  void toggleAlwaysUseLiveViewImages();
  bool buildLiveViewMap(TXshSimpleLevel* sl);

  // time lapse
  void toggleInterval(bool on);
  void startInterval();
  void stopInterval();
  void setIntervalDSec(int value);
  int getIntervalDSec() { return m_intervalDSec; };
  void restartInterval();

  // options
  void raiseOpacity();
  void lowerOpacity();
  void setOpacity(int opacity);
  int getOpacity() { return m_opacity; }
  void setAlwaysLiveView(bool on);
  bool getAlwaysLiveView() { return m_alwaysLiveView; }
  void setPlaceOnXSheet(bool on);
  bool getPlaceOnXSheet() { return m_placeOnXSheet; }
  void setUseNumpadShortcuts(bool on);
  bool getUseNumpadShortcuts() { return m_useNumpadShortcuts; }
  void toggleNumpadShortcuts(bool on);
  void toggleNumpadForFocusCheck(bool on);
  void setDrawBeneathLevels(bool on);
  void setReviewTimeDSec(int timeDSec);
  int getReviewTimeDSec() { return m_reviewTimeDSec; }
  void getSubsampling();
  void setSubsampling();
  int getSubsamplingValue() { return m_subsampling; }
  void setSubsamplingValue(int subsampling);
  void setPlayCaptureSound(bool on);
  bool getPlayCaptureSound() { return m_playCaptureSound; }

  // saving and loading
  void saveXmlFile();
  bool loadXmlFile();
  bool exportImageSequence();

  // tests
  void takeTestShot();
  void saveTestShot();
  void saveTestXml(TFilePath testsXml, int number);

  bool isPickLiveViewZoom();
  // picking a zoom area shows the live view alone; moving the Fuji focus point
  // does not zoom, so the previous frame stays visible under it
  bool isPickingZoomArea() {
    return m_currentCameraType != CameraType::FujiWifi && isPickLiveViewZoom();
  }
  bool isZooming();
  bool isLiveViewZoomReadyToPick();
  void makeZoomPoint(TPointD pickPos);
  TRect getZoomRect();
  // the focus point of a Fujifilm camera, in camera coordinates
  bool getFujiFocusSquare(TRectD &square, bool &inFocus, bool &failed);
  void toggleZoomPicking();
  void calculateZoomPoint();
  void setZoomPoint();
  void adjustLiveViewZoomPickPoint(int x, int y);

  void stopLiveView();

public slots:
  // timers
  void onTimeout();
  void onReviewTimeout();
  void onIntervalCaptureTimerTimeout();
  void captureWebcamOnTimeout();
  void update();
  bool importImage();
  void directDslrImage();
  void onSceneSwitched();
  void onPlaybackChanged();
  void onCameraChanged(QString);
  void onFujiStatus(QString status);
  void onFujiPhoto(QByteArray jpeg, bool preview, int cardCount);
  void onFujiOriginal(QByteArray jpeg);
  void onFujiDownloadFinished(QString error);
  void onFujiFailed(QString message);

signals:
  // camera stuff
  void cameraChanged(QString);
  void fujiStatusChanged(QString);
  void fujiPendingChanged();
  void newCameraSelected(int);
  void webcamResolutionsChanged();
  void newWebcamResolutionSelected(int);
  void updateCameraList(QString);
  void changeCameraIndex(int);
  void updateStopMotionControls();
  void captureStarted();
  void captureComplete();

  // live view and images
  void newLiveViewImageReady();
  void liveViewStopped();
  void newImageReady();
  void liveViewChanged(bool);
  void liveViewOnAllFramesSignal(bool);
  void newDimensions();
  void alwaysUseLiveViewImagesToggled(bool);

  // file stuff
  void filePathChanged(QString);
  void levelNameChanged(QString);
  void fileTypeChanged(QString);
  void frameNumberChanged(int);
  void frameInfoTextChanged(QString);
  void xSheetFrameNumberChanged(int);
  void captureNumberOfFramesChanged(int);

  // options
  void optionsChanged();
  void subsamplingChanged(int);
  void opacityChanged(int);
  void placeOnXSheetSignal(bool);
  void useNumpadSignal(bool);
  void drawBeneathLevelsSignal(bool);
  void reviewTimeChangedSignal(int);
  void playCaptureSignal(bool);

  // time lapse
  void intervalToggled(bool);
  void intervalStarted();
  void intervalStopped();
  void intervalAmountChanged(int);

  // test shots
  void updateTestShots();

  // Calibration
  void calibrationImageCaptured();
};

#endif  // STOPMOTION_H