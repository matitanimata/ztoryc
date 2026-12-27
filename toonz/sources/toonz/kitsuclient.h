#pragma once

//============================================================================
// KitsuClient — minimal async client for a Kitsu (CGWire / Zou) server.
//
// Phase 1 (M5): JWT login + pull of the open projects and task statuses, plus
// the mapping from Kitsu task statuses onto Ztoryc's internal TaskStatus enum.
// Pushing the shot list and render-upload / status sync land in later phases.
//
// Deployment-agnostic by design: a single base URL (local docker, LAN, tunnel
// or CGWire hosted) chosen by the user. URL + credentials persist in QSettings
// under the "Ztoryc/Kitsu" group, so the same build talks to any instance.
//
// Dual URL (local/remote): the base URL above is the *primary* address used for
// login and every light API call (it may be a Cloudflare tunnel or CGWire host,
// reachable from anywhere). An optional *local* URL points at the SAME instance
// over the LAN; when set and reachable it carries the heavy preview upload —
// bypassing the remote proxy's body-size cap (e.g. Cloudflare's 100 MB) and its
// latency. The JWT is instance-wide, so it validates on either address. When the
// local URL is empty or unreachable, uploads fall back to the primary URL.
//============================================================================

#include "ztorymodel.h"  // TaskStatus

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QVector>
#include <QMap>
#include <QHash>
#include <QJsonObject>
#include <QSet>
#include <QPair>

#include <functional>
#include <utility>

class QNetworkAccessManager;
class QNetworkReply;
class QNetworkRequest;

//----------------------------------------------------------------------------
// A Kitsu project as returned by /api/data/projects/open. Note: the numeric-
// looking fields (fps / ratio / resolution) are *strings* on the wire — keep
// them verbatim rather than coercing to numbers.
//----------------------------------------------------------------------------
struct KitsuProject {
  QString id;
  QString name;
  QString code;
  QString fps;
  QString ratio;
  QString resolution;
  QString productionType;   // tvshow / short / featurefilm
  QString productionStyle;  // 2d / 3d / 2d3d
  bool isTvshow() const { return productionType == "tvshow"; }
};

//----------------------------------------------------------------------------
// One episode of a tvshow (/api/data/projects/<id>/episodes).
// A Ztoryc project maps to ONE episode, not to the whole show: a school's
// season is a single Kitsu project holding six episodes, and each episode is its
// own Ztoryc project. Binding to the project alone would make every episode's
// shots show up in every tracker.
//----------------------------------------------------------------------------
struct KitsuEpisode {
  QString id;
  QString name;
  QString projectId;  // the tvshow it belongs to
};

//----------------------------------------------------------------------------
// One line of a shot's BREAKDOWN — Kitsu calls it «casting» and stores it in
// entity_link (entity_in = shot, entity_out = asset).
// Flat on purpose, with the shot id inside each entry: the bulk endpoint hands
// back a map shot -> entries, and flattening it here keeps the caller from
// having to walk two levels.
//----------------------------------------------------------------------------
struct KitsuCastingEntry {
  QString kitsuShotId;
  QString kitsuAssetId;
  QString assetName;
  QString assetType;      // asset_type_name — arrives with the casting
  int     nbOccurrences = 1;
  QString label;          // free label (seen in the wild: "animate")
};

// The WHOLE breakdown of one shot, to write on Kitsu: its PUT replaces the
// shot's casting, so a missing line is a line removed.
struct KitsuCastingPush {
  QString                    kitsuShotId;
  QVector<KitsuCastingEntry> entries;  // kitsuAssetId, nbOccurrences, label
};

//----------------------------------------------------------------------------
// A Kitsu task status (/api/data/task-status). The semantic flags drive the
// mapping onto Ztoryc's enum, so a renamed pipeline still maps sanely without
// depending on display names.
//----------------------------------------------------------------------------
struct KitsuTaskStatus {
  QString id;
  QString name;
  QString shortName;
  QString color;
  bool    isDone            = false;
  bool    isRetake          = false;
  bool    isFeedbackRequest = false;
  bool    isDefault         = false;
};

//----------------------------------------------------------------------------
// A shot or asset whose task list changed in Ztoryc (another workflow, another
// asset type): `keep` are the task types it has now. Its other tasks on Kitsu
// are left over from before.
struct KitsuStaleQuery {
  QString     kitsuId;  // shot or asset id on Kitsu
  QString     label;    // shown in the list
  QStringList keep;     // Ztoryc task-type names of the new workflow / type
};

// One task left on Kitsu by the previous workflow or asset type.
struct KitsuStaleTask {
  QString id;
  QString entity;    // shot / asset label
  QString taskType;  // Kitsu task-type name
  // Someone worked on it: a status other than the default, a comment (a
  // preview always comes with one), a start date or assignees. Deleting it
  // loses that.
  bool    touched = false;
};

//----------------------------------------------------------------------------
// One shot to push up to Kitsu (push-only: Ztoryc is authoritative on the shot
// list, so we never pull shots back).
//----------------------------------------------------------------------------
struct KitsuShotPush {
  QString seq;          // sequence name, e.g. "SQ010"
  QString name;         // shot name,     e.g. "SH010"
  QString kitsuShotId;  // if known, update THAT shot (rename-proof) instead of by name
  QString description;  // the first panel's Action; empty = Kitsu's is left alone
  QString descriptionSynced;  // what Ztoryc last sent: Kitsu's text differs = changed there
  int     nbFrames = 0;
  int     frameIn  = 1;
  int     frameOut = 0;
};

// One production asset synced with Kitsu. Bidirectional: new assets are pushed
// up (create), and assets authored in Kitsu are pulled down to import. type is a
// canonical asset type (Character/Prop/FX/Environment) matched to a Kitsu
// asset-type by name; kitsuAssetId links the two rename-proof once known.
struct KitsuAsset {
  QString type;
  QString name;
  QString kitsuAssetId;  // non-empty → it already exists in Kitsu
  bool    mainPack = false;  // pulled for an episode, but in the Main Pack
};

// A Kitsu person (team member). name is the display name (full_name); id is the
// Kitsu person id used to resolve task assignees.
struct KitsuPerson {
  QString id;
  QString name;
};

