# The `.ztoryc` sidecar — format notes

Status: **descriptive, first draft (2026-12-12).** This documents what Ztoryc
writes and reads today, taken from the code at
[`472311f41`](https://github.com/matitanimata/ztoryc/tree/472311f41db5f51d4b7d74a87d9b3a084fd0b522).
It is not a frozen specification yet. The [known gaps](#known-gaps) at the end
are listed on purpose: they are the points to settle before anyone else builds
a reader or writer on top of it.

Written for Groundzero's native storyboard plan (milestones SB1/SB2, see
[groundzero#65](https://github.com/OpenAnimationLibrary/groundzero/issues/65)).

## 1. What it is

- One XML file next to each scene: `scene.tnz` → `scene.ztoryc`, same folder,
  same base name (`ZtorySceneClass::sidecarFor`).
- The `.tnz` stays a normal scene that stock Tahoma2D/OpenToonz can open. The
  sidecar only adds **meaning**: what the scene is, the shot/panel texts, IDs
  and production status.
- **Timing is not stored there as truth.** Shot length and order come from the
  main xsheet, panel boundaries from the sub-xsheet content. The few frame
  numbers in the file (`startFrame`, `duration`) are a cache that Ztoryc
  recomputes on load; see [§ 4](#4-what-is-stored-and-what-is-derived).
- A scene **without** a sidecar is *unclassified*: Ztoryc treats it as plain
  (interprets nothing, writes nothing) and asks the user what it is when it is
  opened.

## 2. The root element and the four roles

```xml
<ztoryc version="2" role="storyboard|shot|character|plain" ...>
```

`version` is `2` in every file written today. The reader does not branch on
it: older files are handled by tolerant reading (missing attributes fall
back), not by the version number.

| `role` | The scene is… | Written by | Content |
| --- | --- | --- | --- |
| `storyboard` | a storyboard: each main-xsheet column holding a sub-xsheet is a shot | Board / model, on ⌘S | the full document below |
| `shot` | one shot exported from a storyboard (or bound to a tracker shot) | storyboard export, *Scene Type…* | back-link only ([§ 6](#6-role-shot-the-back-link)) |
| `character` | a character's rig/drawing scene | character creation | optional `<character uuid name/>` |
| `plain` | an ordinary scene of the project | first save in a drawing workflow, *Scene Type…* | optional `workflow` attribute |

Root attributes besides `version`/`role`:

| Attribute | Roles | Meaning |
| --- | --- | --- |
| `productionTracker="off"` | storyboard, plain | the user chose to keep this scene out of the project tracker. Older files say `projectPublication="local"`; both are read, both are written. |
| `shotIdentityAsked="1"` | storyboard | a one-time question about shot identity was already answered |
| `animaticVideoLocked="1"` | storyboard | the Animatic's video track is locked |
| `workflow="Tradigital\|Cutout\|StopMotion"` | plain | the room set the scene opens in |
| `projectShot`, `project` | shot | back-link, [§ 6](#6-role-shot-the-back-link) |

The role is a declaration and is written **immediately** when the user
classifies a scene. The storyboard **content** (shots, texts) reaches the file
**only when the scene is saved** (⌘S), so `.tnz` and `.ztoryc` describe the same
revision. Writes go through `QSaveFile` (atomic replace) for storyboards and
shot links.

## 3. `role="storyboard"` — the document

Real example, trimmed (Cartoon School 2026, Messina):

```xml
<?xml version="1.0" encoding="UTF-8"?>
<ztoryc version="2" role="storyboard" shotIdentityAsked="1">
    <scriptFile>+extras/CS26_06ME_STB_NCP_V1/script/screenplay.docx</scriptFile>
    <numbering style="0" shotPrefix="sh" seqPrefix="sq" panelPrefix="P" step="10"
               padding="3" seqPadding="2" startNumber="10" seqNumber="1"
               resetOnSeqChange="0"/>
    <shot index="0" uuid="55685b15-f121-5a09-8f1e-e5100660f76b" level="sub_2"
          number="sh010" label="sh010" order="1000" sequenceId="">
        <task type="Animation" status="READY"/>
        <task type="Layout" status="DONE"/>
        <panel index="0" startFrame="0" duration="13">
            <dialog></dialog>
            <action></action>
            <notes></notes>
        </panel>
        <!-- … -->
    </shot>
    <!-- … one <shot> per shot column … -->
</ztoryc>
```

Elements, in the order they are written:

**`<project pdfLogo="…" pdfNoLogo="1"/>`** (written only when one of the two is set) — per-scene PDF export
settings. Older files also carry `production`, `title`, `episode`,
`defaultTechnique` here: they are still **read** (migration) but now live in
the project database ([§ 7](#7-the-project-database-is-a-different-file)).

**`<scriptFile>`** (optional) — the imported screenplay, path relative to the
project (`+extras/…` is the Toonz project alias).

**`<numbering>`** — the naming scheme.

| Attribute | Meaning |
| --- | --- |
| `style` | `0` = Simple (`SH010`), `1` = Sequence (`SQ01_SH010`) |
| `shotPrefix`, `seqPrefix`, `panelPrefix` | label prefixes |
| `step`, `padding`, `seqPadding`, `startNumber`, `seqNumber` | numbering arithmetic |
| `resetOnSeqChange` | `1` = shot numbers restart in each sequence |
| `locked="1"` | the storyboard is **approved/locked**: Ztoryc refuses every edit of shots and timing |

**`<sequence uuid label order/>`** (zero or more) — sequences; shots point to
them with `sequenceId`.

**`<shot>`** — one per shot column of the main xsheet.

| Attribute / child | Meaning |
| --- | --- |
| `index` | position in the file (0-based). Used for matching only in files without `level` ([§ 5](#5-identity-and-how-a-file-entry-finds-its-shot)). |
| `uuid` | stable shot identity, [§ 5](#5-identity-and-how-a-file-entry-finds-its-shot) |
| `level` | name of the **sub-xsheet level** exposed in the shot's column (e.g. `sub_2`): what binds the entry to the scene |
| `label` | display label (`sh010`). `number` is the legacy name of the same thing, still written |
| `order` | sort key: usually `100 × number` (`sh010` → `1000`); a shot inserted between two gets an intermediate value |
| `sequenceId` | `uuid` of a `<sequence>`, or empty |
| `transition` | cross-dissolve length in frames into the next shot (half in each shot); omitted when 0 |
| `technique` | production technique (`Tradigital`, `Cut-out`…); omitted = project default |
| `<shotNotes>`, `<shotVfxNotes>` | shot-level texts (spreadsheet "Notes" / "VFX Notes") |
| `<task type status assignee/>` (omitted when there are none; same for empty `<shotNotes>`/`<shotVfxNotes>`) | production tasks, Kitsu-aligned. `status` ∈ `TODO READY WIP WFA RETAKE DONE`; `assignee` is a comma-separated list |

**`<panel>`** — one per panel of the shot, in time order.

| Attribute / child | Meaning |
| --- | --- |
| `index` | panel position in the shot (0-based) — this **is** the panel identity today |
| `startFrame`, `duration` | frames **inside the shot's sub-xsheet** (row 0 = first frame of the shot). A cache, recomputed on load |
| `<dialog>`, `<action>`, `<notes>` | the three panel texts, kept separate. Always written, possibly empty; may be multi-line |
| `camMove`, `camLabel` | camera-move class shown on the thumbnail: `1` truck in, `2` truck out, `3` pan, `4` tilt, `5` combined (`0`/absent = none), and its label (`Trk In`, `Pan`…, editable). The class is re-derived from the two affines on load. All `cam*` attributes are written only when `camMove` is not 0 |
| `camA0`, `camA1` | camera affine at the panel's first and last frame: six numbers `a11 a12 a13 a21 a22 a23` |
| `camW`, `camH`, `camRenderFrame` | camera size in stage units; sub-xsheet frame used for the thumbnail |
| `lightTail`, `lightTip`, `lightDepth`, `lightSpread`, `lightColor` | the light-direction annotation: two points normalized 0–1 over the thumbnail (origin top-left), depth −1…+1, cone angle in degrees, colour `#RRGGBB`. Present only when the user placed one |

Legacy blocks still **read** for one-time migration and no longer written:
`<technique name tasks/>`, `<team><person name/></team>`,
`<assets><asset uuid type name tags><atask …/></asset></assets>`.

## 4. What is stored and what is derived

| Data | Source of truth |
| --- | --- |
| Which columns are shots | main xsheet: every column whose cells expose a sub-xsheet level |
| Shot order | main xsheet column order |
| Shot length | the column's cells in the main xsheet, net of dissolve overlap (`ZtoryShotOps::shotTrueSpan`) |
| Panel boundaries | the sub-xsheet content ([§ 4.1](#41-where-a-panel-starts)) — **recomputed on every load and edit** |
| Panel texts, shot texts, labels, IDs, tasks, camera/light annotations | the sidecar |

So a tool that edits the `.tnz` without Ztoryc (stock OpenToonz, Groundzero)
does not break the sidecar's timing — there is none to break. What can go wrong
is only the **binding** of texts to shots and panels, described next.

### 4.1 Where a panel starts

Rule decided on 2026-08-18 (`StoryboardPanel::detectAndUpdatePanels`). A panel
is a *drawing*, not a frame. Inside the shot's sub-xsheet a new panel starts at:

- a change of the drawing exposed on a column that is **not** in full
  animation (sound and sound-text columns never count);
- any **column keyframe**;
- any **camera keyframe**, when the camera has at least two keys (one key is a
  static framing);
- for columns in **full animation** (more changes over the whole shot than
  `ceil(shot seconds × max panels per second)`), a regular grid at that rate
  instead of one panel per change. The grid is added to the boundaries the
  other columns produce, it does not replace them.

"Max panels per second" (default 1, range 1–24) is a **per-user preference**
(`QSettings` key `Ztoryc/MaxPanelsPerSecond`), not stored in the file: the
same scene can produce different panel boundaries on two machines.

A key that only *closes* something (the last key before a cut, a key on the
shot's last frame) opens no panel.

## 5. Identity, and how a file entry finds its shot

**Shots** carry a `uuid`, assigned once and changed only by a repair:

- new shots get a UUID v5 namespaced on the storyboard file, seeded with a
  random UUID: unique, and different from a copy of the same file;
- a shot found sharing a uuid with another is repaired with a deterministic
  v5 from (storyboard file, label), so the same repair on another machine gives
  the same id.

So the uuid is stable in normal use, but not absolute: a hand-copied
`.ztoryc` or a duplicate forces a new one. The uuid is also the shot's key in the project tracker and the back-link from
shot scenes and Kitsu. It is **not** what the reader matches on.

**Matching on load** (`ZtoryModel::readShotDocument`): each `<shot>` is bound
to the shot column whose sub-xsheet level has the same name as its `level`.
Shots that share a sub-xsheet (Ztoryc "Copy" = shared instance) have the same
level name and are matched in order. A file entry whose level no longer exists
is dropped; a new shot column with no entry keeps blank fields. Files where
any entry lacks `level` fall back to matching by position.

**Panels have no stable id.** Texts follow the panel `index`. Because panel
boundaries are recomputed from the content, adding a drawing at the start of a
shot shifts every following panel's texts by one.

**Sequences** have a `uuid`, referenced by `shot/@sequenceId`.

## 6. `role="shot"` — the back-link

```xml
<ztoryc version="2" role="shot"
        projectShot="240a6c4c-3135-510d-9164-d525e8abae1f"
        project="/absolute/path/to/project/production.ztrack">
    <project production="CARTOON SCHOOL 2026" season="" episode="CS2606_MESSINA"
             title="NON CHIAMATEMI PRINCIPESSA" technique="Cut-out"/>
</ztoryc>
```

`projectShot` is the shot `uuid` from the storyboard; `project` is the project
database that owns it. The `<project>` element copies the production context
(and the shot's technique, which picks the workflow the scene opens in), so a
shot scene knows where it belongs without opening the storyboard.

## 7. The project database is a different file

Project-wide data — production/title/episode, techniques, asset types and
assets, team, the shot list with tasks, the Kitsu link — lives in
**`production.ztrack`** in the project folder, not in the sidecar. It is a
separate format, not described here; nothing in [§ 3](#3-rolestoryboard--the-document)
depends on it. A storyboard can be kept out of it (`productionTracker="off"`).

## Known gaps

Points to settle before the format is shared as a contract. Most map directly
onto Groundzero's SB2 requirements.

1. **No stable panel id.** `PanelData` has a `panelLabel` field, but it is not
   persisted. Texts are bound by panel position ([§ 5](#5-identity-and-how-a-file-entry-finds-its-shot)).
2. **Shot binding uses the sub-xsheet level name**, not the uuid. Renaming the
   sub-xsheet level outside Ztoryc unbinds the texts.
3. **`version` is not used for dispatch.** A future incompatible change needs a
   real version check.
4. **Unknown content is lost on rewrite.** A storyboard save rewrites the whole
   file from the model; elements and attributes Ztoryc does not know are not
   preserved. (Changing a role in place, for characters, does preserve them.)
5. **Absolute path in the shot back-link** (`project`). It breaks when the
   project folder moves or is opened on another machine; a project-relative
   path or the project's identity would be sturdier.
6. **Panel boundaries depend on a local preference** ("max panels per second",
   [§ 4.1](#41-where-a-panel-starts)). Combined with gap 1, the same files can
   bind texts to different panels on two machines.
7. **Frame basis is implicit.** Panel frames are sub-xsheet rows; the file does
   not state the frame rate or the shot's main-xsheet position (both come from
   the scene).
8. **Character sidecars are written with a plain `QFile`**, not the atomic
   `QSaveFile` the other roles use.
9. **Field names are historical** (`dialog` not `dialogue`; `number` duplicated
   by `label`; `projectPublication` duplicated by `productionTracker`). They can
   be cleaned up only together with a version bump.
