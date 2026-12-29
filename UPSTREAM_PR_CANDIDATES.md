# Ztoryc → Tahoma2D / OpenToonz — Upstream Contribution Candidates

> **One file, two halves.** Part 1 is the orientation: what this list is, how sure
> we are of each item, and where it makes sense to start. Part 2 is the working
> list itself. If you are reading this to help, Part 1 is enough to decide what
> to pick up.

---

## Part 1 — Read this first

### What Ztoryc is

Ztoryc is a fork of **Tahoma2D 1.6.x** that adds an integrated storyboard and
animatic pipeline for 2D pre-production. Most of the work in the fork falls into
two very different piles, and the difference matters for anything upstream:

- work that happens to have been done *in* Ztoryc but is about **Tahoma2D's own
  code** — crashes, memory, the Plastic (mesh-deformation) tool, the timeline,
  the brush. None of it needs anything Ztoryc-specific to be useful;
- work that only exists **because** of the storyboard pipeline, and which needs
  the `.ztoryc` sidecar file to mean anything at all.

The first pile is what this document is for. The second is listed too, in
§ 2.3 — not as a proposal, but so nobody has to wonder whether it was
overlooked.

### How sure we are of each item

Every bug fix carries one of three markers. They are about **evidence**, not
about how good the fix is:

| | meaning |
|---|---|
| ✅ | reproduced on **stock** Tahoma2D and fixed there — ready to become a PR |
| ❓ | fixed in Ztoryc; the upstream code looks identical, but nobody has reproduced it on stock yet |
| ⚠️ | the defect is readable in the code, but our trigger was Ztoryc-specific — best presented as hardening, not as a bug report |

Right now the count is **4 ✅, 21 ❓, 4 ⚠️**. That ratio is the honest state of
things: most of these were found while chasing something else, fixed, and moved
on from. The code was checked against upstream (`git show <remote>/master:<file>`)
but the *symptom* was not re-triggered on a clean build.

### Where it makes sense to start

**The four ✅ items are the ready ones** — they have a stock reproduction behind
them, so they can go straight to a branch and a PR.

**The most useful help is turning ❓ into ✅.** That work is: build stock, find a
scene or a sequence of actions that triggers the symptom, confirm it, then the
fix is a small diff we already have. It is unglamorous and it is the entire
bottleneck — a fix nobody has reproduced upstream is a fix a maintainer has to
take on faith, which is not a fair thing to ask.

Two ❓ items are worth singling out because they affect **every macOS and Linux
user**, not a corner case: **#5** (`lzoCompress` deadlock — silent hang saving
`.tlv`) and **#17** (`memoryShortage()` is a stub returning `false`, so the image
cache never evicts). If only two things get verified, those two.

### How settled each feature is

Certainty markers say whether a *bug* was reproduced. Features need a different
question — **how much mileage does it have?** — so each one in § 2.2 carries one
of these:

| | meaning |
|---|---|
| 🟢 | settled — shipped a while ago and used since, no known gaps |
| 🟡 | recent — shipped in the last release or two, little mileage yet |
| 🔴 | **work in progress** — actively being developed, known gaps, shape may still change |

This matters more than it looks. A 🔴 item is not a warning about quality, it is
a warning about **timing**: proposing something upstream freezes its interface,
and freezing an interface that is still moving is how a contribution becomes a
burden for everyone. The rigging suite is the clearest case — see the note under
§ 2.2.

### The two kinds of features

Features are split in Part 2 by a single test: **does it need the `.ztoryc`
sidecar to exist?**

- **§ 2.2 — portable.** Works on a plain Tahoma2D or OpenToonz scene. The
  storyboard pipeline is not involved. These are genuinely proposable.
- **§ 2.3 — Ztoryc-exclusive.** The storyboard, the animatic, the shot database.
  These read and write `.ztoryc`, and porting them would mean porting the whole
  data model. Listed for completeness only.

Some items sit near the line and are marked where they do. The lip sync is the
clearest example: the *engine* is general (see § 2.2), but the reason it is
accurate is that the words come from the storyboard panels — and that part is
not portable.

---

## Part 2 — The list

### 2.1 — Bug fixes

#### 🔴 High-impact