// One shot-task whose status we push up to Kitsu (Phase 3b). taskType must match
// a Kitsu task-type name (for_entity = Shot).
struct KitsuTaskPush {
  QString     seq;
  QString     shot;
  QString     taskType;
  TaskStatus  status = TaskStatus::Todo;
  QStringList assignees;  // Ztoryc assignee names to add (add-only) in Kitsu
  // The shot's Kitsu id when Ztoryc knows it. Preferred over seq+name, which is
  // ambiguous in a tvshow: every episode can have its own "SQ01".
  QString     kitsuShotId;
  // A task of the shot's workflow that nobody has touched in Ztoryc yet: make
  // sure it EXISTS in Kitsu, but never push a status for it — Ztoryc has no
  // opinion, and Kitsu may already know better.
  bool        createOnly = false;
  // The status Kitsu should have (the base): written only if it still has it.
  TaskStatus  expected = TaskStatus::Todo;
  QString     uuid;  // the project shot's, to move its base once written
  int         order = 0;  // 1-based position in the shot's workflow
  QDateTime   byHandAt;   // TaskState::byHandAt; cleared once compared
  // Newer than a status of Kitsu's that Ztoryc does not know: write over it.
  bool        overCustom = false;
};

// One asset-task whose status we push up to Kitsu. The asset is resolved by
// type+name (as pushed by pushAssets); taskType must match a Kitsu task-type
// with for_entity = Asset. Mirrors KitsuTaskPush for the asset entity.
struct KitsuAssetTaskPush {
  QString     assetType;
  QString     assetName;
  QString     taskType;
  TaskStatus  status = TaskStatus::Todo;
  QStringList assignees;  // Ztoryc assignee names to add (add-only) in Kitsu
  // As in KitsuTaskPush: unchanged since the last sync → never given a status;
  // `expected` is the base Kitsu must still have.
  bool        createOnly = false;
  TaskStatus  expected   = TaskStatus::Todo;
  QString     uuid;  // the asset's, to move its base once written
  QDateTime   byHandAt;  // as in KitsuTaskPush
  bool        overCustom = false;
};

// Ztoryc: ONE status change to send to Kitsu, safely (2026-09-26): it is
// written only if Kitsu still has `from`, or changed it earlier than Ztoryc
// did by hand. kitsuEntityId is the shot's or the
// asset's Kitsu id.
struct KitsuTransition {
  int        entity = 0;  // 0 shot, 1 asset (as ZtoryTaskFlow::Entity)
  int        origin = 0;  // ZtoryTaskFlow::Origin: 1 = caused by the app
  QString    uuid, kitsuEntityId, taskType;
  TaskStatus from = TaskStatus::Todo, to = TaskStatus::Todo;
  QDateTime  byHandAt;  // as in KitsuTaskPush
};

// One shot-task status pulled DOWN from Kitsu (review sync). taskType is the
// Kitsu task-type name; the caller matches it onto its Ztoryc task by
// KitsuClient::normalizeTaskType().
struct KitsuPullEntry {
  QString     seq;
  QString     shot;
  QString     kitsuShotId;  // Kitsu shot id — robust link across renames
  QString     taskType;
  TaskStatus  status = TaskStatus::Todo;
  QStringList assignees;  // assignee display names read from Kitsu
};

// One asset-task status pulled DOWN from Kitsu (review sync). Mirrors
// KitsuPullEntry for the asset entity; the caller matches the asset by
// kitsuAssetId first, then type+name, and the task by normalizeTaskType().
struct KitsuAssetStatusEntry {
  QString     assetType;
  QString     assetName;
  QString     kitsuAssetId;  // Kitsu asset id — robust link across renames
  QString     taskType;
  TaskStatus  status = TaskStatus::Todo;
  QStringList assignees;  // assignee display names read from Kitsu
};

//----------------------------------------------------------------------------
// One per-shot preview movie to upload to a Kitsu task (Phase 4: upload-on-
// export). The task is resolved by kitsuShotId + taskType; uploading also sets
// the task status (default Wfa — "waiting for approval" after a board pass).
//----------------------------------------------------------------------------
struct KitsuPreviewUpload {
  QString    kitsuShotId;            // Kitsu shot id (entity) — required
  QString    uuid;                   // project-shot uuid (for local status mirror)
  QString    shot;                   // shot name, for progress / reporting
  QString    taskType = "Storyboard";
  QString    filePath;               // local movie file to upload
  TaskStatus status   = TaskStatus::Wfa;
};

//----------------------------------------------------------------------------
class KitsuClient : public QObject {
  Q_OBJECT
public:
  explicit KitsuClient(QObject *parent = nullptr);
  ~KitsuClient() override;

  // App-lifetime singleton: keeps the JWT session (and fetched projects/statuses)
  // alive across Connect-dialog opens, so the user stays logged in for the session.
  static KitsuClient *instance();

  // --- Safe push of single status changes (2026-09-26) -------------------
  // Queued and sent one at a time, with a state of their own: they cannot
  // disturb a full push, pull or upload running at the same moment. A change
  // is written only if the task on Kitsu still has the status it started
  // from; if Kitsu has moved on, the most recent wins (see transitionPushed).
  enum TransitionResult { TrPushed, TrAlreadyThere, TrConflict, TrNoTask,
                          TrFailed };
  void pushTransition(const KitsuTransition &t);
  // Push every status change made in Ztoryc as it happens. Off by default
  // (Franco, 2026-09-26); remembered in the settings.
  bool autoPushStatus() const { return m_autoPushStatus; }
  void setAutoPushForTest(bool on) { m_autoPushStatus = on; }  // not saved
  // Clips of the last upload that Kitsu did not take; the others are there.
  int uploadsNotSent() const { return m_uplNotSent.size(); }
  // Statuses changed on both sides where Ztoryc's was the most recent.
  int takeLocalWins() { return std::exchange(m_localWins, 0); }
  void setAutoPushStatus(bool on);
  // Uploads `filePath` as a preview on the entity's task (0 shot, 1 asset),
  // in a comment that sets `status` — the character's WFA with its preview
  // (2026-09-26). Same caches and state as the safe push, none shared with
  // the full push/pull/upload. Returns a token; the answer comes with
  // reviewPreviewUploaded(token, …).
  // `comment`: the comment's text; empty = the review one.
  // `keepServerStatus`: the comment carries the status the task has ON
  // KITSU (`status` is ignored) — Ztoryc reads «approved» and «done» both as
  // Done, and sending Done would turn an Approved into done. Kitsu also runs
  // its status automations at every comment, changed or not: if one of the
  // project's starts from the task's type and status, nothing is posted and
  // reviewPreviewSkipped(token, why) answers instead.
  int uploadReviewPreview(int entity, const QString &kitsuEntityId,
                          const QString &taskType, const QString &filePath,
                          TaskStatus status,
                          const QString &comment = QString(),
                          bool keepServerStatus  = false);
  // Makes the entity's cover the LATEST preview already on its `taskType`
  // task, skipping the comments whose text is `skipText` (the Sync's own
  // asset previews). For a rigged character: the render of the rig, which
  // the WFA uploaded (Franco, 2026-09-27). No comment is posted.
  // -> taskCoverSet(token, result, message)
  enum TaskCoverResult { CoverSet = 0, CoverNoPreview = 1, CoverFailed = 2 };
  int setCoverFromTaskPreview(int entity, const QString &kitsuEntityId,
                              const QString &taskType, const QString &skipText);

