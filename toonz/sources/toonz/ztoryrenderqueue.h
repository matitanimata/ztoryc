#pragma once

//============================================================================
// ZtoryRenderQueue — the render queue (Tahoma's batch renders, Tasks panel)
// as the rest of Ztoryc needs it, without including batches.h: its farm
// TaskState clashes with ZtoryModel's (Franco, 2026-12-01: «Save and Add to
// Render Queue», and the question on quitting).
//============================================================================

class TFilePath;
class QString;
class QWidget;

namespace ZtoryRenderQueue {

//! Adds the SAVED scene to the queue, opening the Tasks panel if needed.
bool addScene(const TFilePath &scenePath);

int queuedCount();     //!< renders added and not started yet
int activeCount();     //!< renders started and not finished
void startQueued();    //!< starts only the renders not started yet
void clearListDirty(); //!< no «save the task list?» at an unattended close
int doneInFlight();    //!< renders ended whose upload has not started yet
//! Before an unattended run: one Kitsu login question if a queued render is
//! marked for upload. Returns false only if the user cancels.
bool askKitsuForQueued();
//! Stops every running or waiting render of the queue.
void stopAll();

//! The report of the queued renders, shown (once) when Ztoryc next opens.
void noteRender(const QString &name, const QString &output,
                const QString &result);
void noteUpload(const QString &output, const QString &result);
void showReportIfAny(QWidget *parent);

}  // namespace ZtoryRenderQueue
