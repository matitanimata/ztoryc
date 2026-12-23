<!-- DRAFT — Screenshot reali in ./screenshotDemo/.
     Da fornire: room switcher (barra room) e dialog Connect to Kitsu. -->

# Ztoryc — User Manual / Manuale Utente

> Ztoryc is an open-source storyboard & animatic pipeline built on Tahoma2D 1.6.
> Ztoryc è una pipeline open-source di storyboard e animatic costruita su Tahoma2D 1.6.

> 📌 Written for **Ztoryc 0.13.1**. / Aggiornato alla **0.13.1**.

> 💬 **Need help?** Join the [Ztoryc Discord](https://discord.gg/ZP2gqQwmDb) — questions, bug reports and
> release announcements.
> 💬 **Serve aiuto?** Entra nel [Discord di Ztoryc](https://discord.gg/ZP2gqQwmDb) — domande, segnalazioni e
> annunci delle nuove versioni.

---

# 🇬🇧 English

## 1. What is Ztoryc?

Ztoryc turns Tahoma2D into a pre-production tool: you draw your **storyboard**,
time it into an **animatic** (with audio), track production, and export it — all in
one app. Each **shot** is a column in the main timeline and a self-contained
**sub-scene** you can open and animate.

## 2. First launch

**macOS — first launch:** the app is not notarized yet, so macOS blocks it the first time:

1. Copy `Ztoryc.app` to `/Applications` and open it: macOS says it cannot be opened.
2. Go to **System Settings → Privacy & Security** and scroll to the bottom.
3. Click **Open Anyway** and confirm.

Requires **macOS 15 (Sequoia) or later**.

**Windows** — a **clean install** is recommended: uninstall any previous version first.

## 3. The Rooms

Ztoryc is organised into **Rooms** (workspaces). Switch from the room tabs at the
top of the window.

<!-- [screenshot da aggiungere: barra delle room] -->

- **Ztoryc X** and **Ztoryc T** — the two **main rooms**; from either you can do
  almost everything needed to build the storyboard. **X** is for people who prefer
  the **X-sheet**, **T** for people who prefer the **timeline**. (See §4.)
- **Browser** — a file explorer to **import assets** and **open projects**.
- **Production Tracker** — task tracking, team, assets, Kitsu. See §12.
- **Thumbnails** — rough-sketch the whole board on one canvas, on screen or on
  paper. See §13.

## 4. The two modes of Ztoryc X / T

Both main rooms work in **two modes** and swap their panels automatically when you
switch.

### Animatic mode
- **Left** — the **Board panel** (the shot grid).
- **Centre** — the **Animatic viewer**.
- **Right** — the **Script panel** and **audio recorder** (record a guide track
  directly inside the app).

Here you load/edit audio on one or more tracks, add text to the board, run shot
operations (add, delete, copy, clone, merge) and change shot timing with the
editing tools. **Changing a shot's timing on the animatic timeline automatically
moves the shot's internal OUT marker**, so you always know how many frames remain
to be filled.

![Animatic mode](screenshotDemo/03_ANIMATIC.png)

### Shot editing mode
**Double-click a shot** (from the board *or* the animatic timeline) to enter it.
Here you draw poses, add levels, animate, and set **camera movements**.
- **Main audio** toggle — hear the slice of audio that belongs to the shot.
- **Match shot duration** toggle — the timeline duration follows the shot's
  internal duration.

### How the panels swap
- **Ztoryc X** — Board → **X-sheet**; Animatic viewer → **native viewer** (shows
  only the current shot); Script → **Palette + Style Editor + Global Palette**.
- **Ztoryc T** — Board → **single-shot Board** (current shot only); Animatic
  timeline → **native timeline**.

![Ztoryc X — shot editing mode](screenshotDemo/04_SHOT_X.png)

![Ztoryc T — shot editing mode](screenshotDemo/05_SHOT_T.png)

A separate **Ztoryc monitor panel** can be placed on a second screen to keep the
whole animatic visible even while in shot editing mode.

## 5. Startup page — create a new project

On launch (or *File → New Ztoryc Project*) the startup page gathers everything to
start a storyboard.

![Startup page](screenshotDemo/00_STARTUP.png)

**Project** — *Project name*, *Location* (*Browse…*), *Production* (show name,
used in naming/export), *Title* (episode/project title).
**Camera** — *Format* preset, *Width/Height* (px), *FPS*, *Duration (frames)*.
**Workflow** — *STORYBOARD* (default), *ANIMATIC*, *STOPMOTION*.
**Shot Numbering**
- *Style* — *Simple* (`sh010, sh020…`) or *Sequence* (`sq01_sh010, sq01_sh020…`).
- *Sequence prefix / Shot prefix* — letters before the numbers (`sq`, `sh`).
- *Step* — increment between shots (10 → sh010, sh020 — leaves room to insert).
- *Padding* — digits in the number (`3` → `010`).
- *Start number* — the first shot's number.
- *Initial shots* — how many empty shots to create up front.

## 6. Load scene / Create new scene

![Browser room](screenshotDemo/06_BROWSER.png)

- **Open a project / scene** from the **Browser** room, or *File → Open*.
- **Create a new scene** from *File → New Ztoryc Project* (the startup page) or
  from the standard *New Scene* command.
- On opening a scene, Ztoryc can **auto-detect the right workflow** (see §7).

## 7. Workflow

The **Workflow** menu (top menu bar) switches the active workflow/technique at any
time. With *Automatic* enabled, opening a scene picks the matching workflow from
its role/technique (storyboard, cutout, stop-motion, …). **Storyboard mode
options** — the storyboard-specific choices (numbering, board layout) are set on
the startup page (§5) and the Production Tracker's *Project* tab (§12).

## 8. The Board — texts, panels, arrows

In **Animatic mode** the Board panel is the grid of shots. **Insert text** into
the board cells — dialogue, action and notes for each panel.
Continuity notes such as hook up or match cut go in the notes: see **Appendix A**.

### Panels auto-creation

Panels appear by themselves from what you draw inside a shot. The rule is that
**a panel is a drawing, not a frame**:

- the exposed drawing is looked for **inside the sub-scenes** (up to three levels
  down), so a rigged character holding a pose does not start a new panel just
  because the sub-scene is running;
- **column keys** and **camera moves** always start one;
- a level in **full animation** would otherwise produce a panel per frame, so it
  gets a regular grid instead, at the rate of **Panels/s** in the Board toolbar
  (1–24, default 1). It is a *maximum*: slower levels still get a panel per
  drawing change.

### Arrows

The **Ztoryc Arrows** panel (*Panels → Ztoryc Arrows*) is a library of
directional arrows to drop over a panel and show movement or staging. You can
point it at **your own folder** of arrow images and reload the library, so a
studio can use its own set.

## 9. Shots & sequences operations

From the Board or the animatic timeline:
- **Add** a shot (before/after the current one).
- **Copy** (a shared instance) or **Clone** (a fully independent sub-scene).
- **Merge** adjacent shots into one.
- **Delete** a shot.
Shots can be grouped into **sequences** (see numbering in §5); reorder by drag.

## 10. Audio

- **Load audio track** — import an audio file onto the main timeline (audio lives
  only on the main timeline, never inside sub-scenes).
- **Add audio track** — work with **one or more** tracks.
- **Record** a guide track directly from the audio recorder (right side, Animatic mode).
- **Audio track options** — name, **volume**, **solo/mute**, waveform display.
- **Edit the audio in place** — *Razor*, *Trim*, *Move*, *Paste* and *Delete* on
  a clip, from its right-click menu; *Add Audio Track* and *Delete Audio Track*
  manage the tracks themselves.
- **Main audio toggle** (shot editing mode) — hear the shot's slice of audio.

## 11. Animatic timeline — editing

- **Transitions** — a **cross-dissolve** between two adjacent shots. Move the
  pointer over the **seam** between them (the cursor splits) and **drag** to add
  one, or drag it back to zero to remove it; the length reads on the block as
  `dissolve 12f`. From the right edge of a shot, hold **⌥ Option** (Alt on
  Windows and Linux) and drag to open a dissolve without leaving the trim.
  The dissolve is **real**: you see it in the animatic viewer, it renders into
  the exported video, and it travels to your editing software as a genuine
  transition in the `.fcpxml` (§20).
- **Editing tools** — **razor** (split a shot), **roll** edit, ripple, slide, merge.
- **Modifying track heights** — drag the lower edge of a video/audio track; heights
  are remembered.
- **Match shot duration** toggle (shot editing mode) — see §4.

## 12. Production Tracker room

A Kitsu-style matrix: **rows = shots, columns = tasks**. Each cell shows the task
**status** with its Kitsu colour (Todo / Ready / WIP / WFA / Retake / Done). Tabs:
**Shots · Project · Team · Assets · Workflows**.

![Production Tracker](screenshotDemo/01A_PT_production.png)

![Project / production data](screenshotDemo/01A_PROJECT.png)

![Shots](screenshotDemo/01AB_PT_SHOTS.png)

![Assets](screenshotDemo/01C_PT_ASSET.png)

![Team](screenshotDemo/01D_PT_TEAM_V2.png)

![Workflows](screenshotDemo/01E_PT_WORKFLOW.png)

- **Project / production data** — production, **code**, season, episode, title,
  default technique, naming pattern.
- **Shots** — every shot from every storyboard, with timing and per-task status
  (click to edit; shift-select for batch edits, with undo).
- **Assets** — the project asset list with its own task pipeline.
- **Team** — the people on the production.
- **Workflows** — define techniques and their task types.
- **Kitsu connection** — *Connect to Kitsu…* (see below).
- **Export Project Spreadsheet** — one `.xlsx` with every storyboard and tab.

### Kitsu connection (M5)
*Project → Connect to Kitsu…* opens the connection dialog.

<!-- [screenshot da aggiungere: dialog Connect to Kitsu] -->

1. **URL / email / password → Connect** — shows open projects + status mapping.
2. **Link selected** — bind an existing Kitsu project and pull its metadata
   (Production and Code become read-only — Kitsu owns them).
3. **Create new in Kitsu** — create the project from your Ztoryc fields *(needs an
   admin/manager role)*.
4. **Push shots to Kitsu →** — send the shot list up (push-only: never pulled back).

## 13. Thumbnails room

One large gridded canvas to rough-sketch the **whole** board quickly. Draw
thumbnails, then **Export to Board**: each panel becomes a real shot (sub-scene +
`Rough` level). Adjacent panels can be **merged as a panorama** (one wide image for
camera moves). Includes a transform tool (move/copy/scale/rotate + lasso),
undo/redo and wheel-zoom.

![Thumbnails room](screenshotDemo/02_THUMBS.png)

### From paper and back

The room also works **on paper**.

- **Print Thumbnail Sheet** — an A4 PDF of the grid, either **blank to draw on**
  or **carrying the thumbnails you already have**.
- Draw on it, then bring it back: **import a photo or a scan** — the sheet is
  de-warped and cropped, and each panel drops into its cell — or **shoot it with
  a webcam or a capture card** and import straight from the camera.

Two things worth knowing. The sheet must have been printed for the **same number
of columns** as the room: rows simply grow, but a column is never split across
pages. And panels land in **capture order**, not by the page number printed on
the sheet — blank sheets are made to be photocopied, so every copy carries the
same code. Empty cells never overwrite what is already there, and panels drawn
too faint to be detected are skipped and listed by name, so you can go over them
darker and shoot again.

## 14. Load script

Import a screenplay into the **Script panel** (right side, Animatic mode). The
script stays available with the project so you can reference it while boarding.

## 15. Shot editing — drawing, camera, light

Inside a shot (double-click to enter) you draw **poses, levels and animation**
with Tahoma2D's tools.

### Camera movement

The camera is animated **here**, inside the sub-scene — never from the animatic
timeline. The board then shows the move instead of hiding it: the panel is drawn
with the framing **backed out** far enough to cover both the START and the STOP
of the move, with the classic rectangles, arrows and A→B lettering over it. A
shot with two moves gets two panels, lettered in order.

**Show camera-move labels (Trk In, Pan…)** turns the type label on and off.

### Light direction

A panel can carry a **light direction**: a 3D conic arrow you drag over the
drawing. It is not just an angle —

- **depth** runs from the background to the camera, so you can say the light
  comes from behind the subject or from beside the lens;
- **spread** is the opening angle of the beam, from a narrow spot to a wide wash;
- **Light colour (temperature)** sets the colour.

While you drag you get the sun glyph, the translucent beam and a readout of
angle, depth and spread. **Show light-direction arrows** (**L**) toggles them
for the whole board, and **Remove Light Direction** clears the one on the panel.

The arrow is **baked into the board thumbnails and the storyboard PDF**, so
whoever lights the shot gets the instruction with the drawing.

## 16. ZtoRig — poses, correctives, mouths

*Panels → ZtoRig.* The rigging side of Ztoryc, for characters built on a
**plastic skeleton**. It does not replace the Plastic tool: it sits on top of it
and remembers what you build. Three tabs.

**Poses** — record the current pose as a named **action**, then reuse it. Every
frame carries a *strength*: `0` is the rest pose, `1` the pose exactly as
recorded. Values outside `0…1` are allowed on purpose — that is how you push
past the extreme, or pull back from it. An action can be limited to one skeleton
or offered to all of them.

**Correctives** — a joint that folds badly gets a **sculpted** correction driven
by the **angle of the joint itself**: the elbow fixes its own shape as it bends,
without a key anywhere. Deleting a corrective loses the sculpted shape.

**Mouths** — the mouth sets used by the lip sync (§17). A level can hold
**several sets** — the same mouth drawn happy and sad — and a set is saved
**next to the level**, so it travels with the character: an animator who imports
the sub-scene gets the drawings *and* the instructions for using them.

> ZtoRig is the youngest part of Ztoryc and still moving.

## 17. Lip sync

Three separate commands, and the separation is deliberate: the **timing** comes
from the sound, the **mapping** belongs to the drawings and is done once per
character, and **which set** to use changes every time the character turns.

**1 — Generate the phoneme columns.** *Xsheet → Lip Sync…* for the shot you are
inside, or *Xsheet → Generate Lip Sync Columns…* for several shots at once,
picked from the Board.
- If the dialogue is **written in the panels**, the words are *aligned* to the
  recording: the text says what was said, and the engine only has to time it.
  This needs the **language** — the models are one per language.
- With nothing written, choose **Sound only (Rhubarb)**, which reads the shape
  of the waveform instead. Less precise, but it asks for nothing.

**2 — Map the mouths.** In ZtoRig's *Mouths* tab (§16), once per character.

**3 — Assign Mouth Drawings…** *(Xsheet menu)* — say which mapped set to use on
which stretch of the shot.

> ⚠️ This is **not** Tahoma2D's *Apply Lip Sync to Column*, which is the Rhubarb
> command and does a different job. This one assigns the **drawings**.

The lip sync window stays open and follows what you do: map a character in
ZtoRig and come back — the rows update by themselves.

## 18. What's new vs Tahoma2D

**Keyframe operations** (on the selected keys)
- **Keys Follow Exposure** — when on, selecting cells also selects the keys above
  them, so cells and keys move/stretch together.
- **Repeat** *(with **Loop** option)* — repeat the keys N times; *Loop* = seamless cycle.
- **Swing** — play forward then back (A→B→A).
- **Invert / Revert** — reverse the order of the keys.
- **Time Stretch** — rescale a block (cells + keys together, proportionally).
- **Increase / Decrease step** — widen or tighten the spacing of keys (and gaps).

**Cells & raster**
- **Rolling cels** — roll/ripple-trim a cell range, shifting the neighbours.
- **AutoFill on Smart Raster** — fill closed areas on smart-raster levels.
- **Image sequences with `-`** — `frame-0006.jpg` (hyphen) is read as a sequence.

## 19. Reading keyframes — the diamond

A rigged character has **two independent things** that can be keyed: the **column
transform** (position, rotation, scale…) and the **plastic pose** (the skeleton's
shape). Ztoryc shows both in a single diamond, in the xsheet and on the viewer's
**Set Key** button alike:

- the **left half** says *which* system holds the key — **white** for the
  transform, **gold** for the plastic pose, or white over gold when a partial key
  holds both;
- the **right half** says how complete it is: full when everything is keyed,
  empty when the key is **partial**. When one system is complete and the other
  only partly keyed, the right half is split: its upper quarter shows the
  partial system, the lower quarter stays empty.

![Keyframe diamond legend](images/keyframe_diamond_legend.svg)

**Set Key in the viewer** cycles towards a complete key and only then removes it:
click a partial key to complete it, click a pose-only key to add the transform,
click a complete key to remove it. What counts as "complete" follows the **Global
Key scope** (the *Key:* dropdown in the Animate and Plastic tool options — Stage /
Plastic / All): with scope *Stage* the pose is ignored entirely and a rigged column
behaves like a plain one. Hover the button to read the current state and what the
click will do.

---

## 20. Export

Everything lives under *File → Export*.

**Production Spreadsheet (XLSX / CSV)…** — the production worksheet, per-scene or
for the whole project.

**Storyboard PDF…** — the printable board, with an optional studio logo.

**Shots as TNZ…** — each shot to a standalone `.tnz`, inheriting the project
metadata and named after the shot (`sh010.tnz`, or `sq01_sh010.tnz` with sequences).
Task and version go in the render name: *Output Settings › Name from project pattern…*

### Shots to New Project… — handing the work to an animator

Exports the shots as a **complete, self-contained project**, with the assets they
need copied in. The dialog asks two things.

**Target application** — who is going to open it:
- **Ztoryc** — everything as it is.
- **Tahoma2D** — strips the Ztoryc-only In/Out markers and writes a
  `tahomaproject.xml`, so **stock Tahoma2D** recognises the project.
- **OpenToonz** — converts the exported scenes to **explicit holds** and writes
  an OpenToonz-readable project file.

**Asset organization** — where the exported scenes keep the material they use:
project folders (`drawings`, `extras`…), scene sub-folders inside those, or an
assets folder next to each scene. Leave *Customize asset folders* unchecked and
the exported project simply inherits the current one's layout.

### Animatic… — video, and the edit for your NLE

**Export mode** decides the shape of the output:
- **Full animatic** — every shot in sequence, one file.
- **Shot range** — the same, limited to a stretch.
- **One clip per shot** — one file per shot. This is the mode an editor wants.

With per-shot clips you also get:
- **Also export editing timeline (.fcpxml)** — an edit that places the clips on
  a timeline, ready to import into **DaVinci Resolve**, **Premiere Pro** or
  **Final Cut Pro**. The clips are referenced by name, so the NLE finds them next
  to the file. The dissolves you set in the animatic come across as real
  transitions. *(Only available with **One clip per shot**: the timeline
  references those clips.)*
- **Upload clips to Kitsu after export** — each clip goes to its shot's task,
  matched by name and `{TASK}` code, and the task is set to **WFA**.

---

## Appendix A — Storyboard notes: a shared vocabulary

Short notes written next to a panel tell layout and animation what the drawing
alone cannot: what continues from the previous shot, what is reused, how the
camera moves. Ztoryc has no special command for them: write them in the
**Notes** field of the panel.

- **Shots** are identified by number (sh010, sh020). **Letters** A, B, C mark the
  successive framings inside the **same shot** when the camera moves: A is the
  start, B the end, C a third position if there is one.
- A hook up is written on both sides of the cut: `H/U to sh040` in the **last
  panel** of the outgoing shot, `H/U from sh030` in the **first panel** of the
  incoming one.
- Other continuity notes go in the first panel of the incoming shot, with the shot
  they refer to: `MATCH CUT sh030`.
- Notes are printed under every panel in the **storyboard PDF**. The
  **worksheet** (Excel, CSV) carries only the shot's own notes or, when there
  are none, those of the first panel. They are **not** sent to Kitsu.
- The shot number is plain text: **renumbering does not update it**.

![Notes written in the Board](images/board_notes.jpg)

In this board SH010 is one shot with a camera move, so its note is `PAN A→B (R)`.
The hook up between SH060 and SH070 is written twice: `H/U to SH070` in the last
panel of SH060 (2/2) and `H/U from SH060` in the first panel of SH070.

There is no official standard, and usage changes from studio to studio: agree on
the list with your team before starting.

### Continuity between shots

| Note | Meaning | Source |
|---|---|---|
| `H/U from sh030` (hook up) | In the first panel: pose, position and movement continue from the end of sh030, the previous shot | H, P |
| `H/U to sh040` (hook up) | In the last panel: pose, position and movement carry on at the start of sh040, the next shot | H, P |
| `MATCH CUT sh030` | The character or shape sits in the same place on screen as at the end of sh030; the rest may change | M |
| `CUT ON ACTION` | The cut falls in the middle of a movement, which hides it | – |
| `MATCH SPEED sh030` | Same speed as sh030 for the camera, the background or the character | – |
| `SCREEN DIR. L→R` | Direction of movement to keep from shot to shot | V |
| `180° / CROSS THE LINE` | The camera stays on one side of the action line, or crosses it on purpose | V |
| `JUMP CUT` | Cut between two almost identical framings: normally a mistake, so write it when it is wanted | T |
| `CONT.` | The action or the line carries on in the next panel or shot | H, P |

### Reuse

| Note | Meaning | Source |
|---|---|---|
| `S/A sh010 (same as)` | Same material as sh010: say what (S/A BG, S/A layout, S/A anim.) | H, P |
| `W/O sh010 (works out of)` | Built from the material of sh010, with changes | H |
| `STOCK / STK` | Taken from the series library | H, P |
| `CUT IN` | Closer framing that reuses drawings already made for the wider one | H |
| `CYCLE / RPT` | Animation that repeats | T, M, P |
| `FLIP` (also `FLOP`) | Drawing mirrored left to right. In film and print «flop» is this one and «flip» is upside down: if in doubt write FLIP H or FLIP V | M (as «flop») |

### Layers

| Note | Meaning | Source |
|---|---|---|
| `BG` | Background | H |
| `BG ONLY` | No characters in frame | – |
| `OL` | Overlay: scenery in front of the animation | H, T |
| `UL` | Underlay: scenery between the background and the animation | H, T |
| `OL/UL` | Scenery with animation both in front of it and behind it | H |
| `HELD CEL` | Object drawn like a character but still in this shot, because it moves later | H |
| `REG. TO BG` | The character goes behind a line of the background without a separate layer | H |

### Camera

| Note | Meaning | Source |
|---|---|---|
| `TRUCK IN / OUT` | The camera moves closer to the scene, or away from it: near layers change size faster than far ones | H, M |
| `ZOOM IN / OUT` | The camera stays put and the focal length of the lens changes: everything changes size in the same proportion | – |
| `PAN A→B` | The camera travels across the scene from position A to position B (add L, R, U, D or DIAG.) | T, M, P |
| `FOLLOW PAN` | The camera moves with the subject | P |
| `ZIP PAN` | Very fast pan, blurred | M |
| `REPEAT PAN` | Background that repeats under a long movement | H |
| `MULTIPLANE` | Layers at different distances move at different speeds | T, P |
| `CAM SHAKE` | Camera shake | T, P |
| `EASE IN / OUT` | The movement starts or stops gradually: write which end you mean | T, P |
| `FIELD / FLD` | Size of the area the camera sees | H, T, M, P |

**Truck or zoom?** In 2D animation the two are often used as synonyms, because on a
flat drawing the result is the same. The difference matters in **multiplane** scenes
and in **3D**: a truck changes the perspective and the relation between layers, a
zoom does not. In those cases write the right one.

### Transitions

| Note | Meaning | Source |
|---|---|---|
| `CUT` | Straight cut | T, M |
| `X-DISS` | Cross dissolve | H, T, P |
| `F.I. / F.O.` | Fade in, fade out | T, P |
| `WIPE` | One picture replaces the other across the frame | H, P |

### Acting and sound

| Note | Meaning | Source |
|---|---|---|
| `HOLD` | The pose stays still | T, M |
| `SETTLE` | Small movement into the final pose | – |
| `CHEAT` | Position or size altered because it looks better in this framing | – |
| `O.S.` | Off screen: the character is in the scene but not in frame | – |
| `V.O.` | Voice over: a voice that nobody on screen is speaking | M |
| `SFX` | Sound effect | – |
| `WALLA` | Murmur of a crowd, with no words to make out | – |

### On Japanese storyboards

| Note | Meaning | Source |
|---|---|---|
| `同ポジ (dō-poji)` | Same camera position as the earlier shot | P |
| `兼用 (ken'yō) / BANK` | Layout or shot used again | P |
| `T.U. / T.B.` | Track up, track back: closer, further | P |
| `O.L.` | **Dissolve**, not overlay | P |

### Sources

The definitions are written for this manual; the letters say where the term is
attested.
- **H** — [Hanna-Barbera layout notes](https://eclass.aegean.gr/modules/document/file.php/511154/Theory/HB_LayoutNotes.pdf), by the studio's staff.
- **T** — [Toon Boom glossary](https://docs.toonboom.com/help/glossary/glossary/glossary.html).
- **M** — [Malane Newman, animation and cartooning glossary](https://malanenewman.com/glossary-animation-and-cartooning-terminology/).
- **P** — [List of animation terms, in Chinese](https://iamqqq2002.pixnet.net/blog/posts/8173949732), a personal
  compilation that its author calls unverified.
- **V** — [Videomaker, five types of continuity](https://www.videomaker.com/article/7468-edit-suite-five-types-of-continuity).
- **–** — common usage: no written source was found for this list.

**The European handbook.** The closest thing to a common European standard was
[*The European Animation Industry's Production Handbook*](https://books.google.com/books/about/The_European_Animation_Industry_s_Produc.html?id=vK2FrgEACAAJ) by Pierre Ayma,
published by CARTOON, the association behind Cartoon Forum, and nicknamed «The
Technical Bible». Three animators visited studios across Europe for two years to
record how they worked. It had a single edition and no online copy was found, so
**this list is not taken from it**. Its story is told in
[Cole and Barberá-Tomás, *Negotiating conventions and creating community*](https://doi.org/10.1093/jeg/lbu025)
(Journal of Economic Geography, 2014).

---

# 🇮🇹 Italiano

## 1. Cos'è Ztoryc?

Ztoryc trasforma Tahoma2D in uno strumento di pre-produzione: disegni lo
**storyboard**, lo metti a tempo in un **animatic** (con audio), tracci la
produzione ed esporti tutto — in un'unica app. Ogni **shot** è una colonna nella
timeline principale e una **sotto-scena** indipendente che puoi aprire e animare.

## 2. Primo avvio

**macOS — prima apertura:** l'app non è ancora notarizzata, quindi la prima volta macOS la blocca:

1. Copia `Ztoryc.app` in `/Applications` e aprila: macOS dice che non può essere aperta.
2. Vai in **Impostazioni di Sistema → Privacy e sicurezza** e scorri in fondo.
3. Clicca **Apri comunque** e conferma.

Serve **macOS 15 (Sequoia) o successivo**.

**Windows** — consigliata un'**installazione pulita**: disinstalla prima eventuali
versioni precedenti.

## 3. Le Room

Ztoryc è organizzato in **Room** (spazi di lavoro). Cambi room dalle linguette in
alto.

<!-- [screenshot da aggiungere: barra delle room] -->

- **Ztoryc X** e **Ztoryc T** — le due **room principali**; da entrambe puoi fare
  praticamente tutto ciò che serve per realizzare lo storyboard. **X** è per chi
  preferisce l'**X-sheet**, **T** per chi preferisce la **timeline**. (Vedi §4.)
- **Browser** — un file explorer per **importare asset** e **aprire progetti**.
- **Production Tracker** — tracking task, team, asset, Kitsu. Vedi §12.
- **Thumbnails** — schizza l'intero board su un'unica tela, a schermo o su
  carta. Vedi §13.

## 4. Le due modalità di Ztoryc X / T

Entrambe le room principali lavorano in **due modalità** e cambiano i panel
automaticamente quando passi dall'una all'altra.

### Modalità Animatic
- **Sinistra** — il **Board panel** (la griglia degli shot).
- **Centro** — l'**Animatic viewer**.
- **Destra** — lo **Script panel** e il **record audio** (registra un audio guida
  direttamente nel software).

Qui carichi/editi l'audio su una o più tracce, inserisci testi nel board, esegui
operazioni sugli shot (aggiungi, cancella, copia, clona, unisci) e modifichi il
timing con gli editing tool. **Modificare il timing in timeline animatic sposta
automaticamente il marker OUT interno allo shot**, così sai sempre quanti frame
restano da riempire.

![Modalità Animatic](screenshotDemo/03_ANIMATIC.png)

### Modalità Shot editing
**Doppio click su uno shot** (dal board *o* dalla timeline animatic) per entrarci.
Qui disegni le pose, aggiungi livelli, animi e imposti i **movimenti di camera**.
- Toggle **Main audio** — ascolti la porzione di audio relativa allo shot.
- Toggle **Match shot duration** — la durata in timeline segue quella interna dello shot.

### Come switchano i panel
- **Ztoryc X** — Board → **X-sheet**; Animatic viewer → **viewer nativo** (mostra
  solo lo shot corrente); Script → **Palette + Style Editor + Global Palette**.
- **Ztoryc T** — Board → **single-shot Board** (solo shot corrente); timeline
  animatic → **timeline nativa**.

![Ztoryc X — shot editing mode](screenshotDemo/04_SHOT_X.png)

![Ztoryc T — shot editing mode](screenshotDemo/05_SHOT_T.png)

Un **Ztoryc monitor panel** separato può essere messo su un secondo monitor per
vedere l'intero animatic anche in shot editing mode.

## 5. Pagina di avvio — creare un progetto

All'avvio (o *File → New Ztoryc Project*) la pagina di avvio raccoglie tutto il
necessario per iniziare uno storyboard.

![Pagina di avvio](screenshotDemo/00_STARTUP.png)

**Project** — *Project name*, *Location* (*Browse…*), *Production* (nome dello
show, usato in naming/export), *Title* (titolo episodio/progetto).
**Camera** — preset *Format*, *Width/Height* (px), *FPS*, *Duration (frames)*.
**Workflow** — *STORYBOARD* (default), *ANIMATIC*, *STOPMOTION*.
**Shot Numbering**
- *Style* — *Simple* (`sh010, sh020…`) o *Sequence* (`sq01_sh010, sq01_sh020…`).
- *Sequence prefix / Shot prefix* — lettere prima dei numeri (`sq`, `sh`).
- *Step* — incremento tra gli shot (10 → sh010, sh020 — lascia spazio per inserire).
- *Padding* — cifre del numero (`3` → `010`).
- *Start number* — numero del primo shot.
- *Initial shots* — quanti shot vuoti creare subito.

## 6. Aprire una scena / Creare una nuova scena

![Room Browser](screenshotDemo/06_BROWSER.png)

- **Apri un progetto / scena** dalla room **Browser**, o *File → Open*.
- **Crea una nuova scena** da *File → New Ztoryc Project* (pagina di avvio) o dal
  comando standard *New Scene*.
- All'apertura di una scena, Ztoryc può **rilevare automaticamente il workflow** (§7).

## 7. Workflow

Il menu **Workflow** (barra dei menu) cambia il workflow/tecnica attivo in
qualsiasi momento. Con *Automatic* attivo, aprendo una scena viene scelto il
workflow giusto in base al suo ruolo/tecnica (storyboard, cutout, stop-motion, …).
Le **opzioni di storyboard mode** (numerazione, layout del board) si impostano
nella pagina di avvio (§5) e nel tab *Project* del Production Tracker (§12).

## 8. Il Board — testi, panel, frecce

In **Modalità Animatic** il panel Board è la griglia degli shot. **Inserisci
testo** nelle celle del board — dialogo, azione e note per ogni panel.
Le note di continuità, come hook up o match cut, vanno nelle note: vedi **Appendice A**.

### Creazione automatica dei panel

I panel nascono da soli da quello che disegni dentro uno shot. La regola è che
**un panel è un disegno, non un fotogramma**:

- il disegno esposto si cerca **dentro le sotto-scene** (fino a tre livelli di
  profondità), così un personaggio riggato che tiene la posa non apre un panel
  nuovo solo perché la sotto-scena sta scorrendo;
- le **chiavi di colonna** e i **movimenti di camera** ne aprono sempre uno;
- un livello in **animazione piena** produrrebbe altrimenti un panel per
  fotogramma, quindi riceve invece una griglia regolare, al ritmo di
  **Panels/s** nella barra del Board (1–24, predefinito 1). È un *massimo*: i
  livelli più lenti continuano ad avere un panel per cambio di disegno.

### Frecce

Il panel **Ztoryc Arrows** (*Panels → Ztoryc Arrows*) è una libreria di frecce
direzionali da posare su un panel per indicare movimento o staging. Puoi
puntarlo a una **cartella tua** di frecce e ricaricare la libreria, così uno
studio può usare il proprio set.

## 9. Operazioni su shot e sequenze

Dal Board o dalla timeline animatic:
- **Aggiungi** uno shot (prima/dopo quello corrente).
- **Copia** (istanza condivisa) o **Clona** (sotto-scena del tutto indipendente).
- **Unisci** (merge) shot adiacenti.
- **Cancella** uno shot.
Gli shot possono essere raggruppati in **sequenze** (vedi numerazione §5); riordini
con il drag.

## 10. Audio

- **Carica traccia audio** — importa un file audio nella timeline principale
  (l'audio vive solo lì, mai nelle sotto-scene).
- **Aggiungi traccia audio** — lavora con **una o più** tracce.
- **Registra** un audio guida dal record audio (a destra, modalità Animatic).
- **Opzioni traccia audio** — nome, **volume**, **solo/mute**, visualizzazione waveform.
- **Modifica l'audio sul posto** — *Razor*, *Trim*, *Move*, *Paste* e *Delete*
  su un clip, dal menu col tasto destro; *Add Audio Track* e *Delete Audio
  Track* gestiscono le tracce.
- **Toggle Main audio** (shot editing mode) — ascolti la porzione audio dello shot.

## 11. Timeline animatic — editing

- **Transizioni** — una **dissolvenza incrociata** fra due shot adiacenti.
  Porta il puntatore sulla **giunzione** fra i due (il cursore si sdoppia) e
  **trascina** per aggiungerla, o riportala a zero per toglierla; la durata si
  legge sul blocco come `dissolve 12f`. Dal bordo destro di uno shot, tieni
  **⌥ Option** (Alt su Windows e Linux) e trascina per aprire una dissolvenza
  senza uscire dal trim.
  La dissolvenza è **vera**: la vedi nel viewer dell'animatic, viene
  renderizzata nel video esportato, e arriva al tuo software di montaggio come
  transizione autentica dentro l'`.fcpxml` (§20).
- **Editing tools** — **razor** (taglia uno shot), **roll** edit, ripple, slide, merge.
- **Modifica altezza tracce** — trascina il bordo inferiore di una traccia
  video/audio; le altezze vengono ricordate.
- **Toggle Match shot duration** (shot editing mode) — vedi §4.

## 12. Room Production Tracker

Una matrice in stile Kitsu: **righe = shot, colonne = task**. Ogni cella mostra lo
**status** del task col colore Kitsu (Todo / Ready / WIP / WFA / Retake / Done).
Tab: **Shots · Project · Team · Assets · Workflows**.

![Production Tracker](screenshotDemo/01A_PT_production.png)

![Project / production data](screenshotDemo/01A_PROJECT.png)

![Shots](screenshotDemo/01AB_PT_SHOTS.png)

![Assets](screenshotDemo/01C_PT_ASSET.png)

![Team](screenshotDemo/01D_PT_TEAM_V2.png)

![Workflows](screenshotDemo/01E_PT_WORKFLOW.png)

- **Project / dati di produzione** — produzione, **code**, stagione, episodio,
  titolo, tecnica di default, pattern di naming.
- **Shots** — tutti gli shot di tutti gli storyboard, con timing e status per task
  (clic per modificare; selezione multipla per modifiche in blocco, con undo).
- **Assets** — la lista asset del progetto con la sua pipeline di task.
- **Team** — le persone della produzione.
- **Workflows** — definisci le tecniche e i loro task type.
- **Connessione Kitsu** — *Connect to Kitsu…* (vedi sotto).
- **Export Project Spreadsheet** — un `.xlsx` con tutti gli storyboard e i tab.

### Connessione Kitsu (M5)
*Project → Connect to Kitsu…* apre il dialog di connessione.

<!-- [screenshot da aggiungere: dialog Connect to Kitsu] -->

1. **URL / email / password → Connect** — mostra i progetti aperti + la mappa status.
2. **Link selected** — collega un progetto Kitsu esistente e scarica i metadati
   (Production e Code diventano read-only — li gestisce Kitsu).
3. **Create new in Kitsu** — crea il progetto dai campi di Ztoryc *(richiede ruolo
   admin/manager)*.
4. **Push shots to Kitsu →** — invia la lista shot (solo push: mai riscaricata).

## 13. Room Thumbnails

Un'unica grande tela a griglia per schizzare velocemente **tutto** il board.
Disegni le thumbnail, poi **Export to Board**: ogni panel diventa uno shot reale
(sotto-scena + livello `Rough`). Panel adiacenti si possono **unire come
panoramica** (un'unica immagine larga per i movimenti di camera). Include transform
tool (move/copy/scale/rotate + lazo), undo/redo e zoom con la rotella.

![Room Thumbnails](screenshotDemo/02_THUMBS.png)

### Dalla carta e ritorno

La room funziona anche **su carta**.

- **Print Thumbnail Sheet** — un PDF A4 della griglia, o **vuoto da disegnare**
  oppure **con le thumbnail che hai già**.
- Ci disegni sopra, poi lo riporti dentro: **importi una foto o una scansione**
  — il foglio viene raddrizzato e ritagliato, e ogni panel finisce nella sua
  casella — oppure lo **riprendi con una webcam o una scheda di acquisizione** e
  importi direttamente dalla telecamera.

Due cose da sapere. Il foglio dev'essere stato stampato per lo **stesso numero di
colonne** della room: le righe crescono e basta, ma una colonna non si spezza mai
fra due pagine. E i panel si posano **nell'ordine in cui li acquisisci**, non
secondo il numero di pagina stampato sul foglio — i fogli vuoti sono fatti per
essere fotocopiati, quindi ogni copia porta lo stesso codice. Le caselle vuote
non sovrascrivono mai quello che c'è già, e i panel disegnati troppo chiari per
essere riconosciuti vengono saltati ed elencati per nome, così puoi ripassarli
più scuri e riprendere il foglio.

## 14. Caricare lo script

Importa una sceneggiatura nello **Script panel** (a destra, modalità Animatic). Lo
script resta disponibile col progetto, così puoi consultarlo mentre lavori al board.

## 15. Shot editing — disegno, camera, luce

Dentro uno shot (doppio click per entrarci) disegni **pose, livelli e
animazione** con gli strumenti di Tahoma2D.

### Movimento camera

La camera si anima **qui**, dentro la sotto-scena — mai dalla timeline
dell'animatic. Il board poi il movimento lo mostra invece di nasconderlo: il
panel viene disegnato con l'inquadratura **allargata** quanto basta a contenere
sia lo START sia lo STOP del movimento, con sopra i classici rettangoli, le
frecce e le lettere A→B. Uno shot con due movimenti dà due panel, letterati in
ordine.

**Show camera-move labels (Trk In, Pan…)** accende e spegne l'etichetta del tipo.

### Direzione della luce

Un panel può portarsi dietro una **direzione della luce**: una freccia conica in
3D che trascini sopra il disegno. Non è solo un angolo —

- la **profondità** va dal fondale alla camera, così puoi dire che la luce viene
  da dietro il soggetto oppure da accanto all'obiettivo;
- l'**apertura** è l'angolo del fascio, dallo spot stretto alla luce diffusa;
- **Light colour (temperature)** ne imposta il colore.

Mentre trascini compaiono il solicello, il fascio traslucido e la lettura di
angolo, profondità e apertura. **Show light-direction arrows** (**L**) le accende
e spegne su tutto il board, e **Remove Light Direction** toglie quella del panel.

La freccia viene **impressa nelle thumbnail del board e nel PDF dello
storyboard**, così chi illumina lo shot riceve l'indicazione insieme al disegno.

## 16. ZtoRig — pose, correttive, bocche

*Panels → ZtoRig.* La parte di rigging di Ztoryc, per i personaggi costruiti su
uno **scheletro plastic**. Non sostituisce il Plastic tool: ci sta sopra e si
ricorda quello che costruisci. Tre tab.

**Poses** — registri la posa corrente come **azione** con un nome, e poi la
riusi. Ogni fotogramma porta una *forza*: `0` è la posa a riposo, `1` la posa
esattamente com'è stata registrata. I valori fuori da `0…1` sono ammessi
apposta — è così che spingi oltre l'estremo, o che tiri indietro. Un'azione può
essere limitata a uno scheletro solo oppure offerta a tutti.

**Correctives** — una giuntura che si piega male si corregge **scolpendola**, e
la correzione è guidata dall'**angolo della giuntura stessa**: il gomito si
aggiusta da sé mentre si piega, senza una chiave da nessuna parte. Cancellare
una correttiva perde la forma scolpita.

**Mouths** — i set di bocche che usa il lip sync (§17). Un livello può tenerne
**più d'uno** — la stessa bocca disegnata felice e triste — e un set si salva
**accanto al livello**, così viaggia col personaggio: chi importa la sotto-scena
si porta dietro i disegni *e* le istruzioni per usarli.

> ZtoRig è la parte più giovane di Ztoryc, e si sta ancora muovendo.

## 17. Lip sync

Tre comandi separati, e la separazione è voluta: il **tempo** viene dal suono,
la **mappatura** appartiene ai disegni e si fa una volta per personaggio, e
**quale set** usare cambia ogni volta che il personaggio si gira.

**1 — Genera le colonne dei fonemi.** *Xsheet → Lip Sync…* per lo shot in cui
sei dentro, oppure *Xsheet → Generate Lip Sync Columns…* per più shot insieme,
presi dal Board.
- Se il dialogo è **scritto nei panel**, le parole vengono *allineate* alla
  registrazione: il testo dice cosa è stato detto, e al motore resta solo da
  cronometrarlo. Serve la **lingua** — i modelli sono uno per lingua.
- Se non c'è niente di scritto, scegli **Sound only (Rhubarb)**, che guarda
  invece la forma dell'onda. Meno preciso, ma non chiede nulla.

**2 — Mappa le bocche.** Nel tab *Mouths* di ZtoRig (§16), una volta per
personaggio.

**3 — Assign Mouth Drawings…** *(menu Xsheet)* — dici quale set mappato usare su
quale tratto dello shot.

> ⚠️ **Non** è *Apply Lip Sync to Column* di Tahoma2D, che è il comando di
> Rhubarb e fa un altro lavoro. Questo assegna i **disegni**.

La finestra del lip sync resta aperta e segue quello che fai: mappi un
personaggio in ZtoRig e torni indietro — le righe si aggiornano da sole.

## 18. Novità rispetto a Tahoma2D

**Operazioni sulle chiavi** (sulle chiavi selezionate)
- **Keys Follow Exposure** — se attivo, selezionando le celle selezioni anche le
  chiavi sopra: celle e chiavi si spostano/stirano insieme.
- **Repeat** *(con opzione **Loop**)* — ripete le chiavi N volte; *Loop* = ciclo continuo.
- **Swing** — riproduce avanti e poi indietro (A→B→A).
- **Invert / Revert** — inverte l'ordine delle chiavi.
- **Time Stretch** — riscala un blocco (celle + chiavi insieme, in proporzione).
- **Increase / Decrease step** — allarga o stringe la spaziatura delle chiavi (e i gap).

**Celle & raster**
- **Rolling cels** — roll/ripple-trim di un intervallo di celle, spostando i vicini.
- **AutoFill sullo Smart Raster** — riempie le aree chiuse sui livelli smart-raster.
- **Sequenze immagini con `-`** — `frame-0006.jpg` (trattino) letto come sequenza.

## 19. Leggere le chiavi — il diamante

Un personaggio riggato ha **due cose indipendenti** su cui puoi mettere delle chiavi: la
**trasformazione di colonna** (posizione, rotazione, scala…) e la **posa plastic** (la
forma dello scheletro). Ztoryc le mostra entrambe in un solo diamante, sia nell'xsheet
sia sul bottone **Set Key** del viewer:

- la **metà sinistra** dice *quale* sistema tiene la chiave — **bianco** per la
  trasformazione, **oro** per la posa plastic, oppure bianco sopra e oro sotto quando una
  chiave parziale le tiene entrambe;
- la **metà destra** dice quanto è completa: piena quando c'è tutto, vuota quando la
  chiave è **parziale**. Quando un sistema è completo e l'altro solo in parte, la metà
  destra si divide: il quarto in alto mostra il sistema parziale, quello in basso resta
  vuoto.

![Legenda del diamante chiave](images/keyframe_diamond_legend.svg)

**Set Key nel viewer** cicla verso la chiave completa e solo da lì la rimuove: clicca su
una chiave parziale per completarla, su una chiave di sola posa per aggiungere la
trasformazione, su una chiave completa per cancellarla. Cosa conti come "completa" lo
decide la **portata della chiave globale** (il menu *Key:* nelle opzioni dell'Animate e
del Plastic tool — Stage / Plastic / All): con portata *Stage* la posa viene ignorata del
tutto e una colonna riggata si comporta come una normale. Passa il mouse sul bottone per
leggere lo stato corrente e cosa farà il click.

---

## 20. Export

Sta tutto sotto *File → Export*.

**Production Spreadsheet (XLSX / CSV)…** — il foglio di lavoro di produzione, per
scena o per l'intero progetto.

**Storyboard PDF…** — il board stampabile, con logo dello studio opzionale.

**Shots as TNZ…** — ogni shot in un `.tnz` autonomo, che eredita i metadati di
progetto e si chiama come lo shot (`sh010.tnz`, o `sq01_sh010.tnz` con le sequenze).
Task e versione vanno nel nome del render: *Output Settings › Name from project pattern…*

### Shots to New Project… — consegnare il lavoro a un animatore

Esporta gli shot come **progetto completo e autosufficiente**, con dentro copiati
gli asset che servono. Il dialogo chiede due cose.

**Target application** — chi lo aprirà:
- **Ztoryc** — tutto com'è.
- **Tahoma2D** — toglie i marker In/Out che esistono solo in Ztoryc e scrive un
  `tahomaproject.xml`, così **Tahoma2D originale** riconosce il progetto.
- **OpenToonz** — converte le scene esportate a **hold espliciti** e scrive un
  file di progetto leggibile da OpenToonz.

**Asset organization** — dove le scene esportate tengono il materiale che usano:
cartelle di progetto (`drawings`, `extras`…), sotto-cartelle per scena dentro
quelle, oppure una cartella di asset accanto a ogni scena. Lasciando *Customize
asset folders* non spuntato, il progetto esportato eredita e basta la
disposizione di quello corrente.

### Animatic… — il video, e il montaggio per il tuo NLE

**Export mode** decide la forma di quello che esce:
- **Full animatic** — tutti gli shot in sequenza, un file solo.
- **Shot range** — lo stesso, limitato a un tratto.
- **One clip per shot** — un file per shot. È la modalità che serve a un montatore.

Con i clip separati per shot arrivano anche:
- **Also export editing timeline (.fcpxml)** — un montaggio che dispone i clip su
  una timeline, pronto da importare in **DaVinci Resolve**, **Premiere Pro** o
  **Final Cut Pro**. I clip sono referenziati per nome, quindi l'NLE li trova
  accanto al file. Le dissolvenze impostate nell'animatic arrivano come
  transizioni vere. *(Disponibile solo con **One clip per shot**: la timeline
  fa riferimento a quei clip.)*
- **Upload clips to Kitsu after export** — ogni clip va al task del suo shot,
  associato per nome e codice `{TASK}`, e il task passa a **WFA**.

---

## Appendice A — Note di storyboard: un vocabolario comune

Le note brevi scritte accanto a un panel dicono a layout e animazione quello che
il disegno da solo non può dire: che cosa continua dallo shot prima, che cosa si
riusa, come si muove la camera. Ztoryc non ha un comando apposta: si scrivono nel
campo **Notes** del panel.

- Gli **shot** si indicano con il numero (sh010, sh020). Le **lettere** A, B, C
  indicano le inquadrature successive dentro lo **stesso shot**, quando la camera
  si muove: A è la partenza, B l'arrivo, C l'eventuale terza posizione.
- Il raccordo si scrive ai due lati del taglio: `H/U to sh040` nell'**ultimo panel**
  dello shot che esce, `H/U from sh030` nel **primo panel** di quello che entra.
- Le altre note di continuità vanno nel primo panel dello shot che entra, con lo
  shot a cui si riferiscono: `MATCH CUT sh030`.
- Le note escono sotto ogni panel nel **PDF dello storyboard**. Il **foglio di
  lavorazione** (Excel, CSV) porta solo le note dello shot o, se mancano, quelle
  del primo panel. A Kitsu **non** arrivano.
- Il numero dello shot è testo semplice: **se rinumeri, non si aggiorna**.

![Le note scritte nel Board](images/board_notes.jpg)

In questo board SH010 è un solo shot con un movimento di camera, quindi la nota è
`PAN A→B (R)`. Il raccordo fra SH060 e SH070 si scrive due volte: `H/U to SH070`
nell'ultimo panel di SH060 (2/2) e `H/U from SH060` nel primo panel di SH070.

Uno standard ufficiale non c'è, e l'uso cambia da studio a studio: la lista va
concordata con la squadra prima di cominciare.

### Continuità tra gli shot

| Nota | Significato | Fonte |
|---|---|---|
| `H/U from sh030` (hook up) | Nel primo panel: posa, posizione e movimento riprendono dalla fine di sh030, lo shot precedente | H, P |
| `H/U to sh040` (hook up) | Nell'ultimo panel: posa, posizione e movimento continuano all'inizio di sh040, lo shot successivo | H, P |
| `MATCH CUT sh030` | Il personaggio o la forma sta nello stesso punto dello schermo della fine di sh030; il resto può cambiare | M |
| `CUT ON ACTION` | Il taglio cade a metà di un movimento, che lo nasconde | – |
| `MATCH SPEED sh030` | Stessa velocità di sh030 per camera, fondale o personaggio | – |
| `SCREEN DIR. L→R` | Direzione del movimento da mantenere da uno shot all'altro | V |
| `180° / CROSS THE LINE` | La camera resta da un lato della linea d'azione, oppure la scavalca apposta | V |
| `JUMP CUT` | Taglio fra due inquadrature quasi uguali: di solito è un errore, quindi va scritto quando è voluto | T |
| `CONT.` | L'azione o la battuta continua nel panel o nello shot dopo | H, P |

### Riuso

| Nota | Significato | Fonte |
|---|---|---|
| `S/A sh010 (same as)` | Stesso materiale di sh010: dire che cosa (S/A BG, S/A layout, S/A anim.) | H, P |
| `W/O sh010 (works out of)` | Costruito dal materiale di sh010, con modifiche | H |
| `STOCK / STK` | Preso dalla libreria della serie | H, P |
| `CUT IN` | Inquadratura più stretta che riusa i disegni già fatti per quella larga | H |
| `CYCLE / RPT` | Animazione che si ripete | T, M, P |
| `FLIP` (anche `FLOP`) | Disegno specchiato fra destra e sinistra. Nel cinema e nella stampa «flop» è questo e «flip» è sottosopra: nel dubbio scrivere FLIP H o FLIP V | M (come «flop») |

### Livelli

| Nota | Significato | Fonte |
|---|---|---|
| `BG` | Fondale | H |
| `BG ONLY` | Nessun personaggio in campo | – |
| `OL` | Overlay: scenografia davanti all'animazione | H, T |
| `UL` | Underlay: scenografia fra il fondale e l'animazione | H, T |
| `OL/UL` | Scenografia con animazione sia davanti sia dietro | H |
| `HELD CEL` | Oggetto disegnato come un personaggio ma fermo in questo shot, perché si muoverà dopo | H |
| `REG. TO BG` | Il personaggio passa dietro una linea del fondale senza un livello separato | H |

### Camera

| Nota | Significato | Fonte |
|---|---|---|
| `TRUCK IN / OUT` | La camera si avvicina alla scena, o se ne allontana: i livelli vicini cambiano misura più in fretta di quelli lontani | H, M |
| `ZOOM IN / OUT` | La camera sta ferma e cambia la focale dell'obiettivo: tutto cambia misura nella stessa proporzione | – |
| `PAN A→B` | La camera si sposta lungo la scena dalla posizione A alla posizione B (aggiungere L, R, U, D o DIAG.) | T, M, P |
| `FOLLOW PAN` | La camera si muove con il soggetto | P |
| `ZIP PAN` | Panoramica velocissima, sfocata | M |
| `REPEAT PAN` | Fondale che si ripete sotto un movimento lungo | H |
| `MULTIPLANE` | Livelli a distanze diverse si muovono a velocità diverse | T, P |
| `CAM SHAKE` | Camera che trema | T, P |
| `EASE IN / OUT` | Il movimento parte o si ferma gradualmente: scrivere quale dei due | T, P |
| `FIELD / FLD` | Ampiezza dell'area vista dalla camera | H, T, M, P |

**Truck o zoom?** In animazione 2D si usano spesso come sinonimi, perché su un
disegno piatto il risultato è lo stesso. La differenza conta nelle scene
**multiplane** e in **3D**: con il truck cambiano la prospettiva e i rapporti fra i
livelli, con lo zoom no. In quei casi va scritto quello giusto.

### Transizioni

| Nota | Significato | Fonte |
|---|---|---|
| `CUT` | Stacco | T, M |
| `X-DISS` | Dissolvenza incrociata | H, T, P |
| `F.I. / F.O.` | Apertura e chiusura in dissolvenza | T, P |
| `WIPE` | Un'immagine sostituisce l'altra attraversando il quadro | H, P |

### Recitazione e suono

| Nota | Significato | Fonte |
|---|---|---|
| `HOLD` | La posa resta ferma | T, M |
| `SETTLE` | Piccolo assestamento nella posa finale | – |
| `CHEAT` | Posizione o misura alterata perché in questa inquadratura funziona meglio | – |
| `O.S.` | Fuori campo: il personaggio è nella scena ma non nel quadro | – |
| `V.O.` | Voce fuori scena: non la pronuncia nessuno in campo | M |
| `SFX` | Effetto sonoro | – |
| `WALLA` | Brusio di folla, senza parole riconoscibili | – |

### Sugli storyboard giapponesi

| Nota | Significato | Fonte |
|---|---|---|
| `同ポジ (dō-poji)` | Stessa posizione di camera dello shot precedente | P |
| `兼用 (ken'yō) / BANK` | Layout o shot riutilizzato | P |
| `T.U. / T.B.` | Track up, track back: più vicino, più lontano | P |
| `O.L.` | **Dissolvenza**, non overlay | P |

### Fonti

Le definizioni sono scritte per questo manuale; le lettere dicono dove il termine
è attestato.
- **H** — [Note di layout di Hanna-Barbera](https://eclass.aegean.gr/modules/document/file.php/511154/Theory/HB_LayoutNotes.pdf), dello staff dello studio.
- **T** — [Glossario Toon Boom](https://docs.toonboom.com/help/glossary/glossary/glossary.html).
- **M** — [Malane Newman, glossario di animazione e cartooning](https://malanenewman.com/glossary-animation-and-cartooning-terminology/).
- **P** — [Elenco di termini di animazione, in cinese](https://iamqqq2002.pixnet.net/blog/posts/8173949732), raccolta
  personale che l'autore stesso dichiara non verificata.
- **V** — [Videomaker, cinque tipi di continuità](https://www.videomaker.com/article/7468-edit-suite-five-types-of-continuity).
- **–** — uso comune: per questa lista non è stata trovata una fonte scritta.

**Il manuale europeo.** La cosa più vicina a uno standard comune europeo è stata
[*The European Animation Industry's Production Handbook*](https://books.google.com/books/about/The_European_Animation_Industry_s_Produc.html?id=vK2FrgEACAAJ) di Pierre Ayma,
pubblicato da CARTOON, l'associazione di Cartoon Forum, e soprannominato «The
Technical Bible». Tre animatori girarono gli studi d'Europa per due anni per
raccogliere il loro modo di lavorare. Ha avuto una sola edizione e non ne è stata
trovata una copia in rete, quindi **questa lista non viene da lì**. La sua storia è
raccontata in
[Cole e Barberá-Tomás, *Negotiating conventions and creating community*](https://doi.org/10.1093/jeg/lbu025)
(Journal of Economic Geography, 2014).