  // --- Config (persisted in QSettings, group "Ztoryc/Kitsu") -----------
  QString baseUrl() const { return m_baseUrl; }
  void    setBaseUrl(const QString &url);  // trailing slash trimmed
  // Optional LAN-direct address of the SAME Kitsu instance, used only for the
  // heavy preview upload. Empty = uploads use the primary URL (baseUrl).
  QString localUrl() const { return m_localUrl; }
  void    setLocalUrl(const QString &url);  // trailing slash trimmed
  QString email() const { return m_email; }
  void    setEmail(const QString &email) { m_email = email; }
  // Kept in memory for the session; only written to QSettings when the caller
  // passes savePassword=true to saveSettings() (convenient on a local box).
  // The user typed one: nothing to fetch from the keychain any more.
  void    setPassword(const QString &pwd) { m_password = pwd; m_passwordFetched = true; }

  // Pull the saved password out of the system keychain, once, and only when it
  // is about to be used.  Reading it at startup (which loadSettings() used to
  // do) made macOS put up its "Ztoryc wants to use your confidential
  // information" prompt on EVERY launch, even for someone who never opens
  // Kitsu — a password prompt with no visible reason, which is exactly how you
  // teach people to click through security dialogs.
  void    ensurePasswordLoaded();
  bool    hasSavedPassword() const { return m_passwordSaved; }

  void loadSettings();
  void saveSettings(bool savePassword);

  bool isLoggedIn() const { return !m_accessToken.isEmpty(); }
  // Test mode only (ZTORYC_SCENETEST=kitsuupload): a token taken outside the
  // app, so a fresh ad-hoc build never asks the keychain for the password.
  void useAccessTokenForTest(const QString &token) {
    m_accessToken = token;
    m_trCachesLoaded = false;
    m_revAutomationsProject.clear();
  }
  // Ztoryc: the server's task statuses are loaded. Without them every status
  // read from Kitsu would map to Todo — a Sync must not run (2026-09-27).
  bool hasTaskStatuses() const { return !m_statusById.isEmpty(); }

  // Role of the logged-in user (admin / manager / supervisor / user / …).
  QString userRole() const { return m_userRole; }
  // Only admin / manager may create or edit projects in Kitsu (server enforces
  // this too; we gate the UI so the user isn't offered a doomed action).
  bool canManageProjects() const {
    return m_userRole == "admin" || m_userRole == "manager";
  }

  // --- Async operations ------------------------------------------------
  void login();              // POST /api/auth/login        -> loginFinished()
  void fetchProjects();      // GET  /api/data/projects/open -> projectsFetched()
  void fetchTaskStatuses();  // GET  /api/data/task-status   -> taskStatusesFetched()
  // Episodes of every tvshow in the last fetchProjects() result, one GET each,
  // emitted as a single episodesFetched() once they are all in — so the caller
  // builds its list once instead of redrawing per reply. Emits immediately with
  // an empty map when there is no tvshow to ask about.
  void fetchEpisodes();      // GET  /api/data/projects/<id>/episodes

  // Login, then on success fetch projects + task statuses in one shot.
  void connectAndSync();

  // Create a new project from the given fields (id ignored) -> projectCreated().
  void createProject(const KitsuProject &p);
  // Push field updates onto an existing project -> projectUpdated().
  void updateProject(const QString &id, const KitsuProject &p);

  // Push-only shot sync (Ztoryc -> Kitsu). Ensures the episode (tvshow) and the
  // sequences exist, then upserts each shot by name. -> shotsPushed().
  // renameExisting: also send the name of shots that already exist in Kitsu
  // (storyboard not locked yet: Ztoryc is the authority on names).
  // removedShotIds: Kitsu shots of ours that left the storyboard (the
  // tracker remembers them). With renameExisting they are deleted when they
  // hold no work, cancelled and renamed «_removed» when they do.
  void pushShots(const QString &projectId, const QString &episodeName,
                 bool tvshow, const QVector<KitsuShotPush> &shots,
                 bool renameExisting = false,
                 const QStringList &removedShotIds = QStringList(),
                 const QString &episodeId = QString());

  // Push-only task + status sync (Phase 3b): ensure each task exists on its shot
  // and set its status to match Ztoryc. Requires task statuses already fetched.
  // -> tasksPushed().
  void pushTasks(const QString &projectId, const QVector<KitsuTaskPush> &tasks);

  // Pull task statuses DOWN from Kitsu (review sync: Kitsu is authoritative on
  // WFA→Done/Retake). -> statusesPulled().
  // `episodeId` restricts the pull to one episode of a tvshow. Empty (the
  // default) keeps the old whole-project behaviour, which is right for
  // productions that have no episodes at all.
  void pullStatuses(const QString &projectId,
                    const QString &episodeId = QString());
  // Pull the BREAKDOWN (Kitsu «casting») of every shot, in ONE call: the bulk
  // endpoint returns a map shot -> assets. With an episode bound it asks only
  // for that episode's sequences. -> breakdownPulled()
  void pullBreakdown(const QString &projectId,
                     const QString &episodeId = QString());
  // Writes each shot's whole breakdown, one PUT per shot, one after the
  // other. A shot that fails does not stop the others. -> castingPushed()
  void pushCasting(const QString &projectId,
                   const QVector<KitsuCastingPush> &shots);