1. ❓ **Vector fill: closed shapes "unfillable" until scene reload + Maximum Gap resets on frame change** — `common/tvectorimage/tvectorimage.cpp`, `include/tvectorimage.h`, `tnztools/filltool.cpp/.h`. Incremental region recompute leaves intersection data stale; only reload rebuilt it. Long-standing, community-documented. Fix: `TVectorImage::forceRegionsRecompute()` on fill-tool activate + frame change; gap slider made sticky. `021d6886d`. *(gap part verified; fill part needs a stock repro)*
2. ❓ **`convertToExplicitHolds` turns sub-xsheets into IMPLICIT holds** — `toonzlib/txsheet.cpp` (~2732). Copy-paste bug (recurses with the inverse function). Code identical upstream — verify with a scene that has a sub-xsheet.
3. ✅ **CRASH dragging the "Drawing #" handle of the Animate tool** — `tnztools/edittool.cpp`. Single-channel tool used the two-channel API → OOB heap write. Root cause found via lldb, reproduced on stock (upstream feature PR #2124).
4. ⚠️ **`TUndoManager` use-after-free on reentrant `add()`** — `tcore/tundo.cpp`. `doAdd()`/`beginBlock()` truncate the redo branch without protecting the object whose `undo()`/`redo()` is running. Code identical upstream, but no stock repro (our trigger was Ztoryc code) → present as hardening. `c0e7c92bf`.
5. ❓ **`lzoCompress`/`lzodecompress` deadlock on macOS/Linux** — `tcodec.cpp`. `QProcess::start()` forks; a signal during `malloc_fork_prepare` deadlocks (silent hang on .tlv save). Fix: block signals around `process.start()`. Affects all Mac/Linux users — high priority. `140d790ac`.
   > **groundzero, 2026-11-04: not needed there.** The deadlock needs a crash handler that allocates; groundzero PR #13 made its handler async-signal-safe (`write`/`open` only), so the mechanism is gone. Ztoryc still has the allocating handler: porting groundzero #13 to Ztoryc is the real fix.
6. ❓ **ImageManager cache leak after render** — `imagemanager.cpp`, `rendercommand.cpp`. All frames stay cached (~10 GB on 350-frame scenes). `be20f9512`.
7. ✅ **TasksViewer crash on room switch** — `tasksviewer.cpp`. Empty destructor leaves a dangling pointer in `BatchesController`. Verified and fixed — ready for PR. `1569cf2cc`.
8. ❓ **`requireColumnSoundTrack` allocates RAM proportional to audio duration** — 2h audio → ~1.3 GB per column. Cap `toFrame` to the video frame count. `69a8b9043`.
9. ❓ **Save Sub-Scene As path corruption** — `toonzscene.cpp`, `iocommand.cpp`.
10. ❓ **Wrong column-header thumbnail when sub-scenes share a name** — `icongenerator.cpp`. `XsheetIconRenderer::getId` uses a pointer instead of the name.
11. ❓ **Set Key (Z) not showing the keyframe diamond on peg columns** — `cellselectioncommand.cpp`. Used `ColumnId(col)` instead of `xsh->getColumnObjectId(col)`.
12. ❓ **Peg column width reset after delete** — `columnfan.cpp` (1 line). The column after a deleted peg inherits the reduced width. `b8ddea829`.
13. ❓ **PSD first layer lost when loaded as sub-scene** — `txshsimplelevel.cpp`, `tiio_psd.cpp`. Affinity 16-bit PSD, empty Pascal names, group mode: `##`→`#` replace corrupts the path. `5b8eeb3c1`.
13b. ❓ **CRASH compressing a non-raster image in `TImageCache`** — `common/tcache/timagecache.cpp`. The compressed and on-disk cache items only build raster / Toonz raster images; for anything else `UncompressedOnDiskCacheItem` dereferences a null raster. `m_cantCompress` lists vectors and meshes only, and `get()` resets it to false for every image, so any other `TImage` (OpenToonz's `TMetaImage`, i.e. an Assistants level) crashes as soon as `doCompress()` runs under memory pressure. Fix: `isCompressible()` (raster or Toonz raster) checked at the three compression points and in `add()`. `23d7138c2`. Reproduced with a probe against the real cache (old: SIGSEGV, new: survives) — *on Ztoryc code; stock has the same lines, not reproduced on stock*. Note: on Windows `memoryShortage()` always worked, on macOS/Linux only after #17 — fixing #17 upstream makes this crash reachable there too.
   > **groundzero, 2026-11-04: already fixed there** by OpenToonz PR #6980 (`c082f243`, Rodney, Aug 2026): `add()` sets `m_cantCompress = !raster && !toonzRaster`, and no path resets it for a non-raster item. Do not propose.

#### 🟠 Medium

14. ❓ **`getPreviewButtonStates` null crash** — `viewerpane.cpp`. Crash if `m_previewButton`/`m_subcameraButton` uninitialized. `d7453d1eb`.
15. ❓ **Mesh sub-scenes saved to the wrong folder** — `meshifypopup.cpp`.
16. ❓ **New Scene missing the save dialog** — `iocommand.cpp`.
17. ❓ **`TSystem::memoryShortage()` always returns false on macOS/Linux** — `tsystempd.cpp`. A no-op (`return false`) → `TImageCache` never auto-evicts even near full RAM. Fix: `host_statistics64` (macOS) / `/proc/meminfo` (Linux). Affects all Mac/Linux users — high priority. `b79ba7d32`.
   > **groundzero, 2026-11-04: ported** on branch `fix/memory-shortage-macos-linux` (commit `5462fb53`, not pushed yet). ⚠️ Porting it showed a bug in OUR Linux branch: the loop stops at `MemFree`, which comes before `MemAvailable` in `/proc/meminfo`, so it always uses MemFree and reports a shortage on almost every machine (probe: MemAvailable 9 GB, MemFree 500 MB → shortage). The groundzero version reads MemAvailable.
18. ❓ **macOS "Unable to create a new document" on launch** — `BundleInfo.plist.in` (`NSQuitAlwaysKeepsWindows`, `NSApplicationSupportsSecureRestorableState`). `a7a822704`.
19. ❓ **macOS CI deployment target** — needs `-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0` or the binary embeds the runner's `minos`. `940e895bc`.
20. ❓ **AutoFill undo/redo (brush)** *(⚠️ same dependency as #15 for OpenToonz.)* — the brush AutoFill wasn't undoable and refilled existing shapes; dedicated `AutoFillUndo` (before/after tiles) grouped with the stroke, and "new shapes only". `25ad78f53`, `toonzrasterbrushtool.cpp`. *(bug fix side of the AutoFill work; the color-picker part is a feature — see Part 2)*

#### 🟡 Windows / MSVC compatibility

21. ❓ **Alternative tokens `not`/`and`/`or` → `!`/`&&`/`||`** (48 sites). `105588c14`.
22. ❓ **Local variable `near` renamed** — collides with the `windef.h` macro on Windows. `8a4dbc294`.
22b. ❗ **Windows package ships an MSVC runtime OLDER than the compiler** — `ci-scripts/windows/tahoma-buildpkg.bat`, the `for /d /r ... (14.*)` loop. It takes the FIRST `14.*` folder in alphabetical order, so on the GitHub runner it copies VS2019's `Redist\MSVC\14.29.30133\x64\Microsoft.VC142.CRT` while the code is built with MSVC 19.44 (VS 17.14). Since VS 17.10 the `std::mutex` constructor is constexpr and needs a newer `msvcp140.dll`: with the old one the first lock crashes (`EXCEPTION_ACCESS_VIOLATION` in MSVCP140, symbolised as `Thrd_yield`). In Ztoryc 0.19.1 it hit the first `std::mutex` on a common path, opening a Plastic scene. Fix: newest `Redist\MSVC\14.*` folder first (`dir /b /ad /o-n`), and fail the build if none is found. Verified from the CI log (compiler 19.44, runtime path 14.29); the fix itself *not yet verified by a CI run*. Stock has the identical loop — latent there until stock code locks a `std::mutex` on a hot path.

#### 🆕 Added August 2026

23. ❓ **`renderFrame` is re-entrant and leaves framebuffer 0 bound** (macOS/Linux/FreeBSD) — `toonzlib/toonzscene.cpp`, the `renderFrame(ras, row, xsh, placedRect, worldToPlacedAff)` overload. Drawing a Plastic-deformed column goes through `texture_utils::getTextureData(const TXsheet *, int)`, which builds the sub-xsheet's texture by calling **this same function** again. The nested call binds its own FBO and ends with `fb->release()`, which binds framebuffer **0** — not the previous one. In an offscreen context framebuffer 0 is incomplete, so every subsequent draw of the outer render fails with `GL_INVALID_FRAMEBUFFER_OPERATION` (0x506) and the image comes out **blank**, not merely missing the character. `glPushAttrib(GL_ALL_ATTRIB_BITS)` does not cover this: the framebuffer binding is not attribute state. Fix: read `GL_FRAMEBUFFER_BINDING` before, restore it after (via `QOpenGLContext::currentContext()->functions()`, since `glBindFramebuffer` is not declared by the system headers on Linux). Measured, not deduced — the `0x506` was logged. To reproduce upstream: a scene with a Plastic-deformed column **inside a sub-xsheet**, rendered offscreen (scene icon / thumbnail), on macOS or Linux.
24. ❓ **`portableStatus` undeclared — Tahoma2D 1.6.2 does not compile on Linux** — `common/tapptools/tenv.cpp`, the `#elif defined(LINUX) || defined(FREEBSD)` branch of `setWorkingDirectory()`. The block that looks for the portable folder via `$APPIMAGE` uses a variable that does not exist anywhere. The branch compiles **only** on Linux/FreeBSD, so macOS and Windows never see it. Arrived with 1.6.2 ("Fix AppImage working directory"). Fix: use `TFileStatus(portableCheck)` directly, as the other branches do. *(Diagnosed on Ztoryc's Linux CI. If upstream's own Linux CI is green, they have a different build path and that should be understood before proposing.)*
25. ⚠️ **Rhubarb is found in the bundle by coincidence** — `toonzlib/thirdparty.cpp`, `autodetectRhubarb()`. Of the three external programs, Rhubarb is the only one whose search never names the bundle: `autodetectFFmpeg()` and `autodetectWhisper()` have an explicit `applicationDirPath() + "/../Resources/..."` line, Rhubarb does not. It is found anyway, but only because `TEnv::getWorkingDirectory()` happens to resolve to `Contents/Resources`. No symptom today — it is an implicit dependency between two things that do not know about each other. Present as alignment between the three functions, not as a defect.

26. ❓ **libgphoto2 plugins are shipped but never found — camera support is silently dead on user machines** (macOS) — `stopmotion/gphotocam.cpp`, the `GPhotoCam::GPhotoCam()` constructor. The packaging script copies `libgphoto2/` and `libgphoto2_port/` into `Contents/Resources`, but nothing sets `IOLIBS`/`CAMLIBS`, and libgphoto2 has its plugin paths **compiled in**, pointing at the build machine's Homebrew prefix. `strings` on the shipped `libgphoto2_port.12.dylib` gives `/usr/local/lib/libgphoto2_port/0.12.2`. On any Mac without Homebrew at that exact path, `gp_abilities_list_load()` and `gp_port_info_list_load()` load nothing: **no camera is ever detected**, with no error and no log — it just looks like no camera is connected. Fix: set both variables from `applicationDirPath()/../Resources` before the two `gp_*_list_load()` calls, discovering the version subdirectory instead of hardcoding it (hardcoding means the next libgphoto2 bump silently kills cameras again). *(Diagnosed, **not verified on Tahoma2D stock**: stock has zero occurrences of `IOLIBS`/`CAMLIBS` and the same in-bundle layout, so it should be affected identically — but Tahoma2D builds its own libgphoto2 fork, which could carry a path patch we have not read. Confirm with a real camera on a clean Mac before proposing.)*

---

#### ✨ New (2026-09-16)

- ✅ **`StyleEditor::setPaletteHandle()` is declared but has no body** —
  `toonzqt/styleeditor.cpp:4522`. The declaration is public in the header, so
  the call compiles and only the LINKER says the symbol does not exist: anyone
  trying to point a Style Editor at a palette of their own finds out the hard
  way. The commented-out body also shows why it was disabled — it swapped the
  pointer and called `onStyleSwitched()` **without moving the signal
  connections**, which `showEvent()` binds to the handle and `hideEvent()`
  drops; swapping while visible left the editor showing one palette and
  listening to another.
  **Fix:** implement it properly — disconnect from the old handle and reconnect
  to the new one *when the editor is on screen*, do nothing when it is hidden
  (showEvent will wire whatever handle is current by then), then
  `onStyleSwitched()`.
  **Why it matters upstream:** it is what lets a panel host its own Style Editor
  on its own `TPaletteHandle` instead of hijacking the application's shared one
  — no state to restore, no way to break drawing elsewhere. Ztoryc's Thumbnail
  room brush palette is the first consumer; the need is general.
  *(Written and built here; wants a stock Tahoma build to confirm nothing else
  depends on the symbol being absent.)*

- ✅ **`StyleEditor` cannot show "brush browser + brush parameters"** —
  `toonzqt/styleeditor.cpp` (`updateTabBar()`, `setPage()`, header). The tab bar
  has exactly three shapes: all five tabs (Color, Raster, Texture, Vector,
  Settings), Color only, or Color+Settings. A panel whose palette holds nothing
  but MyPaint brushes needs **Color + Raster + Settings** and cannot get it — so it has
  to show Color / Texture / Vector, where one click REPLACES a MyPaint style
  with a style of another type. The brush then quietly stops being a brush.
  **Fix:** a fourth mode (`enableBrushPagesOnly()`), plus the matching branch in
  `setPage()`. ⚠️ The tab→page mapping is **not** 1:1 and that is
  where this is easy to get wrong: Color and Raster are pages 0 and 1, but the
  Settings page is second-to-last in the stack (the last one is blank).
  **Why it matters upstream:** any panel hosting a brush-only palette wants
  this; it pairs with the `setPaletteHandle()` fix above.
  *(Written and built here; wants a stock Tahoma build to confirm the other
  three modes are untouched.)*

- ✅ **A MyPaint brush saved in a palette records an ABSOLUTE path, so the
  palette only works on the machine that made it** — `toonzlib/mypaintbrushstyle.cpp`,
  `loadBrush()`. `BrushStyleManager::loadItems()` builds each library brush from
  an absolute path (`TSystem::readDirectory` on an absolute folder), `loadBrush()`
  stores it verbatim in `m_path`, and `saveData()` writes exactly that — so a
  `.tpl`, a scene palette, or a studio palette carries something like
  `/Users/…/stuff/library/mypaint brushes/classic/pencil.myb`.
  **What the user sees: nothing.** Open that palette where the file is not at
  that path — another machine, another OS, a clean install into a different
  folder, a portable folder moved — and `loadBrush()` silently falls back to
  `fromDefaults()`. The style still paints, and the user's own saved parameters
  are reapplied on top, so it looks like a brush and behaves like the WRONG one.
  No error, no log line.
  **Fix:** when the resolved file lives inside one of `getBrushesDirs()`, store
  `m_path` relative to that directory (`m_fullpath - dir`, guarded by
  `isAncestorOf`). `decodePath()` already resolves relative paths against those
  same directories — the mechanism exists and was simply never used on the way
  in. Paths outside the library (a `.myb` kept beside a scene) stay absolute, and
  palettes already saved with absolute paths keep working, since `decodePath()`
  returns an absolute path unchanged. Backward compatible both ways.
  **Measured, not deduced:** a probe linked against the real libraries saves and
  reloads a palette, with a negative control — after the fix the stored path is
  `classic/pencil.myb`, and the reloaded brush reports `hardness` 0.10 against
  0.80 for a brush whose file is missing, `slow_tracking` 1.00 against 0.00. That
  difference is what proves the file was read: radius, opacity and colour come
  back identical either way, because they are the user's own values reapplied
  from the palette.
  **Why it matters upstream:** this is not a Ztoryc corner — it is every scene
  palette and every studio palette containing a MyPaint brush, in any studio that
  shares scenes between machines.
  *(Written and built here, verified with the probe; wants a stock Tahoma build
  and a shared-scene check before proposing.)*

- ✅ **"Overwrite Paste Cell Numbers" pastes nothing, silently, whenever the
  destination column is empty** — `toonz/cellselection.cpp`,
  `TCellSelection::overwritePasteNumbers()`. When `pasteNumbersWithoutUndo()`
  returns false the function deletes its undo data and returns with no message
  at all. The command is called Paste, the clipboard does hold cells, and the
  xsheet simply does not change — there is nothing on screen to say that a
  preference picked a different kind of paste, or that renumbering needs a level
  in the destination column to renumber. Pasting into an empty column hits this
  every single time.
  **How it was found:** a user reported "cell copy/paste stopped working, it
  only works inside the same column". It was not a defect at all —
  `pasteCellsBehavior` was set to 1 — but the absence of any feedback is what
  made it look like one, and cost a diagnosis session. The other early returns
  in the same function (locked column, type mismatch, circular reference) all
  show a `DVGui::error`; only this one is mute.
  **Fix:** a `DVGui::warning` on that branch, naming the preference, what
  "Overwrite Paste Cell Numbers" actually does, and the two ways out (Paste
  Cell Content, or Preferences > Scene > Paste Cells Behaviour).
  ⚠️ **The category is labelled "Scene", not "Xsheet".** `createXsheetLayout()`
  fills `m_categoryBoxes[7]`, whose title comes from the 8th entry of the
  `categories` list — which reads `tr("Scene")`. The function name is the only
  place the word Xsheet appears, so anyone writing user-facing text from the
  code (or a message like this one) sends people looking for a tab that does not
  exist. Worth renaming the function, or the category, in the same PR.
  **Why it matters upstream:** the behaviour, the preference and the silence are
  all stock — nothing here is Ztoryc-specific. Note that
  `TCellSelection::pasteCells()` has the same shape of problem on its
  `canChange()` branch, where `overwritePasteNumbers()` does show an error;
  worth aligning the two in the same PR.
  *(Written and built here; the fix is a message, so it needs no behavioural
  verification, but a stock build should confirm the wording matches upstream's
  menu labels.)*

- ❓ **`mypaint::Setting::all()` and `mypaint::Input::all()` re-run their whole
  initialisation on EVERY call** — `include/toonz/mypaint.h`, around lines 264
  and 317. Both declare `static bool initialized = false;`, both test it, and
  **neither ever sets it to true.** So every call rewrites the `std::string`
  members (`key`, `name`, `tooltip`) of a shared static array, and re-runs a
  gettext lookup per name and per tooltip — `mypaint_brush_setting_info_get_name`
  and `..._get_tooltip` are translated. These are called from
  `TMyPaintBrushStyle::loadData()` (once per modified parameter of every brush
  loaded) and from `findByKey()`.

  **What is CERTAIN:** the flag is dead code and the initialisation is repeated.
  That is provable by reading, and it is a defect on its own — wasted work, and
  continuous rewriting of shared static state.

  **What was RULED OUT, the same evening:** this is **not** what caused the heap
  corruption we were chasing on 2026-09-16. It looked like it — the block the
  allocator choked on had been allocated under `Input::all()`, with
  `libintl_dcigettext` right below it in the stack, and after the fix the scene
  opened. Then it crashed again. AddressSanitizer later showed the real cause,
  which was ours and elsewhere entirely (a `delete` on a ref-counted style owned
  by a palette — see ANIMATIC_TASKS). A matching allocation site and a plausible
  mechanism were not proof, and saying so at the time is the only reason this
  entry is still honest.
  **Present it upstream as a dead flag and repeated work**, which is what is
  demonstrable, and **never as a crash fix.**

  **Fix:** `initialized = true;` at the end of both loops.

  **The "corroboration" that was not one:** an older archived build (Ztoryc-SP)
  opened the same scene fine, which looked like support for "latent upstream
  defect woken by a new caller". It was the second reading that turned out
  right — the new caller was wrong by itself. Worth remembering: an observation
  compatible with two explanations supports neither.

#### ✨ New (2026-09-25)

- 🔴 **CRASH deleting a key on a channel the Function Editor's segment viewer
  once showed** — `toonzqt/functionsegmentviewer.cpp`,
  `FunctionSegmentViewer::~FunctionSegmentViewer()`. `setSegment()` and
  `setSegmentByFrame()` register the viewer as an observer of the curve
  (`m_curve->addObserver(this)`), but the destructor only does
  `m_curve->release()`: the curve keeps a dangling `TParamObserver*`. The next
  change to that curve — deleting a key, say — runs
  `TDoubleParam::Imp::notify()` over the observer set and calls `onChange()` on
  freed memory: `EXC_BAD_ACCESS` in `tdoubleparam.cpp:332`, from
  `TKeyframeSelection::deleteKeyframesWithShift` →
  `TStageObject::removeKeyframeWithoutUndo`. **Reproduced 3/3 under lldb**
  (debug build, `MallocScribble`): the offending observer is the only entry
  besides the `TStageObject` itself, its vtable pointer reads 0, and
  `malloc_history` shows its memory re-used by a widget built during a room
  rebuild. **Fix:** `m_curve->removeObserver(this)` before the release —
  exactly what `FunctionToolbar::~FunctionToolbar()` already does.
  **Identical in Tahoma2D master and OpenToonz master.** Why it barely shows
  upstream: the Function Editor is rarely destroyed while a scene lives.
  Ztoryc rebuilds the rooms on every workflow switch, so the viewer dies with
  the old room set and the crash comes at the first key edit on the channel it
  was showing. Any upstream path that destroys a Function Editor panel (closing
  a floating one, a room reload) should do the same. *(Fix built; verification
  in the running app pending. Not verified on stock — to reproduce: show a
  curve in a floating Function Editor, close the panel, delete a key on that
  channel from the xsheet.)*

- 🟡 **Hardening: nearest vertex/edge on an EMPTY mesh reads out of bounds** —
  `tnztools/plastictool_meshedit.cpp`, `closestVertex(const TTextureMesh&, …)` /
  `closestEdge(…)`: `std::min_element` on an empty range returns `end()`, then
  `mesh.vertex(end.index())` is read. Called on every mouse move in mesh edit.
  Guarded (skip empty/null meshes) + the build-mode snap in
  `plastictool_build.cpp` falls back to the mouse position. `5cbf0265c`.
  *(Hardening, NOT a proven fix: a crash there after a Cut Mesh could not be
  reproduced under lldb.)*

#### ✨ New (2026-09-24)

- 🟠 **Sound goes silent for good after an underrun** —
  `toonz/sources/common/tsound/tsound_qt.cpp`, `TSoundOutputDeviceImp`.
  Push mode: the buffer is refilled only from `QAudioOutput::notify()`, which
  Qt emits only while the output is CONSUMING audio. If the UI thread stalls
  longer than the 100 ms buffer, the output underruns, goes `IdleState` +
  `UnderrunError`, stops consuming — so `notify()` never comes again and
  nothing refills it: silent for the rest of playback while the picture goes
  on. **Measured** in Ztoryc with a probe on the output's states: two outputs
  underran in the same millisecond after 18 s of play, buffer index frozen
  until the stop 12 s later. **Fix:** on `stateChanged(IdleState)` with
  `UnderrunError` and audio still to play, call `sendBuffer()` — writing data
  resumes the output; the gap lasts as long as the stall, not the rest of the
  film. Same code on `upstream/master`.

- 🟡 **Sound keeps playing on the old output after switching device** —
  `toonz/sources/common/tsound/tsound_qt.cpp`, `TSoundOutputDeviceImp::play`.
  The `QAudioOutput` is rebuilt only when the audio FORMAT changes, and a
  `QAudioOutput` stays bound to the device that was the system default when
  it was created. Switch from speakers to headphones and any output device
  created before (scrub, a column player) keeps sounding from the speakers.
  **Fix:** remember the device name, rebuild when the default changes, and
  pass the `QAudioDeviceInfo` to the constructor explicitly —
  `defaultOutputDevice()` was already queried on every `play()`, so it costs
  nothing. **Same code on `upstream/master`** (lines 175-188, checked
  2026-09-24). Seen in Ztoryc by Franco (scrub on speakers, playback on
  headphones); not yet reproduced on stock Tahoma.

- 🟠 **The viewer steals the keyboard from multi-line text fields** —
  `toonz/sceneviewerevents.cpp`, `SceneViewer::onEnter()`. When the mouse
  enters the viewer it calls `setFocus()` unless the focused widget is a
  `QLineEdit`; `QTextEdit` and `QPlainTextEdit` were not spared. So merely
  crossing the viewer on the way elsewhere takes the keyboard away from a
  multi-line field: typing continues as viewer shortcuts, and Cmd/Ctrl+C on
  text selected in a read-only one copies the viewer's selection instead.
  **Measured, not deduced:** a probe on focus changes and Copy key events
  showed the viewer taking the focus 42 ms before the Cmd+C that failed, and
  the successful ones arriving at the text field (Ztoryc's screenplay panel,
  reported by Franco as "the first Cmd+C works, the second pastes the previous
  sentence"). **Fix:** two more `dynamic_cast`s beside the `QLineEdit` one.
  **Same code on `upstream/master`** (checked 2026-09-24, lines 493-502), so
  it applies as is. Not reproduced on stock Tahoma: stock has no read-only
  text panel, but any QTextEdit next to a viewer (e.g. a dockable text panel)
  should show it. Ztoryc commit: see CHANGELOG 2026-09-24.

#### ✨ New (2026-09-23)

- ⛔ **WITHDRAWN before it was ever proposed — "changing the camera format is
  not undoable"** — `toonz/camerasettingspopup.cpp`,
  `toonzqt/camerasettingswidget.cpp`. Logged here for half an hour on
  2026-09-23 as a gap, then withdrawn the same day. **Do not re-propose it.**

  The measurement stands and is worth keeping: `TUndo` occurrences in those
  two files are **0 and 0** on `upstream/master` (tahoma2d) and **0 and 0** on
  `opentoonz/master`. So a camera format change really is outside the undo
  chain everywhere. What changed is the reading of that fact.

  **It is not a gap, it is the right behaviour** (Franco, 2026-09-23, after
  checking it in Tahoma himself): changing the camera format is a change to
  the PROJECT SETTINGS, not to the work, and it belongs outside the undo chain
  — like the frame rate. The case that settles it: draw, change camera, keep
  drawing; if the camera change were in the chain, undoing the last few
  strokes would force you through it and leave the camera changed without
  asking.

  Consequence for Ztoryc, already applied: the Thumbnail room no longer keeps
  an undo snapshot of its grid re-layout either. Making the CONSEQUENCE
  undoable while the CAUSE was not is exactly what produced the defect Franco
  hit — the grid going back while Camera Settings stayed on the new format,
  and a 16:9 snapshot left in the stack by every scene open.

#### ✨ New (2026-09-18)

- ✅ **A scene whose file name ends with `_` (or `-`) cannot be opened at all,
  and the failure is silent** — `common/tsystem/tfilepath.cpp`
  (`getDots()`, `getSepChar()`, `getFrame()`), with the silent exit in
  `toonz/iocommand.cpp` (`IoCmd::loadScene`).
  `rfindFrameSep()` accepts `.`, `-` and `_` as the separator that may precede a
  frame number. When the separator sits **immediately before the extension**
  (`SB_.tnz`), the code reads it as an *empty frame* — a level with no frame
  number — **without checking whether the type can be a frame sequence at all**.
  `getDots()` then returns `".."`, and the comment beside it is explicit:
  *"return '..' regardless of sepChar type (either '_' or '.')"*. So the
  underscore comes back as a dot.
  The damage is done one call later, in `TSystem::readDirectory`:
  ```cpp
  if (son.getDots() == "..") son = son.withFrame();   // tsystem.cpp:556
  ```
  `SB_.tnz` is collapsed into the level `SB..tnz`. Every scene browser, the
  startup window included, now carries a path that **names no file on disk**.
  `IoCmd::loadScene` checks `doesExistFileOrLevel`, fails, and takes the one
  exit in the whole function that shows **no message at all**.
  **What the user sees:** they click their storyboard, no dialog appears, and
  they land on the untitled scene they started from — which reads exactly like
  the scene has been emptied. Reported here on 2026-09-18 as *"I find the SB
  scene empty"*; the file was intact all along (33 shots, 253 KB, loads and
  renders fine under `tcomposer`, which never round-trips the name).
  Middle underscores are safe (`lib_kiko.tnz`): there the separator is followed
  by letters, not by the extension.
  **Fix:** the empty-frame shortcut is only universal for the double dot. A `_`
  or `-` before the extension is the underscore/hyphen spelling of a level name,
  and means a sequence **only for a type that can be one**:
  ```cpp
  inline bool isEmptyFrameSep(const std::wstring &str, int sep, int dot,
                              const QString &type) {
    return sep == dot - 1 && (str[sep] == L'.' || checkForSeqNum(type));
  }
  ```
  used in `getDots()`, `getSepChar()` and `getFrame()` in place of the bare
  `sep == dot - 1`. `pippo..tif` still reads as a sequence; `pippo_.tif` still
  reads as one, because `tif` passes `checkForSeqNum`; `SB_.tnz` no longer does,
  because a scene is not a frame sequence.
  **Second, separable fix:** give that `return false` in `IoCmd::loadScene` a
  message. Every caller is user-initiated (startup window, Open Recent, Revert,
  file browser, script console, command line), and a path that does not resolve
  should never vanish without a word — the silence is what turned a
  one-character parsing bug into "I lost a day of storyboard".
  **Measured, not deduced:** the path was read out of the running application
  (`[ZDIAG] path=[…/scenes/SB..tnz] exists=0`), and a probe linked against the
  real libraries confirms the fix — `SB_.tnz` now reports `dots="."`,
  `name="SB_"`, and `TSystem::readDirectory` on the real folder returns it
  intact and existing.
  *(Written, built and verified in the running app here; wants a stock Tahoma
  build to confirm no level-naming regression — the underscore frame format is
  the part to exercise.)*

#### 🆕 Found 2026-12-22 (2) — stop motion: retaking a frame does not update the level

`toonz/sources/stopmotion/stopmotion.cpp`, `StopMotion::importImage`, DSLR branch: when the frame number already
has a live view image in `m_liveViewImageMap`, the function returns `true` right after replacing that map entry,
so `sl->setFrame` and `save` never run and the level keeps the old picture. Fix: replace the map entry and fall
through. Diagnosed from the code (same lines in Tahoma2D), **not reproduced on stock**. Fixed in Ztoryc with the Fuji preview commit of 2026-12-22 (retake not yet tested on the camera).

#### 🆕 Found 2026-12-22

- **`JpgConverter::m_stream` is never initialised** (`toonz/sources/stopmotion/jpgconverter.h:33`). A converter built on
  the stack may hand a random pointer to the Canon SDK branch of `convertFromJpg` when built `WITH_CANON=ON`. Fix:
  `EdsStreamRef m_stream = nullptr;`. **Diagnosed from the code only**, not reproduced; not fixed yet.
- **tahoma2d/libgphoto2: a Fuji camera over Wi-Fi never connects.** `camlibs/ptp2/fujiptpip.c`,
  `ptp_fujiptpip_connect` ends its loop with `while(connect_tries < 2)`, so it sends the init request again after
  the camera has accepted it; the X-E2 ignores the second one and the read times out. Upstream gphoto/libgphoto2
  already reads `while ((ret != PTP_RC_OK) && (connect_tries < 2))`: take that line. Seen on a real X-E2 (log),
  library not rebuilt; dropping the
  second request with a local proxy let the X-E2 open the session. The next command (enter remote mode) then times
  out, so this fix alone is **not enough** to drive the camera.

#### 🆕 Found 2026-10-25

- ❓ **macOS: the render progress window goes behind the main window** — `toonz/rendercommand.cpp`, `RenderListener` and `MultimediaProgressBar`. On macOS they are made non-modal (a modal dialog blocks the `BlockingQueuedConnection`s, says the code) with plain `Qt::Dialog` flags, so the first click on the main window covers them and the render looks stuck. `DVGui::Dialog` already uses `Qt::Tool` on macOS for this reason. Fix: `Qt::Tool` under `#ifdef MACOSX` for both. *(Seen on Ztoryc; same lines in stock.)*

- ❓ **Drawing assistants (and replicators) are not drawn when there is no current level** — `tnztools/assistant.cpp`, `TAssistant::scanAssistants()`, and `tnztools/replicator.cpp`, `TReplicator::scanReplicators()` (OpenToonz master). The guard chain requires a current `TXshSimpleLevel` and gives up otherwise, but the level is used only to compute the DPI scale for a level tool. With the camera column or an empty column selected, the scene's assistants simply vanish from the viewer, while other guides still show. Fix: the level is optional, the DPI scale defaults to (1,1) without it. On Ztoryc there was a second cause in our own viewer port (assistants drawn only inside the «tool enabled» block), not relevant to OpenToonz's viewer. `2460cf9ff`. *(Diagnosed on Ztoryc; not checked on stock OpenToonz, whose viewer draws assistants through its own path.)*
- ❓ **Finger tool missing from the toolbar** — `toonz/toolbar.h` (Tahoma2D): `{T_Finger, …}` is commented out in `m_buttonLayout`, already before 2020 (`7672e2ebc` carries it over), with no reason in the history. The tool itself is compiled, registered (`createToolAction(T_Finger, …)`) and works on Toonz Raster levels: it fills small gaps inside lines, and with Invert removes isolated ink specks. OpenToonz shows it in its toolbar. Fix: the entry back, after Tape (array size +1). *(Feature visibility, not a bug; to ask Tahoma2D whether it was hidden on purpose.)*

#### 🆕 Found 2026-10-24

- ✅ **CRASH: a failed write of a drawing-assistants level (`.tzm`) terminates the app** — `image/tzm/tiio_tzm.cpp`, `~TLevelWriterTzm()`: the whole file is written in the destructor, and a failed write is rethrown as `TImageException` — out of a destructor, i.e. `std::terminate` (`~TLevelWriter` is implicitly `noexcept`, so `noexcept(false)` on the override is not an option). `Tofstream` never throws when `fopen` fails, it only sets `failbit`, so the first throw is `TVariant::toStream`'s «write to stream failed», inside the destructor. Identical in OpenToonz master (`opentoonz/master:71`). On Ztoryc: an autosave to a Google Drive folder on Windows that refused the file closed the app (Messina, 2026-10-24, `Crash-20261024-165757`: `LevelUpdater::close` → `reset` → `~TLevelWriterTzm` → `terminate`). Reproduced on macOS with a probe against the real `libimage` writing to a missing folder: `terminating due to uncaught exception of type TImageException`, exit 134; after the fix exit 0 and no file left. Fix: the destructor catches everything, logs to `std::cerr`, and deletes the partial file — `LevelUpdater::close`, which writes over an existing level through a temporary, then throws «cant find!» normally and the original stays untouched. *(Reproduced and fixed on Ztoryc; the code is OpenToonz's, unchanged.)*
- ❓ **Three tool options are never remembered between sessions** — each has its `TEnv` variable, but it is either never written or only read back on one path:
  - Fill tool **Selective** — `tnztools/filltool.cpp`: `FillSelective` is declared, the `m_selective` branch of `onPropertyChanged` never assigns it, and `onActivate` has the read-back commented out (`//m_onlyEmpty.setValue(FillSelective ...)`, a leftover of the old property name).
  - Raster fill **Refer Visible** — `tnztools/fullcolorfilltool.cpp`: `FullColorFillReferenced` is declared and never read nor written.
  - Vector brush **Auto Fill** — `tnztools/toonzvectorbrushtool.cpp`: `V_VectorBrushAutoFill` is restored only in `loadLastBrush()`, which `onActivate` calls only when the preset is `<custom>`; with a brush preset chosen the option comes back off at every start (it is not part of the preset data).
  Fix on Ztoryc: write the variable in `onPropertyChanged`, read it back at first activation outside the preset branch. *(Diagnosed and fixed on Ztoryc; stock code — not yet verified on Tahoma2D stock.)*

#### 🆕 Found 2026-10-03

- ❓ **The Plastic skeleton-id curve interpolates, and the truncation picks the skeleton** — `tnzext/plasticskeletondeformation.cpp`: `skeletonId(frame)` returns `m_skelIdsParam->getValue(frame)` converted to `int`, and `setKeyframe(double)` keys that curve with the default interpolation. With keys 19 → 2 and 59 → 1 and a Linear segment between, every frame from 20 to 58 reads 1.98…1.02, i.e. skeleton **1** — the active skeleton depends on a LATER key; deleting it silently swaps the pose onto skeleton 2 (a twisted character). Measured on Ztoryc (CS2606 sh230, saved scene). Fix on Ztoryc: the curve is kept all-Constant, converting existing curves frame by frame so every integer frame keeps the skeleton it showed (`makeSkeletonIdsStep`, on load and after key writes). *(Diagnosed on Ztoryc; stock code.)*
- ❓ **Pasting keys on a column with no Plastic skeleton silently drops the pose** — `toonzlib/tstageobject.cpp`, `TStageObject::setKeyframeWithoutUndo(int, const Keyframe &)`: `if (m_skeletonDeformation) ... setKeyframe(k.m_skeletonKeyframe, ...)` — on a column without a deformation the plastic half of the key is discarded with no warning. Moving a stretch of Plastic animation onto a spare column and back leaves only the transform keys: the character stands still from there on. Lost a walk's ending on Ztoryc (CS2606 sh190, measured in the saved scene: transform keys at 63–93, plastic keys stopping at 57). Ztoryc's fix is at the paste/drag sites (`toonz/keyframedata.cpp` `losesPlasticPose`, `keyframeselection.cpp`, `xsheetdragtool.cpp`): refuse and warn. *(Diagnosed on Ztoryc; the drop is stock code. Upstream the cross-column key drag does not exist — the paste path is the one to propose.)*

#### 🆕 Found 2026-10-02

- ✅ **A mask column shares its cache alias with an ordinary column showing the same drawing** — `toonzlib/tcolumnfx.cpp`, `TLevelColumnFx::getAlias`: the alias is path + frame (+ render data + the masks the column *undergoes*), but not whether the column *is* a mask. A drawing used twice — the eye white shown in one column and, in another, as the clipping mask of the pupil — gives both columns one alias. Called as an ordinary layer (where it must draw nothing: `doCompute` returns unless `m_applyMask`/`m_plasticMask`), the mask column is served the eye white from the cache and draws it over the pupil. Only in some renders (output, not preview; depends on resolution), because whether the cache is hit depends on the tiles. Measured on Ztoryc (CS2606 sh160, layer-by-layer dumps of the sub-xsheet composite). Fix: append `maskcol` (+`_apply`/`_plastic`) to the alias of mask columns. *(Diagnosed and fixed on Ztoryc; stock code.)*
- ✅ **Raster clipping masks crop the wrong part of the mask image when scaled** — `toonzlib/tcolumnfx.cpp`, `TLevelColumnFx::doCompute`, raster branch: `assert(info.m_affine.isTranslation()); tileRectD += TPointD(lx_2 - a13, ly_2 - a23);`. A raster column used as a mask returns `canHandle() == true` when `m_applyMask` is set ("so it is not cached"), so it receives the WHOLE affine, scale included; the crop then ignores the scale (the assert is silent in release) and takes the wrong region of the mask image. Symptom: a clipped level (a pupil inside an eye) renders fine inside its sub-xsheet (scale 1) and vanishes in the main xsheet / final render when the character is scaled and the eye is off-centre in its image. Measured on Ztoryc with `tcomposer` (CS2606 sh160): mask shape 3092 px, region actually used 903 px → pupil erased. Fix: map the tile rect through `info.m_affine.inv()` (+2 px margin for the filter); identical to the old code when the affine is a translation. *(Diagnosed and fixed on Ztoryc; stock code — not yet reproduced on Tahoma2D stock.)*

#### 🆕 Found 2026-09-28

- ✅ **MEMORY LEAK: every `TXshSoundColumn::getCell` leaks a heap `TXshCell`** — `toonzlib/txshsoundcolumn.cpp`, `getCell()`: `TXshCell *cell = new TXshCell(soundLevel, ...); soundLevel->release(); return *cell;` — the cell is never deleted (the manual `release()` only compensates the level's reference count). Identical in Tahoma2D master and OpenToonz master. Any code that scans the xsheet cell by cell through sound columns leaks 48 bytes per cell: on a storyboard with three sound columns of 7,883 frames a working session reached **32 GB** — `heap` counted 87 million `TSmartPointerT<TXshLevel>` blocks (the leaked cells). Fix: a small per-thread ring of reused cells (no manual release; each slot holds a real reference, dropped when reused). *(Measured on Ztoryc; the leak is stock code — on stock it grows with every sound-column cell read, e.g. xsheet scrolling and scans.)*
- ❓ **Every icon/thumbnail render builds a new offscreen GL context** — `toonzlib/toonzscene.cpp`, `ToonzScene::renderFrame` → `TOfflineGL::TOfflineGL` → `QtOfflineGL::createContext` → `QOpenGLFramebufferObject` → `QOpenGLFunctions::initializeOpenGLFunctions` (every GL symbol resolved again through `dlsym`). Measured with `sample` on macOS (Apple M4): ~80% of a storyboard thumbnail render is context creation, not drawing. Reusing one context (or a small pool keyed by size) would make every icon generator faster. *(Diagnosed on Ztoryc, not measured on stock; performance, not a bug.)*

#### 🆕 Found 2026-09-27

- ✅ **CRASH: tool option controls never unregister from the tools' properties** — `include/tproperty.h`, `common/tproperty.cpp`. Every `ToolOptionControl` subclass calls `m_property->addListener(this)` in its constructor (`tnztools/tooloptionscontrols.cpp`, 15 sites) and nothing ever calls `removeListener`. The tools — and their properties — live for the whole session; the tool options bars do not (one per room, rebuilt when rooms are re-applied). A destroyed bar leaves its controls registered, and the next `notifyListeners()` calls freed memory. **Caught under lldb** (debug build, MallocScribble/PreScribble): crash in `TProperty::notifyListeners` from `PlasticTool::onSelectionChanged` on a column switch, the property (`vertexName`) had 8 listeners, the first pointing at reallocated memory (`0xaaaaaaaa…`). Fix at the root, for every control: `TProperty::Listener` keeps the properties it listens to and unregisters in its destructor (inline — a nested class is not exported from the DLL on Windows); `~TProperty` removes itself from its listeners; copy/assignment keep the old semantics with the bookkeeping; `notifyListeners` iterates a copy. *(Our trigger was Ztoryc re-applying rooms on opening a character scene; the missing unregister is stock code — to reproduce on stock: rebuild a room's tool options bar, then change a tool property.)*
- ❓ **PSD layer load leaves the file open on failure** — `common/psdlib/psd.cpp`, `TPSDReader::load`. `openFile(); doImage(); fclose(m_file);` all inside a `try` whose `catch (...)` swallows: if `doImage` throws, `fclose` is skipped. On Windows the PSD stays locked — also for Photoshop. Fix: `m_file = nullptr` after the normal close, `fclose` in the `catch` when still open. *(Diagnosed by review, not reproduced.)*

#### ✨ New (2026-10-11)

- ⚠️ **Use-after-free in the palette viewer when a scene from another project
  is opened** — `toonz/iocommand.cpp`, `IoCmd::loadScene()`, the
  `if (sceneProject && !sceneProject->isCurrent())` block
  (`upstream/master:2019`). It calls `FullColorPalette::instance()->clear()`,
  which releases the raster palette — but on an empty column, with autocreate on
  and raster as the default level type, `TApp::updateCurrentLevel()`
  (`tapp.cpp:~447`) has made **that very palette** the current level palette.
  Measured: same address, refcount 1, so `clear()` deletes it while the palette
  viewers still hold a raw `TPalette::Page*`. Any repaint before the load ends
  reads freed memory, and the load itself opens one: the «It is not possible to
  load file» box (`ToonzScene::loadResources`) runs its own event loop. Caught
  under lldb in `PageViewer::paintEvent` (`paletteviewergui.cpp:624`) with the
  palette pointer `0x0053002000300033` — UTF-16 text, the freed block reused.
  Fix: `getCurrentLevelPalette()->setPalette(nullptr)` right before the
  `clear()`. Ztoryc `e3ea681fc` (branch `fix/palette-uaf-project-switch`,
  `f3bb464fb`). The `clear()` in `newScene()` (`upstream/master:1417`) has the
  same shape, not seen crashing. *(Diagnosed and fixed on Ztoryc; code identical
  upstream, **not yet reproduced on stock**: needs a scene from another project
  with a missing file, opened while an empty column is current, and a repaint
  during the load — intermittent, it took a macOS privacy prompt to trigger it
  reliably.)*

---

- ⚠️ **`PageViewer` draws a palette it does not own** — `toonzqt/paletteviewergui.cpp`,
  `PageViewer::setPage` / `paintEvent`. The viewer keeps only a raw
  `TPalette::Page *m_page`; any palette freed elsewhere while shown is painted
  from freed memory. Two crashes on Ztoryc on 2026-10-11: the project switch
  above, and one opening a scene (after the load, in the main loop: the page's
  style ids were garbage), not reproduced. Fix: the viewer also holds a
  `TPaletteP` to the palette of its page (it cannot be freed while shown); a
  diagnostic line is written when the viewer is its last holder. Ztoryc
  `e32b865c3`. Generic hardening, independent of the cause. *(Not reproduced
  on stock.)*

---

#### ✨ New (2026-10-13)

- ❓ **Animate tool: Flip H / Flip V obey «Maintain»** — `tnztools/tooloptions.cpp`,
  `ArrowToolOptionsBox::onFlipHorizontal()` / `onFlipVertical()`. The buttons type
  `-value` into the Scale field and emit `measuredValueChanged`, so the field's
  scale constraint applies: with «Maintain: A/R» a horizontal flip also flips
  vertically (a 180° turn), with «Mass» the other axis is recomputed. In
  Photoshop, Harmony and Moho a flip is its own command, independent of the
  proportion lock. Fix: set both fields' scale type to None for the flip and
  restore it from the combo. Ztoryc `780b2a6cb`.
  *(Code identical upstream; trivially reproducible.)*

- ⚠️ **Paste keys on an EMPTY key selection overflows the stack** —
  `toonz/keyframeselection.cpp`, `TKeyframeSelection::pasteKeyframesWithShift()`
  (`upstream/master:439`), and `toonz/keyframedata.cpp`,
  `TKeyframeData::getKeyframes(std::set<Position>&)` (`upstream/master:211`).
  Copy guards on `isEmpty()`, Paste does not, and `enableCommands()` keeps
  Paste enabled while the key selection is current but empty (a click on a
  cell without keys empties it); `unselectLockedColumn()` can empty it too.
  `getKeyframes()` then reads the anchor row/column from `positions.begin()`
  of an empty set — garbage — and `setKeyframes()` asks `getStageObject()` for
  a column around 87000, which creates every lower column recursively
  (`tstageobjecttree.cpp:214`) until the stack overflows. Crash on Ztoryc on
  2026-10-13 (macOS report: 87015 nested `getStageObject` frames under
  `pasteKeyframesWithShift`). Fix: return when the selection is empty after
  `unselectLockedColumn()`, and the same guard in `getKeyframes()`. Ztoryc
  `3e098e6bc`. *(Cause from the crash report and the code, not caught under
  lldb; code identical upstream.)*

- ❓ **MP4 export never uses x264: `libxh264` is a typo** — `image/ffmpeg/tiio_mp4.cpp`
  (`upstream/master:115-117`): the H.264 fallback checks and passes `libxh264`, which
  no ffmpeg build has (`libx264`). When `libopenh264` is missing, no `-c:v` is given
  and ffmpeg's default MP4 encoder is used: MPEG-4 Part 2 (`mp4v`), which some
  editors do not decode. Fix: `libx264`, and ideally a hardware fallback
  (`h264_videotoolbox` on macOS, `h264_mf` on Windows) before the default. Seen on
  Ztoryc 2026-10-13 (bundled ffmpeg has only `h264_videotoolbox`). *(Code identical
  upstream.)* **Fixed in Ztoryc `a4ea2f441` (2026-10-14):** first available of
  `libx264`, `libopenh264`, `h264_videotoolbox`, `h264_mf`; verified on macOS
  (H.264 High, opens in DaVinci Resolve and FilmCraft). Windows not yet verified.

#### ✨ New (2026-10-12)

- ❓ **Saving a sub-xsheet as a scene copies every Cast folder of the parent,
  empty** — `toonzlib/levelset.cpp`, `TLevelSet::saveFolder()`. With a save set
  (the sub-xsheet's levels, `ToonzScene::save(fp, subxsh)`), the levels are
  filtered but the folders are not: every folder of the parent scene's Cast is
  written, most of them with no level in them. On a film-length scene with one
  folder per character, every saved sub-xsheet lists all the characters in its
  Cast. Fix: with a save set, skip a non-default folder that would hold no saved
  level at any depth; a normal save still keeps empty folders the user made.
  Ztoryc `686d3bcf2`. *(Code identical upstream; trivially reproducible:
  put a level in a Cast folder, save another sub-xsheet as scene, look at its
  Cast.)*

- ❓ **«Sync with Play Range» does not reach the render range** —
  `toonz/outputsettingspopup.cpp`, `OutputSettingsPopup::onSyncWithPlayRangeChanged()`
  (`upstream/master:334`). Ticking the box copies the play range into the
  Start/End **fields** with `setValue()`, which does not emit
  `editingFinished`: the output properties keep the old range, and the render
  uses it. Two related gaps: the flag is a global preference
  (`SyncOutputWithPlayRange`) that reaches the scene's output properties only
  when the popup is opened (`updateField`), so `XsheetGUI::setPlayRange()`
  does not sync before that; and on opening, a range already saved in the
  scene is shown instead of the play range even with the box ticked. Seen on
  Ztoryc (Out marker at 175, popup and render at 102). Fix: write
  `getProperties()->setRange()` on tick, pull the play range on open when
  synced, and let `setPlayRange()` honour the global preference too
  (`XsheetGUI::isOutputSyncedWithPlayRange()`). Ztoryc `1ed7acfce`.
  *(The tick part reads identical upstream; not yet reproduced on stock.)*


- ⚠️ **Plastic tool options box reads a vertex of the wrong skeleton on a column
  switch** — `tnztools/plastictool.cpp`, `PlasticToolOptionsBox::updateControls()`
  and `canSetInterpolation()` (`upstream/master:642` and `:730`):
  `sd->vertexDeformation(skelId, m_svSel)`. `PlasticSkeletonDeformation::
  vertexDeformation(int, int)` (`tnzext/plasticskeletondeformation.cpp:853`)
  does `skeleton(skelId)->vertex(v)` with no check, and the options box runs it
  from `xshLevelSwitched` — i.e. while the current column is switching, when
  `::skeletonId()` already answers for the new column and the selection still
  belongs to the old one. Three SIGSEGV on Ztoryc on 2026-10-12, all in
  `updateControls()` right after `TApp::onColumnIndexSwitched()`, from three
  triggers: a column header click, a click on a connected column's skeleton
  (Ztoryc-only feature), and the undo of a Plastic animation
  (`AnimateValuesUndo::undo` → `TemporaryActivation`, which exists upstream).
  Fix: look the vertex up only if the skeleton exists and the index is a valid
  node (`vertices().nodesCount()` / `isValid(v)`), else no deformation for that
  instant. Ztoryc `40c2d5c7b` (`selectedVertexDeformation`). *(Cause from the
  three crash logs, **not caught under lldb**; the fix writes
  `crash/plastic_watch.log` when it triggers, which will confirm it. Upstream
  trigger to try: Plastic Animate, select a vertex, then undo an animation
  change made on another column with a skeleton.)*

- **`InsertUndo` reads `m_containsSoundColumn` uninitialised** —
  `toonz/cellselection.cpp`, `InsertUndo::InsertUndo` (`upstream/master:528`):
  the member is only ever set to `true`, never initialised, so undo/redo of
  Insert Cells may emit `notifyXsheetSoundChanged()` at random. Fix: initialise
  it to `false` in the constructor's list. Ztoryc `ddd481902` (found while
  merging the FLA import). *(Read in the code, upstream line identical; no
  visible symptom reproduced.)* Small, safe, for Tahoma2D.

- **OpenToonz drawing assistants: a new option terminates the app** —
  `tnztools/assistant.cpp`, `TAssistantBase::updateProperty()` /
  `onPropertyChanged()` (OpenToonz master). The first write of an assistant
  field (`data()[name]`) creates it empty and notifies; the reload sets the
  empty value on the property: a `TIntProperty` whose range starts at 1 throws
  `RangeError` (uncaught → terminate), and a `TEnumProperty` falls back to its
  first item, so the first choice of a new option is lost. Fix: crop values
  and ignore unknown enum values on reload, read the property before touching
  `data()[name]`. Ztoryc `9ec4f3081`. *(Reproduced with a probe against the
  bundle dylibs, `reference/test_projects/assist_crash_2026-10-20`: old code
  terminates, fixed code stores the value. In OpenToonz the stock assistants
  have no option with a range starting above 0, so it may only bite new
  options — verify on stock before proposing.)* For OpenToonz.

- **A damaged compressed file hangs the reader forever** —
  `common/tstream/tstream.cpp`, `lz4decompress()` and `TIStream::TIStream`
  (stock OpenToonz and Tahoma2D, same code). Every `TIStream` on a file that
  starts with `T` takes the LZ4 path: today that is the Plastic `.mesh` files
  (`tiio_mesh.cpp:41` writes them compressed) and any scene saved compressed.
  A header that declares a decompressed size smaller than the data makes
  `LZ4F_decompress` return with nothing read and nothing written, and the
  `while (in_len)` loop never ends. The same constructor also reads the sizes
  into uninitialised variables when the header is cut short, sizes the buffer
  from a declared length with no bound (a negative `TINT32` becomes a huge
  `size_t`), and decompresses a payload cut short from uninitialised memory.
  Fix: stop the loop when there is no progress, initialise the header fields,
  refuse an unknown byte-order mark, bound the sizes (compressed ≤ 100M,
  decompressed ≤ 256M and ≤ 256 × compressed + 1024), check `malloc`, the
  bytes read and `bad_alloc`. Taken from groundzero (OpenAnimationLibrary,
  PR #94 and its earlier `3d7526bb`), BSD. Ztoryc commit after `46a647a03`.
  *(Reproduced with a probe against the bundle dylibs: a `.mesh` declaring 10
  bytes for 20 KB of data hangs the old library and is refused by the new
  one; four other damaged headers refused; two real ZtoRig meshes open the
  same with both. Not tried on stock, the code is identical.)* For OpenToonz
  and Tahoma2D.

### A keyboard shortcut crashes the app until the mouse has entered a timeline

**Symptom:** pressing O (Set Stop Marker) in a room with no Xsheet or Timeline panel: SIGSEGV in `QWidget::update()`, at address 0x28.
**Where:** `toonz/sources/toonz/xsheetcmd.cpp`, `TApp::instance()->getCurrentXsheetViewer()->update()` in the marker, preview and tag commands; also `columncommand.cpp` and `keyframeselection.cpp`.
**Root cause:** `TApp::m_xsheetViewer` is only set in `XsheetViewer::enterEvent`, so it stays null until the mouse enters a timeline. The commands have shortcuts and dereference it unchecked.
**Fix:** check for null in the commands; they fall back to the current xsheet and frame.
**Commit:** `9d97abc0e`.
**Verified on stock:** no. Diagnosed from a Ztoryc crash report (2026-11-06); the same unchecked calls are in Tahoma2D `upstream/master` (`0ca33cb8a`). OpenToonz not checked.

### The same shortcuts crash once the "current" timeline has been destroyed

**Symptom:** pressing I (Set Start Marker) after an Xsheet/Timeline panel was closed or rebuilt: SIGSEGV in `QWidget::update()` from `updateCurrentXsheetViewer()` (`xsheetcmd.cpp`). It is the twin of the entry above: there the pointer is null, here it points to freed memory, so the null checks don't help.
**Where:** `toonz/sources/toonz/xsheetviewer.cpp`, `XsheetViewer::~XsheetViewer()`; the pointer is set in `XsheetViewer::enterEvent`.
**Root cause:** `TApp::m_xsheetViewer` is a raw pointer that nothing clears when that viewer is destroyed.
**Fix:** the destructor sets it back to null if it points to itself. The two column-header combos that read colours from it unchecked (`ChangeObjectParent::refresh`, `ChangeObjectHandle::refresh` in `xshcolumnviewer.cpp`) now return early when it is null: before, they only worked because the freed memory was still readable.
**Commit:** `0e1f8665a` (2026-12-03, local; pushed with the next push).
**Verified on stock:** no. Diagnosed from a Ztoryc crash report (2026-12-03); the destructor is the same in Tahoma2D `upstream/master`. OpenToonz not checked.

### Quitting with an unsaved task list: Cancel in the Save dialog still quits

- **Symptom:** quitting with a modified task list asks «Do you want to save your changes?». Choosing Save opens the file dialog; cancelling it quits anyway and the list is lost. Closing the question box (Esc) also quits, as if Discard had been chosen. Seen by Franco in Ztoryc on 2026-12-06; he reports the same behaviour in Tahoma2D.
- **File:** `toonz/sources/toonz/batches.cpp`, `BatchesController::onExit` (`ret = true; if (answer == 3) ret = false; else if (answer == 1) save();`).
- **Root cause:** `save()` → `saveas()` → `SaveTaskListPopup::exec()` returns nothing, and `onExit` never checks whether the save happened. `MsgBox` returns 0 when the box is closed, and 0 falls through to "quit".
- **Fix:** after `save()`, keep the app open if the list is still dirty; treat 0 like Cancel.
- **Status:** fixed in Ztoryc (uncommitted at the time of writing, session 2026-12-06). Which «Cancel» Franco pressed is deduced, not observed. Not yet verified on stock Tahoma2D by reading or running its code.

### A closed Tasks panel stays registered with the render queue: crash at the next notify

**Symptom:** SIGSEGV in `notifyObserver()` (batches.cpp) called from `BatchesController::notify()`. In Ztoryc it happened at «Render, Then Quit» (2026-12-06, sh040): `MainWindow::closeEvent()` -> `askAboutRenderQueue()` -> `BatchesController::startQueued()` -> `notify()`.
**Where:** `toonz/sources/toonz/tasksviewer.cpp`, `TasksViewer::TasksViewer()` calls `BatchesController::instance()->attach(this)`; `TasksViewer::~TasksViewer()` is empty.
**Root cause:** the observer is never detached. Once a Tasks panel is destroyed (a floating one closed, a room removed), `m_observers` keeps a pointer to freed memory, and any later `notify()` calls a virtual on it.
**Fix:** `BatchesController::instance()->detach(this);` in the destructor.
**Commit:** not yet committed (2026-12-06).
**Verified on stock:** no, read from Tahoma2D `upstream/master` (destructor `{}`, no `detach` anywhere in the file). In stock the crash needs a `notify()` after a Tasks panel was closed (another Tasks panel, or a render task added); in Ztoryc the render queue at quit makes it much more likely. Crash diagnosed from the crash report, aligned against the rebuilt binary (offsets shifted; the only alignment where both frames make sense puts frame 0 in `notifyObserver` and frame 1 right after the observer call in `startQueued`), not yet reproduced under lldb. OpenToonz not checked.

### Render crash: a sub-pixel sliver of a level rounds to an empty tile

**Symptom:** SIGSEGV in `TRaster::getBounds()` (address 0x14) on a render worker thread, from `TRasterFx::applyAffine()` called by `TLevelColumnFx::doCompute()`. Seen once rendering a scene from the app with a second camera (Ztoryc 0.20.1, 2026-12-04); the same render from the app and from `tcomposer` then completed fine, so it is intermittent.
**Where:** `toonz/sources/toonzlib/tcolumnfx.cpp`, `TLevelColumnFx::doCompute()`, after "Should the intersection be void, return".
**Root cause:** the emptiness check is done on the floating-point intersection, but the tile is then built from the rounded rect `tround(x0) .. tround(x1) - 1`. An intersection thinner than about a pixel passes the check and rounds to an empty rect; `TRaster::extract()` returns a null raster for it, and `applyAffine()` reads its bounds.
**Fix:** return when the rounded rect is empty, and when `extract()` gives no raster. Nothing would have been drawn there anyway, so the image does not change.
**Commit:** not yet committed (2026-12-04).
**Verified on stock:** no, and not reproduced on Ztoryc either: diagnosed from the crash report and the code. The same lines are in Tahoma2D `upstream/master`. In Ztoryc it is probably more frequent because of the non-translation branch added above it (inverse affine plus 2 px margin), which gives fractional tile edges. OpenToonz not checked.

### First save of a named scene asks to overwrite each of its PSD group levels with itself

**Symptom:** a scene created and named in the Startup popup, project with scene subfolders, a PSD already in `extras/<scene>/` imported as groups: at the first save, one "File …/extras/<scene>/X#<group>#group.psd already exists. Do you want to overwrite it?" dialog per group.
**Where:** `toonz/sources/toonz/iocommand.cpp`, `IoCmd::takeCareSceneFolderItemsOnSaveSceneAs()`, the `changedFolderLevels` loop.
**Root cause:** the popup gives the scene its path before it is ever saved, so the first save goes through the "save as" branch with old name == new name. The destination computed for each level is the level's own file; `doesExistFileOrLevel()` finds it and asks. (A first diagnosis here — "the first group copies the file, the next ones find the copy" — was wrong: measured with a probe linked to the real libraries.)
**Fix:** `if (fp == scene->decodeFilePath(level->getPath())) continue;` before the existence check. "Don't Overwrite" used to skip copying Ztoryc's mouth map as well.
**Side finding, not fixed:** `TSystem::copyFileOrLevel()` on a `X#group#group.psd` path fails (it copies the literal name), so when the copy is really needed (Save As to another scene name) a grouped PSD is not copied. Measured with the same probe; not tried in the app.
**Commit:** not yet committed (2026-12-05).
**Verified on stock:** no; the loop and the popup order are the same in Tahoma2D `upstream/master`. OpenToonz not checked.

### Startup popup: cancelling "save changes?" renames the open scene instead of creating a new one

**Symptom:** with a modified scene open, create a scene from the Startup popup and answer Cancel to "save the changes?": no new scene is created, and the open scene takes the new name, so its next save writes it under that name.
**Where:** `toonz/sources/toonz/startuppopup.cpp`, `StartupPopup::onCreateButton()`: `CommandManager::instance()->execute(MI_NewScene);` then `getScene()->setScenePath(scenePath);`.
**Root cause:** `IoCmd::newScene()` returns in silence when `saveSceneIfNeeded()` is cancelled, and the popup goes on to rename whatever scene is open.
**Fix:** remember the open scene before `newScene()` and stop if it is still the same one afterwards.
**Commit:** not yet committed (2026-12-05). Found because in Ztoryc a storyboard ended up saved as a new character scene: the log shows no new scene was ever created, so this cancelled (or failed) save is the likely path. Ztoryc also has a Ztoryc-only variant (the Startup popup reopened in DefaultMode, from the standalone Production room or Windows > Startup Popup, renamed the open scene without asking); fixed together, not upstream.
**Verified on stock:** no, read from Tahoma2D `upstream/master`. OpenToonz not checked.

### Create Mesh has no undo, and wipes the whole undo history

**Symptom:** after Create Mesh (Plastic), ⌘Z / Ctrl+Z does nothing — and every earlier step is gone from the history too.
**Where:** `toonz/sources/toonz/meshifypopup.cpp`, `MeshifyPopup::apply()` (around line 829): `TUndoManager::manager()->reset()` with the original comment "this operation CURRENTLY HAS NO UNDO".
**Root cause:** not a bug but a gap left on purpose: no undo was ever written, so the command clears the stack instead.
**Fix:** a `CreateMeshUndo` for the plain case — new mesh columns and new mesh levels only. Undo gives each texture column back its own parent and parent handle, removes the mesh columns (by final index, descending) and takes the new `_mesh` levels out of the cast; redo puts the same column objects and levels back. An `UpdateMeshUndo` does the same for updating an existing mesh (previous mesh frames kept and put back). Overwriting an existing mesh level (which may delete a file on disk) and filling an existing mesh column still have no undo and still call `reset()`.
**Commit:** `447a97b03` and the update undo right after it (2026-11-19). The undo keeps the xsheet it was made in, so ⌘Z after leaving a sub-xsheet acts on the right one; parents are restored before removing columns and set after inserting them (indices are the final ones). Tested by hand on Ztoryc: single and multiple columns, undo/redo, Plastic tool active, update case still clearing.
**Verified on stock:** no. The same `reset()` is in Tahoma2D `upstream/master` (`0ca33cb8a`) and in OpenToonz `master`. For both.

### macOS with a system SuperLU compiles against the bundled 4.1 headers

**Symptom:** none visible yet — it is latent. On macOS with `WITH_SYSTEM_SUPERLU=ON` (needed on Apple Silicon, where the bundled `libsuperlu_4.1.a` is `i386 x86_64` only), the build links Homebrew's SuperLU 7 but may compile `tlin_superlu_wrap.cpp` against the 4.1 headers. Those declare `dgstrf()` without the `GlobalLU_t` argument (added in 5.0): the call would compile and then run with the wrong signature, inside Plastic's mesh deformation.
**Where:** `toonz/sources/tnzext/CMakeLists.txt` (~line 98): `if(BUILD_ENV_MSVC OR BUILD_ENV_APPLE)` always adds `thirdparty/superlu/SuperLU_4.1/SRC` on Apple. `toonz/sources/CMakeLists.txt` (Apple branch, ~line 431 upstream): `set(SUPERLU_INCLUDE_DIR ${SUPERLU_INCLUDE_DIR}/superlu)` — Homebrew's SuperLU 7 keeps its headers flat in `include/`, so that path does not exist.
**Root cause:** the Apple include setup assumes the bundled library. With a system one, the right headers win only if `/opt/homebrew/include` happens to come earlier on the include path, through some other package.
**Fix:** the 4.1 `SRC` include only when `NOT WITH_SYSTEM_SUPERLU`; `/superlu` appended only when `${SUPERLU_INCLUDE_DIR}/superlu/slu_ddefs.h` exists. The wrapper already handles both APIs through `SUPERLU_MAJOR_VERSION`.
**Commit:** `746ef3d61` (2026-11-19). Checked on the compile command (no `SuperLU_4.1` left) and by hand: Create Mesh and Plastic deformation on Apple Silicon.
**Verified on stock:** no — read on `upstream/master`, which defaults to the bundled SuperLU on Apple and so does not hit it unless built for arm64 with the system library. The same lines are in groundzero (OpenToonz fork), where the Apple Silicon draft PR #176 carries the same fix.

### A numbered still with an underscore ("BG_2.png") loads with no frames: red column

**Symptom:** with the project's file-path rule on Standard, loading or importing a single PNG named `NAME_<number>.png` (`BG_0.png`, `BG_2.png`) gives a red cell: the level has no frames and the cell points at frame 1. Importing it copies nothing (`unable to read directory content`). Without the number (`BG.png`) it works.
**Where:** `toonz/sources/common/timage_io/tlevel_io.cpp`, `TLevelReader::loadInfo()` (~line 119); `toonz/sources/common/tsystem/tsystem.cpp`, `doesExistFileOrLevel`, `copyFileOrLevel_throw`, `renameFileOrLevel_throw`, `removeFileOrLevel_throw`, `hideFileOrLevel_throw`, `moveFileOrLevelToRecycleBin`.
**Root cause:** `TSystem::readDirectory` groups `BG_2.png` as `BG..png` (`son.withFrame()` writes the dot), and that grouped name is what the browser and the import hand over as the level. The file's own `getLevelName()` keeps the underscore, `BG_.png`. Every "is this file part of the level" test compares the two by name, so none matches: zero frames on load, nothing copied on import. With no frames, `TXsheet::exposeLevel` falls back to `TFrameId(1)`, which does not exist.
**Fix:** a file also belongs to the level when it is numbered (`getDots() == ".."`) and its grouped name, `withFrame().getLevelNameW()`, equals the level's. One helper in `tsystem.cpp` for the six functions, the same test in `loadInfo`. The frame keeps its own separator and padding, so `BG..png` + frame 2 reads back as `BG_2.png` (checked with a probe on the real path code: `TEST_0.png`, `TEST_2.png`, `TEST_0001.png`).
**Commit:** `04ea227d5` (2026-11-24). Tested on Ztoryc in a test project, and by Franco at Cascina (`VIRGO_EXT_0.png` reimported): Load and Import of `TEST_0.png` and `TEST_2.png` show the image, the cell is the file's own frame (`0000`), and it survives save and Revert Scene.
**Verified on stock:** no — read on `upstream/master`: `getLevelNameW()` keeps the `_`, and the grouping and the comparisons are the same. Found at Cascina (`VIRGO_EXT_0.png`, and `VIRGO_INT_2.png` likely too).

### Scene icons never show Plastic-deformed characters

**Symptom:** the icon of a scene (sceneIcons/, made at save) shows sets and props but no Plastic character: without the deformation the mesh carries the drawing and nothing is drawn.
**Where:** `toonz/sources/toonzlib/stagevisitor.cpp`, `RasterPainter::onImage` (`!m_vs.m_forSceneIcon`, «12/1/2018 … unknown error with opengl contexts»); `toonz/sources/toonzlib/toonzscene.cpp`, first `renderFrame`.
**Root cause of the 2018 error:** the icon's `TOfflineGL` context has no display-lists space, so `TTexturesStorage` reads the viewer's textures (space 0) and makes «temporary» ones that are later unbound in whatever context is current — the viewer's. Re-enabling the deformation alone made characters vanish from the viewer after a save.
**Fix:** `renderFrame` registers the icon's context as a space of its own (a non-owning proxy: `TGLDisplayListsManager::releaseContext` never deletes proxies — `if (!m_proxy) delete` is inverted, a second, separate bug) and releases it in that context before it goes; the deformation is allowed for icons made on the gui thread.
**Commit:** `a50fe0c07` (2026-11-26). Tested by Franco on macOS (Cascina shots): icons show the characters, the viewer keeps them.
**Verified on stock:** no — same code in Tahoma2D `upstream/master` and OpenToonz. Not tested on Windows/Linux.

### Windows: a nested renderFrame leaves no OpenGL context current

**Symptom:** latent. On Windows, `ToonzScene::renderFrame(ras, row, xsh, placedRect, aff)` creates its own `TOfflineGL`, and at the end calls `doneCurrent()`. When it is called from INSIDE another offline render (a Plastic character in a sub-scene: `texture_utils::getTextureData` → `renderFrame`), the caller's context is no longer current and the rest of its drawing goes nowhere.
**Where:** `toonz/sources/toonzlib/toonzscene.cpp`, second `renderFrame` (Windows branch).
**Fix:** remember `currentOfflineGL` before, make it current again after (`b9e680e9e`, 2026-11-26). On macOS/Linux the function already reuses the caller's context (Ztoryc fix of 2026-08-18 restores its framebuffer).
**Verified on stock:** no, and **not tested on Windows** — read in the code. Found while trying to deform Plastic characters in scene icons (reverted: see the note in `stagevisitor.cpp`).

### Crash at scene opening: two threads rebuild the same stage object's keyframe cache

**Symptom:** SIGSEGV in `TStageObject::updateKeyframes` (inside `std::map<int, Keyframe>` insert), on the main thread (viewer paint) or on a `QThread` worker. Mostly right after a scene opens, when a modal dialog lets the viewer and the icons draw. Ztoryc saw it five times in two days (sh030 ×4, sh280).
**Where:** `toonz/sources/toonzlib/tstageobject.cpp`, `TStageObject::lazyData() const` (`tcg::invalidable`, check-then-build, no lock). The second thread is `XsheetIconRenderer::run` (`toonzqt/icongenerator.cpp:911`): a sub-xsheet icon is rendered on a worker from the LIVE xsheet (`ToonzScene::renderFrame` → `Stage::visit` → `getSO` → `paramsTime` → `lazyData`), while the viewer does the same on the gui thread. The macOS report (27/11 22:48) shows both threads inside `updateKeyframes` at the same moment.
**Fix:** a recursive mutex around the rebuild in `lazyData() const` and in the public `updateKeyframes()` (recursive: a rebuild asks for its parents'). It serializes the rebuild, which is the crash seen. It does NOT make the whole stage thread-safe: a worker still reading a map that the gui thread invalidates and rebuilds after a key edit is possible, only much rarer. The real fix is an icon renderer that does not read the live xsheet.
**Commit:** pending (2026-11-27). **Verified on stock:** no — same code in Tahoma2D and OpenToonz. Not reproduced at will.

### A movie's thumbnail extracts the whole movie to disk

**Symptom:** opening a file browser on a folder that holds a movie (.mov/.mp4/.webm/.avi) starts ffmpeg extracting **every** frame of it to the ffmpeg cache, just to draw the icon. An 800 MB .mov wrote over 2 GB in five minutes and made the machine crawl; the user had not touched the file (2026-12-02).
**Where:** `toonz/sources/toonzqt/icongenerator.cpp`, `IconGenerator::generateRasterFileIcon` → `TLevelReader*::load` (`image/ffmpeg/tiio_ffmpeg.cpp`, `tiio_mp4.cpp`, `tiio_ff_mov.cpp`, `tiio_webm.cpp`): the first `load()` calls `Ffmpeg::getFramesFromMovie()`, which dumps all frames.
**Fix:** for movie types the icon asks ffmpeg for that one frame (`-frames:v 1`, `select=eq(n,N)` for a given frame, scaled to icon size) into a temporary PNG, through `ThirdParty::runFFmpeg` (`17adbe816`, 2026-12-02).
**Verified on stock:** no — read in the code; the extraction path is the same in Tahoma2D. Not yet tested in the app.

---

### Crash re-importing a PSD after undo: a level ends up half-inserted in the scene's level set

**Symptom:** SIGSEGV in `loadLevel()` (`iocommand.cpp`, `xl->getSimpleLevel()` on a freed level), from `loadPSDResource()`. Seen in Ztoryc 0.20.1 (2026-12-07): a PSD background already in the scene, modified in Krita and imported again (Load As Columns, Expose in a Sub-Scene, groups as columns in a sub-scene). Reproduced on demand: import the PSD, Cmd+Z, import it again.
**Where:** `toonz/sources/toonzlib/levelset.cpp`, `TLevelSet::removeLevel()` and `TLevelSet::insertLevel()`.
**Root cause:** two levels can share a name (re-importing a PSD makes a twin, because the import looks the level up by its layer-ID path while the stored one has a layer-name path). `removeLevel()` erased the name-table entry by name alone, taking away the twin's entry. Later `TXshSimpleLevel::setPath()` renames the new PSD level through `renameLevel()` before `ToonzScene::loadLevel()` inserts it, which writes it in the name table only; `insertLevel()` then found the name and returned true without adding it to `m_levels`, so nobody held a reference. A PSD is read-only, so the import makes a temporary `TLevelSet` for `VersionControlManager::setFrameRange()`, whose `removeLevel(…, true)` released the level: freed while the xsheet still used it.
**Fix:** `removeLevel()` erases the name entry only if it points to this level; `insertLevel()` returns early only if the level is really in `m_levels` as well.
**Side findings, not fixed:** every re-import of the same PSD duplicates its levels (path mismatch above, stock behaviour); Cmd+Z after a sub-scene PSD import removes the levels but leaves the sub-scene cell.
**Commit:** not yet committed (2026-12-07).
**Verified on stock:** no; reproduced on Ztoryc under lldb (crash before the fix, no crash after; save and reopen fine). The same code is in Tahoma2D `upstream/master`. OpenToonz not checked.

### Importing a PSD as columns overwrites or interleaves the scene's existing columns

**Symptom:** a multi-layer PSD imported as columns gets its columns mixed with the ones already in the scene (A, layer1, B, layer2, C), and the first frames can land in a column that already holds another level. With "Expose in a Sub-Scene" the sub-xsheet cell is written straight into the current column; on a sound or note column the write fails in silence and leaves an orphan sub-xsheet.
**Where:** `toonz/sources/toonz/iocommand.cpp`, `loadPSDResource()` and `createSubXSheetFromPSDFolder()`.
**Root cause:** both write with `xsh->setCell(…, col0, …)` without checking that `col0` is free, then `col0++` moves onto the next existing column. `beforeCellsInsert()`, which other imports use, only checks the rows being filled.
**Fix:** a helper `makeRoomForPsdColumn()` before each write: if `col0` is not empty, insert an empty column (next to the current one for the first PSD column, right after the previous PSD column for the others).
**Commit:** not yet committed (2026-12-07).
**Verified on stock:** no; verified on Ztoryc in both modes (sub-scene: new column next to the current one, current column untouched; plain columns: 21 consecutive new columns, the existing ones shifted right, none overwritten). Same code in Tahoma2D `upstream/master`. OpenToonz not checked.

### Save All silently skips a level whose file is missing (lost meshes)

**Symptom:** a mesh level (any simple level, in fact) whose file is not on disk is not written by Save All if it is not flagged as modified. The scene is saved pointing to a file that never existed, with no warning; on reopen the column is red. Seen on a real production: two characters' meshes, one written and one not, in the same Save All.
**Where:** `toonz/sources/toonzlib/txshsimplelevel.cpp`, `TXshSimpleLevel::saveSimpleLevel()`.
**Root cause:** `SceneLevel::save()` does call `TXshSimpleLevel::save()` when the file is missing, but `saveSimpleLevel()` writes only if the level's dirty flag is set, and then only the frames `ImageManager` reports as modified. A clean level with no file writes nothing; `getDirtyResources()` sees a clean level and reports nothing.
**Fix:** if the destination file does not exist and the level has frames, treat it as modified and write every frame from memory (`isLevelModified = true`, `fileOrLevelRemoved = true`). It cannot overwrite anything, since there is no file.
**Side finding, not fixed:** in `createMeshLevel()` (`meshifypopup.cpp`) the alternative path is built from the decoded `origPath`, so the "Choose a different path" option shows (and stores) an absolute path instead of `+extras/...`.
**Commit:** not yet committed (2026-12-07).
**Verified on stock:** no; reproduced on Ztoryc (scene open, mesh file removed, Save All: scene saved, mesh not written, no warning) and fixed (the missing mesh rewritten at the next Save All, on the real project). Same code in Tahoma2D `upstream/master`. OpenToonz not checked.

### File Browser crash collapsing a folder (use-after-free through a Qt signal reference)

**Symptom:** clicking a folder in the File Browser tree to collapse it crashes in `DvDirModelNode::getChildCount()` called from `DvDirTreeView::onCollapsed()`, with `this` = freed memory (0x5555… under MallocScribble). Seen on macOS with "Watch File System" on (the default), in a project on a synced drive, right after a save had changed the open folders.
**Where:** `toonz/sources/toonz/dvdirtreeview.cpp`, `DvDirTreeView` constructor (connections of `expanded`/`collapsed`).
**Root cause:** in Qt 5.15 `QTreeViewPrivate::collapse()` (and `expand()`) emits the signal with a **reference** into `viewItems`. The first connected slot, `resizeToConts()`, calls `resizeColumnToContents()` → `sizeHintForColumn()`, which takes a shared copy of `viewItems` and, through `itemHeight()`, writes a not-yet-cached row height into it: the write detaches, the copy is destroyed with the old buffer, and `onCollapsed()`/`onExpanded()`, connected after it, read the dangling reference. Only when some row height is not cached yet (just after a relayout), hence rare.
**Fix:** connect `resizeToConts()` to `expanded`/`collapsed` with `Qt::QueuedConnection`, so nothing reallocates `viewItems` during the emission.
**Commit:** not yet committed (2026-12-07).
**Verified on stock:** no. Crash seen once on Ztoryc (backtrace under lldb); not reproducible on demand. Mechanism read in Qt 5.15 `qtreeview.cpp` (`collapse`, `sizeHintForColumn`, `itemHeight`). After the fix: expand/collapse and the file watcher (a folder created from outside appears) still work. Same connections in Tahoma2D `upstream/master` and OpenToonz.

### Render queue: removing a stopped task that still waits in the executor crashes when its turn comes

**Symptom:** SIGSEGV in `TFarmTask::Dependencies::getTaskCount()` called from `TaskRunner::doRun()` on a worker thread, with `m_dependencies` = garbage (0x20220000), at the moment the previous queued render ends. In Ztoryc (2026-12-08, Altopascio): the same scene was in the queue twice, one copy was removed while the queue ran, and Ztoryc crashed when sh320 finished.
**Where:** `toonz/sources/toonz/batches.cpp`: `TaskRunner` keeps a bare `TFarmTask *`; `BatchesController::stop()` turns a `Waiting` task into `Suspended` but leaves its runner in `m_localExecutor`; `removeTask()` refuses only `Running`/`Waiting`, so it accepts the `Suspended` one and `delete`s it.
**Root cause:** a task can be deleted while a `TaskRunner` that points to it is still queued in the executor; when the runner starts, `doRun()` reads freed memory (`m_status`, then `m_dependencies`).
**Fix:** the runners register the task they hold (a map task -> count under a mutex, constructor/destructor of `TaskRunner`); `removeTask()` and `removeAllTasks()` refuse, with the usual "task busy" warning, a task held by a runner, or whose group or chunks are. Once the runner has run (it returns at once on a `Suspended` task) the task can be removed.
**Commit:** not yet committed (2026-12-08).
**Verified on stock:** no. Same code in Tahoma2D `upstream/master` (`TaskRunner` with a bare pointer at line 142, `stop()` at 705, `removeTask()` guard at 448). Crash diagnosed from the macOS crash report plus Franco's account; the exact sequence (Stop, then Remove) is the most likely path but not yet reproduced under lldb. In Ztoryc a local change that starts scenes added while the queue runs may make it easier to hit. OpenToonz not checked.

### macOS: «move to Trash» overwrites same-named files and breaks Put Back

- **Symptom:** on macOS, deleting files through `TSystem::moveFileToRecycleBin`
  (File Browser *Delete*, level file removal, SVN purge, preproduction board)
  moves them into the **start-up disk's** `~/.Trash` under their **bare name**.
  Two files with the same name from different folders (e.g. two
  `sub.0001.mesh`, two `A.tlv`) overwrite each other there: the first one is
  lost, not in the Trash. A file on another disk is copied across volumes
  (slow, needs the space on the system disk), and Finder's *Put Back* does not
  know where any of them came from.
- **Where:** `toonz/sources/common/tsystem/tsystempd.cpp`,
  `TSystem::moveFileToRecycleBin`, `#elif defined(MACOSX)` branch
  (`FSFindFolder(kOnSystemDisk, kTrashFolderType…)` then
  `renameFile(trash + nameWithExt, fp)`, falling back to copy + delete).
- **Fix applied:** try `QFile::moveToTrash()` first (Qt ≥ 5.15, uses
  `NSFileManager trashItem`: the file stays in its own volume's Trash and a
  name clash is renamed); keep the old code as the fallback. One `#include
  <QFile>`.
- **Verified:** found on Ztoryc on 2026-12-11 (a cleanup command trashed 52
  files from nested project folders, several with the same name). The stock
  code path is identical in Tahoma2D; **not yet reproduced on Tahoma2D stock**.
  Worth checking whether OpenToonz has the same branch (it should).
- **Commit:** `4a7f6b8e6` (Ztoryc 0.21.0).

#### Tasks panel: with two Tasks panels, Start/Stop/Remove act on the other panel's selection

- **Symptom:** select one task in a Tasks panel and press Start: *every* task starts, finished renders included (their output is rewritten). Stop stops them all. Seen when a Tasks panel already exists but is not on screen and the user opens Panels > Tasks.
- **Where:** `toonz/sources/toonz/tasksviewer.cpp` — `TasksViewer` reuses `BatchesController::getTasksTree()` for every new panel, but `TaskTreeModel` keeps a single `m_view` (the view it was created with, line ~1172). `TaskTreeModel::start/stop/remove` read `m_view->getSelectedIndexes()`: the first panel's selection, empty, so they fall into `startAll()` / `stopAll()` / "remove all?".
- **Fix (Ztoryc, 2026-12-11):** `TaskTreeModel::setView()`; `TasksViewer::showEvent` and `TaskTreeView::onClick` make their view the model's view; the destructor hands it back to the model's owner view.
- **Still latent (not fixed):** the model is a QObject child of the *first* view; destroying that panel while a second one lives deletes the model under the second.
- **Status:** diagnosed under lldb on Ztoryc (m_view = first view, empty index list, `startAll` branch); the code is stock, **not yet reproduced on stock Tahoma2D**. Commit: `8b81097a3` (Ztoryc 0.21.0).

### Tahoma2D only: OpenToonz and pre-1.6 scenes open with their clipping masks reversed

- **Symptom:** a mask clips the wrong column: the masked level shows whole, its left neighbour gets clipped.
- **Cause:** `f1c16a263` (2024-12-08, first in 1.6) reversed the rule: a mask now clips the column before it, not the one
  after it. Scenes written earlier, or by OpenToonz, are not converted on load and nothing in the file says which rule applies.
- **Fix in Ztoryc:** `toonzlib/toonzscene.cpp`, `moveMasksAfterContent()` at the end of `loadTnzFile()`: when `<generator>` is
  neither Ztoryc nor Tahoma2D >= 1.6, each run of masks moves after the column it clips, sub-xsheets included.
- **Status:** fixed on 2026-12-19, commit `b3e903b5b`. Verified by render on a scene from another OpenToonz fork.
  **Not verified on stock Tahoma2D**: read from its code only.

### PLI reader: a group whose object is a skipped tag loops forever (release) or asserts (debug)

- **Symptom:** opening a vector level whose group, image or transformation tag points at an object the reader skipped (an
  unknown tag, e.g. a private tag of another fork) hangs or loses the whole drawing.
- **Where:** `image/pli/pli_io.cpp`, `readGroupTag()`, `readGeometricTransformationTag()`, `readImageTag()`: `while (!(object
  = findTagFromOffset(...))) if ((elem = readTag())) addTag(*elem); else assert(false);` — in release the `assert` vanishes
  and the loop goes on.
- **Fix in Ztoryc:** `throw TImageException(m_filePath, "PLI object not found")` in place of the `assert`. The other half of
  the commit (tag 27 read only from version 151) is Ztoryc-only: tag 27 is our region finding mode, and other forks use the
  same number for their own data in version-150 files. The tag numbering itself is being agreed with the other forks
  (ThreeStars, through Franco), not a PR.
- **Status:** commit `bf36f2117` (2026-12-19), found on a file from another fork. ❓ The stock half is **read from the code
  only**: not reproduced on stock Tahoma2D or OpenToonz.

### Style Editor: clicking the name of a style set does not open or close it (two classes with one name)

- **Symptom:** Qt logs `QObject::connect: No such signal ClickableLabel::click()` for every style set page, so the label
  does not toggle the page; the small arrow next to it works.
- **Where:** two different global classes are called `ClickableLabel`: `toonzqt/styleeditor.h:766` (has `click()`) and
  `tnztools/tooloptionscontrols.h:657` (has `onMousePress/Move/Release`). The connections are in
  `toonzqt/styleeditor.cpp:6421, 6460, 6504, 6548, 6600`.
- **Likely cause:** one definition rule violation: across the two shared libraries the loader keeps one meta-object.
- **Suggested fix:** rename one of the two classes (or put it in a namespace). Not applied in Ztoryc.
- **Status:** the message was seen on 2026-12-27 in the Ztoryc Qt 6 build on macOS and in the Linux one. ❓ The cause is **read from the
  code only**; not tried on Qt 5, Windows or stock Tahoma2D. Both classes are in Tahoma2D `master`; OpenToonz
  `master` does not have the pair.

### 2.2 — Features that can go upstream as they are

- 🟡 **Stop motion with a Fujifilm camera over Wi-Fi** — `stopmotion/fujiwificamera.cpp/.h`,
  `fujisettingswidget.cpp/.h`, plus hooks in `stopmotion.cpp`, `stopmotioncontroller.cpp`, `sceneviewer.cpp`
  and `xshcellviewer.cpp`. Live view, shooting, small previews with the originals fetched later, shutter /
  aperture / ISO / film simulation / white balance, focus point and focus lock, RGB histogram, lens calibration.
  No sidecar needed. **To go to groundzero as PRs, a piece at a time** (Franco, 2026-12-23): connection and
  shooting first; then previews/originals, camera settings and focus, histogram, calibration.
  Only tried on an X-E2 (firmware 4.01) from macOS; never built on Windows or Linux.
  Commits: `5652298bd`, `147e12556`, `0f1a7f0c6`, `02edcd545`, `4b684e8d7`, `9ae18ab17`, `d7f2f66d7`,
  `eb8cc34ac`, `af299a0cd`; test script for volunteers `38385dd18`.

- 🟡 **Alt (⌥) + middle-drag = the Rotate tool, held** — `toonz/sceneviewerevents.cpp`
  (`SceneViewer::onPress` + one condition in `onMove`), and **Alt+0 = Reset
  Rotation** (`mainwindow.cpp`, `deftahoma2d.ini`). Tried by Franco
  2026-09-24.
  Today the view can be rotated only with a pinch (touch), or by holding the
  `T_Rotate` shortcut and dragging with the LEFT button. Alt + middle press now
  enters that same temporary mode — `m_mouseRotating`, the same
  `mouseRotate()`, the same cursor — and releasing the button leaves it
  (`m_resetOnRelease`), like letting go of the key. No new rotation code: a
  keyboard shortcut cannot carry a mouse button, so the binding lives in
  `onPress`. Without Alt the middle button still pans; Shift+Ctrl+middle
  still scrubs.

  **Alt+0.** With rotation one gesture away, straightening is the common case,
  and Reset View (the old Alt+0) also throws away zoom and pan. Alt+0 becomes
  Reset Rotation (which had no shortcut) and Reset View moves to Ctrl+Alt+0 —
  not Alt+Shift+0, which depends on the keyboard layout (Shift+0 is "=" on an
  Italian keyboard, and macOS matches by character). ⚠️ This one is a change
  of DEFAULTS that existing users would notice: propose it separately from the
  gesture, as a question rather than a patch.

  **Where the idea comes from:** Ztoryc's Thumbnail room, which has its own
  tool system; Franco then wanted it everywhere — touch is on few machines, a
  modifier and a mouse are on all of them.

  ⚠️ A first version wrote its own rotation (angle of the pointer around the
  centre, sign taken from the pinch branch). Dropped on Franco's indication in
  favour of reusing the native mode — the better proposal upstream too: it
  adds a binding, not a second way of rotating.


Nothing here needs the `.ztoryc` file. They operate on ordinary scenes, levels
and xsheets.

#### 🏳️ ZtoRig / SuperPlastic — rigging suite for the Plastic tool · 🔴 WIP

The flagship. General animation features on the Plastic (mesh-deformation) tool,
useful to anyone rigging cut-out characters in stock Tahoma2D/OpenToonz. Can be
one large contribution or split.

> 🔴 **Read this before picking any of it up.** The core (1–4) shipped in
> **v0.11.0, July 2026**; joint correctives (5) are from **August 2026**.
> Development is **deliberately paused** since 2026-08-14 — not abandoned, but
> the author stopped to build an actual character with it, which is the right
> order and also means the interface is still moving. Two defects are open,
> found by using it rather than by inspection:
> - sculpting a corrective on an **arm** does not produce one (unclear yet
>   whether the corrective is not created or created and not shown);
> - **Show SO** turns on with **Order** but does not turn off with it — a paired
>   state that remembers how to switch on and not how to go back.
>
> Both are small. Neither is fixed. Anything proposed from this section should
> wait for the pause to end, or be scoped to a piece that is demonstrably still.

1. **Inverse Kinematics / pins** — keyframeable pins, foot/hand planting held per-frame (through in-betweens), free root via rigid-rig translation, multi-pin, clean bake-to-FK when leaving IK.
2. **Keyframeable joint angle limits** — min/max bounds with a draggable in-viewer gizmo, animatable.
3. **Squash & stretch controller on the skeleton** — Animate-tool-style gizmo (move/rotate/scale/shear about a keyframeable pivot) on top of the deformed skeleton, with a show/hide toggle.
4. **Cross-level / multi-column skeletons** — treat hook-connected columns as one rig: unified view + selection, cross-column posing, unified FK (child roots act as ordinary chain joints), smarter picking at coincident joints.
5. 🔴 **Joint correctives (pose-space deformation)** *(August 2026, newest of the five)* — corrective shapes driven by a joint's rotation, so an elbow or a shoulder keeps its silhouette through its range. Authored with a sculpt brush and edited as a **track in degrees** rather than a table, so you see *where* a corrective acts and *how much*, along the joint's rotation. Includes a stacking-order control.

> ⚠️ **Strategic note:** work in progress and the project's competitive differentiator (the Harmony/Moho-direction work). Whether and when to upstream it is a business decision, not a technical one.

#### 🔹 Lip sync · 🟡 recent (shipped v0.13.0–v0.13.1, August 2026)

6. 🟡 **Forced alignment from a known script** — when the words are already known, a recogniser is not asked *what* was said but only *when*, which is a much easier question. The script becomes a closed vocabulary and the recogniser runs as a forced aligner; a proper noun it has never heard no longer derails the take. Measured against the spectrogram on our own recording (the /s/ of *questo*, the /f/ of *fa* — physical events, not another model's opinion): **Vosk 10 ms** mean error (0.2 frames), **Whisper 30 ms**, **Whisper+DTW 191 ms**. Engines: Vosk (Apache 2.0) for timing, whisper.cpp (MIT) as the fallback for languages Vosk has no model for, espeak-ng (GPLv3, invoked as a separate process, never linked) for phonemes → mouth shapes.
   > **Where the line is:** the engine is portable. *Where the text comes from* is not — in Ztoryc it comes from the storyboard panels. Upstream would need a text source of its own (a per-shot field, an imported file). Tahoma2D already ships Rhubarb, which needs no script at all; this is the accuracy path for when a script exists.
7. 🟡 **Add a language without rebuilding** — a preferences entry that installs a Vosk model downloaded by the user, stored next to personal settings rather than in the cache (which can be emptied). Every pass reports **which engine did the work**, so loose timing reads as a missing model instead of a broken feature.
8. 🟡 **Mouth sets stored beside the level** — a character's viseme→drawing map lives in a file next to the level file, on one rule: *the map lives where the thing lives*. Importing a character into a scene brings its mouths along. A viseme is a **list** of targets, not one, because in cutout the mouth and the teeth change on the same frame.

#### 🔹 Animation & timeline

9. 🟢 **Keys Follow Exposure** (Harmony/Moho-style) — a visible toolbar toggle (`MI_ToggleKeyframesFollowExposure`) that makes keyframes follow cell exposure edits. Includes:
   - **Combined cell + keyframe selection** — `TCellKeyframeSelection` (inherits `TCellSelection`): select and edit cells and keys together.
   - Cell operations that carry the keyframes: **Reverse, Roll Up / Roll Down, Swing, Repeat, Time Stretch**.
   - **"Edit Cels/Keys"** context submenu on **both** cells and keyframes.
   - Level Extender (shrink) keyframe-undo fix.
   - Files: `txsheet.cpp`, `xsheetdragtool.cpp`, `xshcellviewer.cpp`, `cellselectioncommand.cpp`, `timestretchpopup.cpp`, `duplicatepopup.cpp`.
10. 🟢 **Main Audio toggle** — play the main xsheet's soundtrack while inside a sub-scene (`MI_ToggleMainAudio`).
11. 🟢 **Zoom-to-cursor in the timeline** — the frame under the cursor stays fixed while zooming. `b8ddea829`.
12. 🟢 **Per-xsheet In/Out markers** — separate play-range markers for the main xsheet vs each sub-scene.

    **How it works** *(written out for Rodney, who asked on 2026-08-18)*. Upstream, the play range is a single **global GUI state** (`XsheetGUI::get/setPlayRange`). Nothing is attached to the xsheet, so entering a sub-xsheet and coming back leaves whatever range the GUI last held: the main xsheet's range gets clobbered by the sub-scene's, and vice versa. Three pieces fix it.

    1. **Storage on the xsheet itself** — `TXsheet` gains `m_markerIn`/`m_markerOut` plus `getInOutMarkers()`, `setInOutMarkers()`, `hasInOutMarkers()` (`include/toonz/txsheet.h:179, 666-675`). The convention that makes it work is **`m_markerOut == -1` means "unset"**: it distinguishes "no range" from a real range, so a disabled range does not come back as a bogus `-1/-2` after reload — it falls back to automatic.
    2. **Serialised into the `.tnz`** — read at `toonzlib/txsheet.cpp:1893`, written at `:1965` as `os.child("inOutMarkers") << m_markerIn << m_markerOut`, and **only when `m_markerOut >= 0`**. So markers survive save+reload for every (sub-)xsheet, and scenes without the tag simply have none. Compatible in both directions.
    3. **Save/restore at the sub-scene boundary** — `subscenecommand.cpp`, in `openSubXsheet()` and `closeSubXsheet()`. On leaving an xsheet the current GUI range is written both to a session map (`s_frameRangeMap`, keyed by `TXsheet*`) and to the persistent markers; on entering, the range is restored with the **persistent markers taking priority**. They must take priority because a raw pointer is not stable across a load, so the session map alone cannot work after reopening a scene.

    **Note on "does it behave differently in storyboard mode?"** No — there is no mode branch. It is the same three-level chain everywhere: **persistent markers → session cache → automatic fallback**. Once a sub-xsheet has explicit markers they win, and they stay put in every mode. The only place where markers appear to "move by themselves" is the **third** branch, which runs only for a sub-xsheet that never had explicit markers.

    ⚠️ **What a clean port must strip — two things, both in that fallback branch.**
    1. `openSubXsheet()` extends `markOut` by the length of any sound-text column named `XD-in` / `XD-out`. That is Ztoryc animatic cross-dissolve bookkeeping, meaningless upstream.
    2. It calls `shotColPtr->getRange(r0, r1, /*ignoreLastStop=*/true)`. That flag exists because `ZtoryModel::resequenceXsheet()` parks a trailing Stop Frame Hold at `r1+1` of every shot column to block implicit-hold bleed; without the flag the duration is inflated by one and the mark-out lands one frame past the content. **Upstream has no such trailing hold**, so the flag should not be passed. The `ignoreLastStop` parameter itself is **not** a Ztoryc addition — it already exists in Tahoma2D stock (`include/toonz/txshcolumn.h:154, 240`), but **not in OpenToonz**, so an OT port must use plain `getRange()`. What is Ztoryc-specific is only the *reason* we pass `true`.

    Strip both and the fallback becomes simply "full duration of the cell block in the parent", which is the sensible upstream behaviour.

    **Do NOT bundle the storyboard duration syncing into this candidate.** In Ztoryc two things look like "the markers follow the shot", and only one of them is this feature:
    - *Lengthen a shot in the timeline → the sub-scene's mark-out follows.* This is **not** a write to the markers: it is the fallback above recomputing `markOut` from the parent column on the next `openSubXsheet()`. It therefore happens **only while that sub-xsheet has no explicit markers**. Once markers are set, priority 1 wins and lengthening the shot merely clamps them (`qBound` to the frame count).
    - *"Match shot duration" → the timeline follows the sub-scene.* The opposite direction, and it never touches the markers at all: `StoryboardPanel::onMatchDuration()` rewrites the main column's cells to `childLevel->getXsheet()->getFrameCount()`. Pure Ztoryc storyboard code, outside the scope of this candidate.

    For completeness, markers are written in exactly three places: `open/closeSubXsheet()` (the boundary sync), and `iocommand.cpp:1674` on save — the latter covers setting a range and saving **without ever entering or leaving a sub-scene**, which is otherwise the only moment they would get synced. A port needs that third one too, or ranges silently fail to persist in the simplest workflow of all.
13. 🟢 **Keyframe diamond grammar** *(v0.10.0)* — one source of truth for the diamond's colours and detection, so the xsheet, the timeline and the viewer cannot disagree about what kind of key a cell holds, plus a keyframe navigator in the viewer.
14. 🟡 **Function editor usable on its own** *(August 2026)* — it no longer needs a "current curve" to stand up, and the interpolation handling (Auto Bezier, Flat, tangents, Rove) was straightened out.

#### 🔹 Brush / painting

15. 🟢 **AutoFill fill-style picker** *(Update 2026-10-18: no longer blocked — Rodney ported Auto Close and the vector Auto Fill to OT-Dev on 2026-10-15, commit `02d38527`, PR #214. The Ztoryc Auto Fill work (#5 vector Fill Style + multi-stroke fill, #6 full-colour raster Auto Fill with Fill Depth, #7 Smart Raster rim fix + offline harness) is merged in Ztoryc and handed to Rodney for OT-Dev: https://claude.ai/artifact/MxnTdU2JNgdE9LW9GjtGTS. Tahoma2D does not accept AI-written code, PR #2285.)* — choose the colour AutoFill uses: "Next Style (N+1)" (default) or "Current Style", plus a dynamic palette picker listing all styles as `[N] StyleName` (rebuilds on palette/level change). `toonzrasterbrushtool.h/.cpp`, `tooloptions.cpp`.
16. 🟡 **Tilt that follows the surface, not the screen** *(⚠️ same for OpenToonz: OT has no pen-tilt support yet. Rodney, 2026-08-18. Tahoma2D directly is fine.)* *(August 2026)* — with the elbow bent, a tablet's tilt axes do not line up with the screen axes, and the brush ends up shaped by how you are sitting rather than how you are drawing.

16b. 🟡 **Vector Auto Close Gap: 5 by default instead of 1.15, slider to 30** *(2026-10-19, commit `782a84ff4`; ⚠️ a change of DEFAULTS — propose it as a question with the pictures, not as a patch)* — `include/tvectorimage.h` (`c_ztorycAutocloseTolerance`), `tvectorimage.cpp` (constructor), `tnztools/filltool.cpp/.h` (slider range and default; drawings still at 1.15 raised when the Fill tool works on them), `toonzvectorbrushtool.cpp` (same for the brush Auto Fill). **Why:** the end-point closing rule (`tregionutil.cpp`, `makeEndPointConnections`) accepts `dist² <= tol·(t0+t1)²`, so at 1.15 hand-drawn strokes that touch without crossing rarely make a region and the fill cannot paint a shape that looks closed — the oldest complaint about the Toonz vector fill. **Measured** on a real sketch with a probe linked against the real libs (`reference/test_projects/vecfill_2026-10-19/vprobe.cpp`): frame 1 has 3 regions at 1.15, the whole body becomes one region at 5; frame 2 closes at 10. Existing fills survived the change (14 → 19 filled regions at 5 on frame 3, regions split, none lost). The `.pli` format is unchanged: a tolerance different from 1.15 already goes in the frame's `AutoCloseToleranceTag`, which stock reads. Diagnosed and fixed in Ztoryc only, not tried on stock Tahoma2D.
    **Second part (commit `543275922`) — the floor.** The live code is `tcomputeregions.cpp` (`tregionutil.cpp` is not even compiled). Every closing distance there is `fac·(t0+t1)²`, and pressure-stroke tips measured 0.35-0.6 units thick, so even at 30 two tips closed only within ~5 units. Above 1.15 the tolerance now also sets an absolute floor of 0.6 units per step (`ztorycAutocloseFloor2`, in `isCloseEnoughP2P`/`P2L`, the L2L autocloser's max distance and the box reach). At 1.15 the floor is 0, so untouched drawings close exactly as before (verified: same region counts). Measured: the head of frame 3 closed only at 20, now at 10. Plus an «Auto Close Gap» option on the vector brush (commit `555900417`), applied by its Auto Fill.

#### 🔹 File handling

17. ✅ **TAKEN UPSTREAM by Rodney Baker, 2026-08-18** — [OT-Dev PR #91](https://github.com/OpenAnimationLibrary/opentoonz-dev/pull/91), *Recognize hyphen-separated image sequences*, +50/-45 on `tfilepath.cpp` and `tfilepath.h`. **Do not re-propose.** His port is the SAME design as ours — identical `rfindFrameSep(str, i, underscoreAllowed)` helper, same legacy priority for `.`, same rightmost-of-`-`/`_` rule, same call-site rewrites; the only difference is `jh > ju ? jh : ju` instead of `std::max(ju, jh)`. So the next upstream merge of `tfilepath.cpp` should be clean — but **check that file first anyway**, because a bad conflict resolution there breaks level-name recognition everywhere and does not fail loudly.
    Original entry: 🟢 **Image-sequence recognition with `-` (hyphen) separator** — `frame-0006.jpg` (common from DaVinci, Blender and other exporters) recognised as a sequence, not a single level; guarded so `my-file.jpg` stays a single level. `common/tsystem/tfilepath.cpp`, `include/tfilepath.h`.

---

### 2.3 — Ztoryc-exclusive: **not** proposable

These need the `.ztoryc` sidecar and the shot data model behind it. Porting one
would mean porting the whole pipeline. Listed so nobody has to ask whether they
were forgotten.

- **Board room** — the shot grid: panels with dialogue, action and notes, camera-move notation drawn over the thumbnail (START/STOP rectangles, A→B letters, Pan/Tilt/Trk labels), light-direction gizmos, PDF and spreadsheet export.
- **Automatic panel detection** — where a new panel begins inside a shot, and the `Panels/s` cap that keeps a fully animated level from producing one panel per frame.
- **Animatic room** — NLE-style timeline over the main xsheet, audio-clocked playback, ripple edit, razor, real cross-dissolves rendered at render time, FCPXML export with transitions for DaVinci.
- **Shot export** — exporting each shot as its own scene, optionally pre-populated from the breakdown (characters as sub-scenes, props and backgrounds as levels) and with lip sync columns already written; export to an external OpenToonz/Tahoma2D project.
- **Production Tracker** — the shot database, the per-shot asset breakdown, Kitsu synchronisation, shot identity as *sequence + number*.
- **Script panel** — screenplay import and the dialogue that feeds the panels.
- **Scene roles** — storyboard / shot / character, with badges in the file browser.
- **Paper import** — printing a numbered storyboard sheet, then importing the scanned or photographed drawings back into panels.

---

### 2.4 — How a PR is prepared here

**Permanent stock worktrees**, so that "it works on our binary" is never said in
place of "reproducible on stock":

| worktree | branch | for |
|---|---|---|
| `tahoma-stock` | from `upstream/master` | reproducing and verifying on clean Tahoma2D |
| `opentoonz-stock` | from `opentoonz/master` | the same on OpenToonz |

They are `git worktree`s, not clones: they share the object database. The bundles
they produce (`Tahoma2D.app`, `OpenToonz.app`) differ from `Ztoryc.app`, so they
run side by side without fighting over the single-instance lock. Both remotes
have push **DISABLED**.

**Steps, in order:**

1. `git worktree add -b pr/<name> ../tahoma-stock-<name> upstream/master`.
2. **Check the bug is actually there**, and in which of the two projects: a defect
   introduced by a Tahoma commit is not in OpenToonz, and vice versa; old shared
   code is usually in both. This can be checked without compiling —
   `git show <remote>/master:<file> | grep ...`.
3. Apply **only** that change, with comments rewritten neutrally — no private
   scene names, no local paths, no references to internal conversations.
4. Build and test **there**.
5. **Automated review** on the PR branch, to catch the mechanical slips: one call
   site out of eight forgotten, a case left unhandled.
6. **Human review** — *after* the automated one, never before. Sending a
   volunteer something a machine would have caught spends their goodwill. This is
   for the questions only someone with the project's history can answer: is this
   the shape of fix they would accept? does it touch behaviour somebody relies
   on? is there a historical reason it is written that way?

   **How:** open the PR **on the fork** (`pr/<name>` → `matitanimata/ztoryc:master`).
   That gives the whole GitHub review interface — line comments, applicable
   suggestions — **without notifying the Tahoma2D maintainers**. Once it is
   agreed, it is redirected upstream.