  // Bidirectional asset sync. pushAssets creates the assets missing in Kitsu
  // (upsert by type+name, resolving each canonical type onto a Kitsu asset-type)
  // -> assetsPushed(). pullAssets fetches the project's assets so ones authored
  // in Kitsu can be imported into the tracker -> assetsPulled().
  // episodeId: on a series, the episode the NEW assets are created in. Empty
  // = no episode, which on a tvshow means the Main Pack — shared by every
  // episode, so every episode's Sync pulls it in.
  void pushAssets(const QString &projectId, const QVector<KitsuAsset> &assets,
                  const QString &episodeId = QString());
  // `episodeId` restricts the pull to the assets of one episode of a tvshow.
  // Assets with no episode are the show's and always come through.
  void pullAssets(const QString &projectId,
                  const QString &episodeId = QString());

  // Pull asset TASK statuses DOWN from Kitsu (review sync; mirror of
  // pullStatuses for the asset entity). -> assetStatusesPulled().
  void pullAssetStatuses(const QString &projectId,
                         const QString &episodeId = QString());

  // Pull the project's TEAM (its Kitsu persons) down into the roster used by the
  // assignee picker. -> teamPulled().
  void pullTeam(const QString &projectId);

  // Push asset TASK statuses (mirror of pushTasks for the asset entity): ensure
  // each task exists on its asset and set its status. Chained after pushAssets so
  // the asset entities already exist. -> assetTasksPushed().
  void pushAssetTasks(const QString &projectId,
                      const QVector<KitsuAssetTaskPush> &tasks);

  // Build the asset-task push list from the model: each asset × the ordered
  // task types of its (custom) asset type, with the current status.
  static QVector<KitsuAssetTaskPush> buildAssetTasksFromModel();

  // Build the asset push list from the project's assets (ZtoryModel::assets()).
  static QVector<KitsuAsset> buildAssetsFromModel();

  // Upload per-shot preview movies (Phase 4). For each entry: post a comment
  // that sets the task status, attach a preview to it, then upload the movie
  // file (multipart). Requires task statuses already fetched. -> previewsUploaded().
  // Does nothing while another upload is running: ask isUploading() first.
  void uploadPreviews(const QString &projectId,
                      const QVector<KitsuPreviewUpload> &uploads);
  bool isUploading() const { return m_uplBusy; }

  // Match the movie files in `dir` to the project shots (by shot label) and to a
  // task (by the {TASK} short code in the file name, limited to the shot's
  // technique; defaults to Storyboard). Reads ZtoryModel::projectShots(). Shared
  // by the Connect dialog and the post-export auto-upload. outUnmatched/outNoId
  // report files with no matching shot / matched shots not yet pushed to Kitsu.
  // Ztoryc: the local mirror of one clip upload, written once Kitsu has taken
  // the status. A raw write, not a transition (it must not
  // be pushed back). True = changed; the caller saves.
  static bool mirrorUploadStatus(const KitsuPreviewUpload &u, TaskStatus status);
  static QVector<KitsuPreviewUpload> buildUploadsFromFolder(const QString &dir,
                                                            int &outUnmatched,
                                                            int &outNoId);
  // The same matching for files picked one by one (the tracker's «Upload
  // shot previews», Franco 2026-11-25: a render already made, not a folder).
  static QVector<KitsuPreviewUpload> buildUploadsFromFiles(
      const QStringList &files, int &outUnmatched, int &outNoId);

  // Build the shot + task push lists from the project's shots (ZtoryModel::
  // projectShots()), padding frame ranges by `handles`. Shared by the Connect
  // dialog and the Production Tracker's Project tab. outTasks gets the per-task
  // statuses to push after the shots; outSkipped counts label-less shots.
  static QVector<KitsuShotPush> buildShotPushFromProject(
      int handles, QVector<KitsuTaskPush> &outTasks, int &outSkipped);

  // Canonical lowercased task-type key (handles Ztoryc↔Kitsu name aliases
  // Render↔Rendering, VFX↔FX) so push and pull match the same tasks.
  static QString normalizeTaskType(const QString &name);
  // Tasks the last pushTasks() created on Kitsu.
  int lastTasksCreated() const { return m_tasksCreated; }

  // Tasks of these shots (or assets) whose type is no longer theirs ->
  // staleTasksFetched(). Changes nothing on the server.
  void fetchStaleTasks(bool isAsset, const QVector<KitsuStaleQuery> &queries);
  // DELETE each task, with its comments and previews -> tasksDeleted().
  void deleteTasks(const QStringList &taskIds);

  QVector<KitsuProject>    projects() const { return m_projects; }
  QVector<KitsuTaskStatus> taskStatuses() const { return m_taskStatuses; }
  // Episodes of a tvshow, from the last fetchEpisodes(). Empty for a project
  // that has none (or that was never asked about).
  QVector<KitsuEpisode>    episodes(const QString &projectId) const {
    return m_episodes.value(projectId);
  }

  // Map a fetched Kitsu status id onto Ztoryc's enum (valid after statuses are
  // fetched). Unknown ids fall back to Todo.
  TaskStatus toZtoryStatus(const QString &kitsuStatusId) const;

  // Name / flag-based mapping used to build the per-id table. Static so it can
  // be unit-reasoned about without a live client.
  static TaskStatus mapStatus(const KitsuTaskStatus &s);

signals:
  void loginFinished(bool ok, const QString &message);
  void projectsFetched(const QVector<KitsuProject> &projects);
  // Keyed by project id; only tvshow projects appear.
  void episodesFetched(const QMap<QString, QVector<KitsuEpisode>> &episodes);
  void breakdownPulled(bool ok, const QVector<KitsuCastingEntry> &entries,
                       const QString &message);
  // `written`: the Kitsu ids of the shots whose breakdown Kitsu now has.
  // ok is false if at least one shot failed; message says the first error.
  void castingPushed(bool ok, const QStringList &written,
                     const QString &message);
  void castingProgress(int done, int total);  // after each shot's PUT
  void taskStatusesFetched(const QVector<KitsuTaskStatus> &statuses);
  void projectCreated(bool ok, const KitsuProject &project, const QString &message);
  void projectUpdated(bool ok, const QString &message);
  void shotsPushProgress(const QString &message);
  // Resolved Kitsu shot ids per "seq\nlabel" key — lets the caller record them so
  // later syncs are rename-proof. Emitted just before shotsPushed.
  void shotIdsResolved(const QHash<QString, QString> &byKey);
  // The descriptions this push wrote on Kitsu, per "seq\nlabel": the tracker
  // keeps them as the base of the next Sync. Emitted just before shotsPushed.
  void shotDescriptionsSent(const QHash<QString, QString> &byKey);
  // The removed shots this push has dealt with: the tracker forgets them.
  void removedShotsHandled(const QStringList &ids);
  // The episode the shot push found or created on Kitsu, by id. A project that
  // named its episode but was never bound to its id (a show with no episodes
  // at link time) records it from here — without, every pull of that project
  // keeps reading ALL the show's episodes.
  void episodeResolved(const QString &projectId, const QString &episodeId,
                       const QString &episodeName);
  void shotsPushed(bool ok, int created, int updated, const QString &message);
  void tasksPushed(bool ok, int statusesSet, const QString &message);
  // Workflow task types that could not reach Kitsu because the server has no
  // Shot task type with that name. Emitted just before tasksPushed.
  void taskTypesMissing(const QStringList &names);
  void assetTasksPushed(bool ok, int statusesSet, const QString &message);
  void statusesPulled(bool ok, const QVector<KitsuPullEntry> &entries,
                      const QString &message);
  // Resolved Kitsu asset ids per "type\nname" key — lets the caller store them so
  // later syncs are rename-proof. Emitted just before assetsPushed.
  void assetIdsResolved(const QHash<QString, QString> &byKey);
  void assetsPushed(bool ok, int created, int updated, const QString &message);
  // Assets NOT pushed because Kitsu has no asset type with their type's name,
  // one "Type: name, name…" line per missing type. Emitted just before
  // assetsPushed, only when something was skipped.
  void assetsSkipped(const QStringList &linesByMissingType);
  // Created on Kitsu but still in the Main Pack: the episode could not be set.
  void assetsLeftInMainPack(const QStringList &names);
  // Assets Kitsu refused to create or to move to their new type; the rest of
  // the push went on.
  void assetsRefused(const QStringList &namesAndReasons);
  // Emitted just before assetsPulled, on a series bound to an episode: the
  // Kitsu ids of the assets that now belong to ANOTHER episode. The pull
  // leaves them out; the Sync uses this to offer to take them out of the
  // tracker too (it only ever adds otherwise).
  void assetsInOtherEpisodes(const QStringList &kitsuAssetIds);
  void assetsPulled(bool ok, const QVector<KitsuAsset> &assets,
                    const QString &message);
  void assetStatusesPulled(bool ok,
                           const QVector<KitsuAssetStatusEntry> &entries,
                           const QString &message);
  void teamPulled(bool ok, const QVector<KitsuPerson> &persons,
                  const QString &message);
  void previewsUploaded(bool ok, int uploaded, const QString &message);
  // Before each clip goes up: `index` is 0-based in the queue of `total`.
  void previewUploadProgress(int index, int total, const QString &shot);
  // One queued status change was handled. result: TransitionResult;
  // serverStatus: the TaskStatus Kitsu had (meaningful for TrConflict).
  void reviewPreviewUploaded(int token, bool ok, const QString &message);
  // The file of an uploadReviewPreview going up: bytes sent of `total`.
  void reviewPreviewProgress(int token, qint64 sent, qint64 total);
  void reviewPreviewSkipped(int token, const QString &why);
  void taskCoverSet(int token, int result, const QString &message);
  // Asset task statuses changed in Ztoryc but not sent: their task type is
  // not linked to the asset type on Kitsu (which hides such tasks).
  void assetTasksUnlinked(int count);
  // Asset task types Kitsu does not have and refused to create.
  void assetTaskTypesMissing(const QStringList &names);
  void transitionPushed(int entity, const QString &uuid,
                        const QString &taskType, int result, int serverStatus,
                        const QString &message);
  void networkError(const QString &message);
  void staleTasksFetched(bool ok, const QVector<KitsuStaleTask> &tasks,
                         const QString &message);
  void tasksDeleted(int deleted, const QStringList &failures);

private:
  void staleLoadTypes();
  void staleLoadStatuses();
  void staleNext();
  void deleteNext();
  QVector<KitsuStaleQuery> m_stQueue;
  QVector<KitsuStaleTask>  m_stOut;
  QHash<QString, QString>  m_stTypeName;  // task-type id -> name
  QSet<QString>            m_stDefault;   // default status ids
  bool                     m_stAsset = false;
  int                      m_stIdx   = 0;
  bool                     m_stBusy  = false;
  QStringList              m_delIds, m_delFail;
  int                      m_delIdx = 0, m_delDone = 0;
  bool                     m_delBusy = false;
  void onLoginReply(QNetworkReply *reply);
  void onProjectsReply(QNetworkReply *reply);
  void onTaskStatusesReply(QNetworkReply *reply);
  // Serialise a KitsuProject into the JSON body POST/PUT expect.
  QByteArray projectBody(const KitsuProject &p) const;
  static KitsuProject parseProject(const class QJsonObject &o);

  // --- Shot push state machine (all steps are sequential async) --------
  // base defaults to m_baseUrl; the preview-upload machine passes uploadBase()
  // so only that traffic is routed to the (optional) LAN-direct endpoint.
  QNetworkRequest authGet(const QString &path,
                          const QString &base = QString()) const;
  QNetworkReply  *authPost(const QString &path, const QByteArray &body,
                           const QString &base = QString());
  QNetworkReply  *authPut(const QString &path, const QByteArray &body,
                          const QString &base = QString());
  // Base URL the current preview upload uses: the local endpoint if it was
  // resolved reachable at the start of uploadPreviews(), else the primary URL.
  // Ztoryc: where uploadReviewPreview sends the FILE — the local address
  // when it answered the last probe, else empty (= the public one).
  QString m_revUploadBase;
  void revProbeLocal(std::function<void()> then);
  QString uploadBase() const {
    return m_uploadBase.isEmpty() ? m_baseUrl : m_uploadBase;
  }
  void pushEnsureEpisode();
  void pushLoadSequences();
  void pushLoadShots();
  // Corpo del PUT/POST con il 'data' di Kitsu preservato: Zou SOSTITUISCE
  // l'intero campo, quindi senza fondere si cancellano i metadati che
  // vivono solo la' (spoglio, categorie, note del produttore).
  QJsonObject pushBodyFor(const KitsuShotPush &sh, const QString &shotId) const;
  void pushProcessNext();
  void pushPlanRenames();
  void pushNextRemoved();
  void pushRetireRemoved(const QString &id, bool cancel);
  void pushRemovedDone(const QString &id);
  void pushForgetShot(const QString &id);
  QString pushFreeName(const QString &seqId, const QString &base) const;
  void pushNextRename();
  void pushFail(const QString &message);

  QString m_pushProjectId;
  QString m_pushEpisodeName;
  QString m_pushEpisodeId;
  bool    m_pushTvshow = false;
  QVector<KitsuShotPush>     m_pushQueue;
  QHash<QString, QString>    m_pushSeqIds;   // seqName  -> sequence id
  QHash<QString, QString>    m_pushShotIds;  // "seqId/shotName" -> shot id
  QHash<QString, QJsonObject> m_pushShotData;  // shot id -> data gia' su Kitsu
  QHash<QString, QString>    m_pushShotDesc;  // shot id -> its description on Kitsu now
  // "seq\nlabel" -> the description now on Kitsu that Ztoryc wrote (or found
  // equal to its own): the new base. Filled while the bodies are built.
  mutable QHash<QString, QString> m_pushDescSent;
  QHash<QString, QString>    m_pushShotSeq;  // shot id -> sequence id, whole project
  QHash<QString, QString>    m_pushShotName; // shot id -> its name on Kitsu now
  QVector<QPair<QString, QString>> m_pushRenamePlan;  // shot id -> name, before the push
  int m_pushRenameIndex = 0;
  QStringList m_pushRemoved, m_pushRemovedDone;
  int m_pushRemovedIndex = 0;
  QHash<QString, QString>    m_pushResolved; // "seq\nlabel" -> resolved kitsu shot id
  int m_pushIndex   = 0;
  bool m_pushRenames = false;
  QSet<QString> m_pushRenameRetried;  // shot ids already sent to the back once
  int m_pushCreated = 0;
  int m_pushUpdated = 0;

  // --- Task + status push (Phase 3b) -----------------------------------
  void taskLoadTaskTypes();
  void taskCreateTypeNext();    // create the workflow types Kitsu lacks
  void taskLoadProject();       // which task types the project already shows
  void taskAddTypeNext();       // add the used ones it doesn't show yet
  void taskLoadSequences();
  void taskCreateMissingNext(); // create THIS push's missing tasks, one by one
  QString taskShotIdFor(const KitsuTaskPush &t) const;
  QByteArray newTaskBody(const QString &projectId, const QString &entityId,
                         const QString &ttId) const;
  void taskLoadShots();
  void taskLoadProjectTasks();
  void taskApplyNext();
  void taskFail(const QString &message);
  QString statusIdFor(TaskStatus s) const;
  // Map a Ztoryc task-type name onto a Kitsu Shot task-type id, case-insensitively
  // and with name aliases (Render→Rendering, VFX→FX). Empty if Kitsu has no match.
  QString resolveTaskTypeId(const QString &ztorycName) const;

  QString m_taskProjectId;
  QVector<KitsuTaskPush>   m_taskQueue;
  QHash<QString, QString>  m_ttIdByName;     // Kitsu Shot task-type name -> id
  QHash<QString, QString>  m_taskSeqIds;     // seq name -> sequence id
  QHash<QString, QString>  m_taskShotIds;    // "seqId/shotName" -> shot id
  QHash<QString, QString>  m_taskIdByKey;    // "shotId/ttId" -> task id
  QHash<QString, QString>  m_taskStatusByKey; // "shotId/ttId" -> current status id
  QHash<QString, QSet<QString>> m_taskAssigneesByKey; // "shotId/ttId" -> person ids
  QHash<int, QString>      m_statusIdByZ;    // TaskStatus (int) -> Kitsu status id
  QVector<QString>         m_ttCreateQueue;  // task-type ids used by this push
  QHash<QString, int>      m_ttPriorityById; // task-type id -> its priority
  QSet<QString>            m_projectTtIds;   // task types the project shows
  QVector<QString>         m_ttAddQueue;     // used types to add to the project
  int m_ttAddIdx = 0;
  QVector<int>             m_taskCreateList; // m_taskQueue indices to create
  QStringList              m_taskMissingTypes; // workflow types Kitsu lacks
  QHash<QString, int>      m_taskMissingOrder; // their position in the workflow
  int m_ttNewIdx = 0;
  int m_taskCreateIdx = 0;
  int m_tasksCreated  = 0;
  int m_taskApplyIdx  = 0;
  int m_taskStatusesSet = 0;
  int m_taskUnchanged   = 0;  // already at target status -> skipped

  // --- Pull statuses (review sync) -------------------------------------
  void pullLoadSequences();
  void pullLoadShots();
  void pullLoadTaskTypes();
  void pullLoadTasks();
  void pullFail(const QString &message);

  QString m_pullProjectId;
  // When set, the pull is restricted to this episode: a tvshow holds every
  // episode's shots in one project, so without it a six-episode show drops all
  // six episodes' shots into whichever tracker asked.
  QString m_pullEpisodeId;
  QHash<QString, QString> m_pullSeqName;     // sequence id   -> name
  QHash<QString, QString> m_pullShotSeq;     // shot id       -> sequence name
  QHash<QString, QString> m_pullShotName;    // shot id       -> shot name
  QHash<QString, QString> m_pullTtName;      // task-type id  -> Kitsu name

  // --- Asset sync (bidirectional) — sequential async ---------------------
  void asPushLoadTypes();    // GET /api/data/asset-types
  void asPushLoadAssets();   // GET /api/data/projects/<pid>/assets (existing)
  void asPushProcessNext();
  void asPushFail(const QString &message);
  void asPullLoadTypes();
  void asPullLoadAssets();
  void asPullFail(const QString &message);

  QString m_asProjectId;
  QString m_asEpisodeId;  // episode the pushed NEW assets are created in
  QVector<KitsuAsset>     m_asQueue;
  QHash<QString, QString> m_asTypeIdByName;  // asset-type name(lower) -> id (push)
  QHash<QString, QString> m_asTypeNameById;  // id -> asset-type name    (pull)
  QHash<QString, QString> m_asExisting;      // "typeId/name(lower)" -> asset id
  QHash<QString, QString> m_asTypeOfId;      // asset id -> its Kitsu type id
  int m_asRetyped = 0;  // linked assets whose type changed in Ztoryc
  QHash<QString, QString> m_asResolved;      // "type\nname" -> kitsu asset id
  int m_asIndex   = 0;
  int m_asCreated = 0;
  int m_asUpdated = 0;
  QMap<QString, QStringList> m_asSkipped;    // missing type -> asset names
  QStringList m_asNotMoved;  // created, but left in the Main Pack
  QStringList m_asRefused;   // «name: reason», refused by Kitsu and left out

  // Asset-task push pipeline (mirror of the shot task pipeline for assets).
  void atLoadTaskTypes();    // GET /api/data/task-types (for_entity = Asset)
  void atCreateNext();       // create the missing tasks of THESE assets, one by one
  void atLoadAssetTypes();   // GET /api/data/asset-types (name -> id)
  void atCreateTypeNext();   // create the asset task types Kitsu lacks
  void atLinkTypeNext();     // link the new ones to the asset types using them
  void atLoadProject();      // which task types the project already shows
  void atAddTypeNext();      // add the used ones it doesn't show yet
  void atLoadAssets();       // GET project assets ("typeId/name" -> asset id)
  void atLoadTasks();        // GET project tasks ("assetId/ttId" -> task id)
  void atApplyNext();        // set each task status via a comment
  void atFail(const QString &message);

  QString m_atProjectId;
  QVector<KitsuAssetTaskPush> m_atQueue;
  QHash<QString, QString> m_atTtIdByName;       // Asset task-type name(lower) -> id
  QHash<QString, QString> m_atAssetTypeIdByName;// asset-type name(lower) -> id
  QHash<QString, QString> m_atAssetIds;         // "typeId/name(lower)" -> asset id
  QHash<QString, QString> m_atTaskIdByKey;      // "assetId/ttId" -> task id
  QHash<QString, QString> m_atStatusByKey;      // "assetId/ttId" -> current status id
  QHash<QString, QSet<QString>> m_atAssigneesByKey; // "assetId/ttId" -> person ids
  QVector<int>            m_atCreateList;       // m_atQueue indexes whose task is missing
  QStringList             m_atMissingTypes;     // task types Kitsu lacks / refused
  QHash<QString, int>     m_atMissingOrder;     // their position in the pipeline
  QHash<QString, int>     m_atTtPriority;       // task-type id -> its priority
  QHash<QString, QString> m_atNewTypeIds;       // created: id -> Ztoryc name
  QStringList             m_atLinkQueue;        // asset type names to link
  QVector<QString>        m_atTtAddQueue;       // used types to add to the project
  int m_atTtNewIdx = 0, m_atLinkIdx = 0, m_atTtAddIdx = 0;
  int m_atCreateIdx    = 0;
  int m_atApplyIdx     = 0;
  int m_atStatusesSet  = 0;
  int m_atUnchanged    = 0;  // already at target status -> skipped

  // --- Asset-task status pull (review sync; mirror of the shot pull) ------
  void apLoadTypes();      // GET /api/data/asset-types (id -> name)
  void apLoadAssets();     // GET project assets (id -> name/type)
  void apLoadTaskTypes();  // GET /api/data/task-types (for_entity = Asset)
  void apLoadTasks();      // GET project tasks -> build entries
  void apFail(const QString &message);

  QString m_apProjectId;
  QHash<QString, QString> m_apAssetTypeName;  // asset-type id -> name
  QHash<QString, QString> m_apAssetName;      // asset id      -> name
  QHash<QString, QString> m_apAssetType;      // asset id      -> asset-type name
  // Ztoryc: the task types Kitsu LINKS to each asset type (asset-type name,
  // lower case -> task-type ids), from «task_types» of /api/data/asset-types.
  // Kitsu's own interface hides a task whose type is not linked to its
  // asset's type; Ztoryc must ignore it too (2026-09-27).
  QHash<QString, QSet<QString>> m_assetTypeTaskTypes;
  void readAssetTypeLinks(const QJsonObject &assetType);
  bool taskTypeLinked(const QString &assetTypeName,
                      const QString &taskTypeId) const;
  QHash<QString, QString> m_apTtName;         // task-type id  -> Kitsu name (Asset)

  // --- Team / assignees (persons) — shared by pulls and the assign pass ---
  // GET /api/data/persons (id<->name maps) then GET the project (team person
  // ids into m_teamPersonIds), then run `next`. The team set is what the assign
  // pass is allowed to touch, so Ztoryc never assigns anyone outside the team.
  void loadRosterThen(const QString &projectId, std::function<void()> next);
  void teamFail(const QString &message);
  // Assign each (taskId, personId) in m_assignQueue sequentially (add-only),
  // then invoke m_assignOnDone. Kitsu route: PUT /actions/tasks/<id>/assign.
  void assignRun();

  QString m_teamProjectId;
  QHash<QString, QString> m_personNameById;   // person id     -> display name (all)
  QHash<QString, QString> m_personIdByName;   // name(lower)   -> person id  (all)
  // Why the persons list failed, when it did. Kept so the team pull can report
  // the real cause instead of guessing at one.
  QString m_rosterError;
  // Episode the current asset pull is scoped to (empty = whole project).
  // Shared by both asset chains, which is why it isn't one of their m_as*/m_ap*
  // fields: they must answer the same question the same way.
  QString m_entityEpisodeId;
  // True when this Kitsu entity belongs in the bound episode: its own episode,
  // or no episode at all (a shared asset from the show's library).
  bool episodeScoped(const class QJsonObject &entity) const;
  QSet<QString>           m_teamPersonIds;    // project team person ids (assignable)
  QVector<QPair<QString, QString>> m_assignQueue;  // (taskId, personId) to add
  int m_assignIdx = 0;
  std::function<void()> m_assignOnDone;

  // --- Preview upload (Phase 4) — sequential async, 3 steps per entry ----
  // Resolve which base URL the upload uses (local if reachable, else primary),
  // then kick off the upload machine.
  void uplProbeLocalThenRun();
  void rebuildStatusIdByZ();  // m_statusIdByZ from m_taskStatuses
  void parseShotTaskTypes(const QByteArray &body);  // → m_ttIdByName

  // Safe push state — separate from every other machine on purpose.
  QList<KitsuTransition>  m_trQueue;
  bool                    m_trBusy = false;
  bool                    m_trCachesLoaded = false;
  QHash<QString, QString> m_trTaskTypeId;   // normalized name -> id
  QHash<QString, TaskStatus> m_trStatusById; // Kitsu status id -> TaskStatus
  QHash<int, QString>     m_trStatusIdByZ;  // TaskStatus -> canonical id
  bool                    m_autoPushStatus = false;
  int                     m_revToken = 0;
  // The project's status automations that are not archived, as
  // «taskTypeId|statusId» of what starts them; read once per login and
  // project (/api/data/projects/<id> + /api/data/status-automations).
  QSet<QString>           m_revAutomations;
  QString                 m_revAutomationsProject;  // empty = not loaded
  void revLoadAutomations(std::function<void()> onDone,
                          std::function<void(const QString &)> onFail);
  void trNext();
  // Loads the safe push's caches, then calls onDone (or onFail).
  void trLoadCaches(std::function<void()> onDone,
                    std::function<void(const QString &)> onFail);
  // The task-type key: entity kind + normalized name. Kitsu can have a
  // «Rigging» for shots AND one for assets; by name alone they collide.
  static QString trTypeKey(int entity, const QString &taskType);
  // True if `statusId` is one of the six pipeline statuses (or empty). A
  // custom Kitsu status (On Hold, neutral…) has no Ztoryc equivalent and
  // must not be overwritten by a push.
  bool isPipelineStatusId(const QString &statusId) const;
  // POSTs a file to /api/pictures/preview-files/<id> (the upload step shared
  // by the clip upload and the review preview).
  QNetworkReply *postPreviewFile(const QString &previewFileId,
                                 const QString &filePath,
                                 const QString &base);
  // After an upload whose answer did not come (504 from the proxy, our own
  // time limit): asks Kitsu every 10 s, up to 10 minutes, whether the preview
  // got there anyway. `done(true)` when it is ready, `done(false, why)` when
  // Kitsu says broken or never says ready.
  void waitPreviewReady(const QString &previewFileId, const QString &base,
                        std::function<void(bool, const QString &)> done,
                        int looks = 60);
  void trCheckTask();
  void trPost(const QString &taskId, TaskStatus cur);
  // A task changed on both sides: was the change made in Ztoryc at `localAt`
  // later than the one that gave it its status on Kitsu? If Kitsu refuses to
  // say, no. `fail` only when Kitsu cannot be reached.
  void isLocalNewer(const QString &taskId, const QDateTime &localAt,
                    std::function<void(bool)> done,
                    std::function<void(const QString &)> fail);
  int m_localWins = 0;  // since the last takeLocalWins()
  void trFinish(TransitionResult r, TaskStatus server, const QString &msg);
  void onTaskTransition(int entity, const QString &uuid,
                        const QString &taskType, int from, int to, int origin);
  void uplLoadTaskTypes();
  void uplEnsureTasks();  // create the missing task of each uploaded shot
  void uplLoadTasks();
  void uplProcessNext();
  void uplPostComment(const QString &taskId, const QString &statusId,
                      const QString &filePath, const QString &shot);
  void uplAddPreview(const QString &taskId, const QString &commentId,
                     const QString &filePath, const QString &shot);
  void uplUploadFile(const QString &previewFileId, const QString &filePath);
  // `failure`: why the upload is thought lost; the batch stops there, unless
  // the clip turns out to be broken.
  void uplCheckClip(const QString &previewFileId, const QString &failure,
                    bool waited = false);
  void uplTakeBack(const QString &why, bool stop);
  void uplMirrorStatus();
  void uplSetMainPreview(const QString &previewFileId);  // -> shot thumbnail
  void uplFail(const QString &message);

  QString m_uplProjectId;
  QString m_uploadBase;  // resolved per run: local URL if reachable, else empty
  QVector<KitsuPreviewUpload> m_uplQueue;
  QHash<QString, QString> m_uplTaskIdByKey;  // "entityId/ttId" -> task id
  bool m_uplBusy = false;
  bool m_uplStatusDirty = false;  // local statuses mirrored, not saved yet
  QVector<QString>        m_uplTtCreate;     // distinct task-type ids to ensure
  int m_uplTtIdx = 0;
  int m_uplIndex = 0;
  int m_uplDone  = 0;
  // The clip going up: its comment on Kitsu until Ztoryc has the same status,
  // and the status the task had here when the comment was made.
  QString    m_uplTaskId, m_uplCommentId;
  TaskStatus m_uplLocalStatus = TaskStatus::Todo;
  QDateTime  m_uplLocalByHandAt;
  QStringList m_uplNotChecked;  // shots whose clip Kitsu never confirmed
  QStringList m_uplNotSent;  // shots whose clip did not arrive, or is broken

  QNetworkAccessManager *m_nam = nullptr;

  QString m_baseUrl;
  QString m_localUrl;  // optional LAN-direct address for uploads (see uploadBase)
  QString m_email;
  QString m_password;
  bool    m_passwordFetched = false;  // see ensurePasswordLoaded()
  bool    m_passwordSaved = false;

  QString m_accessToken;
  QString m_refreshToken;
  QString m_userRole;
  bool    m_syncAfterLogin = false;  // connectAndSync() pending

  QVector<KitsuProject>      m_projects;
  QMap<QString, QVector<KitsuEpisode>> m_episodes;  // by project id (tvshow only)
  int                        m_episodesPending = 0; // replies still in flight
  QVector<KitsuTaskStatus>   m_taskStatuses;
  QHash<QString, TaskStatus> m_statusById;  // built after fetchTaskStatuses()
};
