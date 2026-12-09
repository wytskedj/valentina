# AGENTS.md

Valentina is a Qt 5 and Qt 6 patternmaking suite (Valentina, Tape, and Puzzle) built with Qbs. These notes are for anyone changing the tree, including coding agents. Platform build steps live in the [wiki](https://gitlab.com/smart-pattern/valentina/-/wikis/home). The job steps in `.github/workflows/` are the definition of each CI configuration. When a mirror job fails and you have that compiler and Qt, reproduce the job with those. Day to day, build with the toolchain you have.

## Keep this file current

When a failed build, a review, or a bug teaches a constraint the next contributor would hit, add it here in the same change. State the failure mode and how to apply it. Name the file or the function. Leave out line numbers and "fixed in" commits. Those rot, and the failure mode does not.

When a note here stops being true, rewrite or delete it in the change that made it stale. Private notes for one organization do not belong in this file. It is published with the source.

## Where changes land

The canonical repository is GitLab `smart-pattern/valentina`. GitHub `dismine/valentina` is a push mirror that GitLab force-syncs. Push to GitLab. A merge that exists only on the GitHub mirror is discarded on the next sync.

`master` holds major releases. `develop` is the next release, and it is the branch CI tests. `vZ.Y.x` branches hold bugfixes for a stable release. History on these branches is linear. Bring a change in by cherry-pick, then push to GitLab.

Some commit hooks append a `Branch:` trailer and append another one when the message already has one. After a squash or amend, `git log -1 --format=%B` should show a single `Branch:` line, naming the branch the commit sits on.

## CI is the acceptance gate

Workflows run on the GitHub mirror:

- `windows.yml` on pushes and pull requests to `develop` and `master`
- `conan-outdated.yml` on a weekly schedule

`windows.yml` builds two Windows Qt 6 variants with MSVC and runs `valentinaTest` in both. The Linux and macOS workflows were removed: the rolling Linux container shipped a GCC whose Qt 5 headers no longer compile (`type_traits:3362: error: noexcept-expression evaluates to 'false'`), and the macOS jobs were two hours of configurations nobody here can read. The constraints those jobs were the only proof of stay listed below, because a contributor building on Linux or Qt 5 still meets them.

A fork run has no signing, symbol-upload or deploy secrets, so every step that needs one is guarded by an env flag set in the job's `env:` block — `HAS_SIGNING_SECRETS`, `HAS_SYMBOL_SECRETS`, `HAS_DEPLOY_SECRETS` — and the build and `Tests` steps stay unconditional so a fork still compiles and reports. A secret cannot be read in a step's `if:`, only through `env:`; a new secret-using step has to be added to one of those flags, or the job fails at that step on the first fork run. `project.enableSigning` follows the same flag, and `signingThumbprint` gets a placeholder when the secret is absent, because an empty `property:` is a qbs parse error. A path filter skips the build jobs when the change does not touch sources, the workflow file, or `scripts/upload_symbols.py`.

Push `develop` when the change is ready for that gate. Build and run the tests you can with the compilers you have. A follow-up push whose only purpose is to read an error you could have produced locally repeats the whole matrix.

Most contributors have one Qt and one operating system. A configuration you cannot build is proved only by the mirror job for that configuration. Say which jobs you could not run. A green build on the Qt you have says nothing about the others.

What each missing environment is the only proof of:

- Qt 5 has no `QList` sized constructors (`QList<T>(count)`, `QList<T>(count, value)`) and no `QStringList::fill`. Build the list with `reserve` and `append`. `_L1` comes from `src/libs/vmisc/compatibility.h`. Include that header when `QT_VERSION < 6.4.0`. A guard of `< 6.0.0` still breaks the AppImage job.
- The AppImage image carries an older Qt 6 than the distro Qt 6 jobs. `Qt::Literals` is not a namespace on that image (the suggestion `QtLiterals` is not a substitute), and `_L1` still comes from the compatibility header.
- Clang Qt 5 builds with `-Werror,-Wsign-conversion`. `QFlags | Qt::Key` is an unsigned `QFlags::Int`. Passing that to `QKeySequence(int)` fails `vvalentinashortcutmanager.h`. On Qt 5 combine `static_cast<int>(modifiers) | static_cast<int>(key)`. On Qt 6 construct a `QKeyCombination`.
- `QTextLayout::formats()` returns `QVector` on Qt 5 and `QList` on Qt 6. Assigning the result to `QList` fails both Qt 5 jobs in `FormatAt` (`tst_formulahighlight.cpp`). Keep the return value with `auto`.
- MSVC includes `windows.h`, which defines `far`, `near`, `small` and `hyper` as macros - `rpcndr.h` is what makes `small` a `char`. A local with any of those names is a syntax error on Windows only, and the error points at the declaration (`error C2632: int followed by ...`, then `C2513: const int: no variable declared`), not at the name. `tst_vpiece.cpp` lost a local called `small` that way and now says `smallInk`. `VBank` needs the names `small` and `middle` for its groups, so `vbank.h` and `vbank.cpp` wrap the class in `#pragma push_macro("small")` and `#undef small`, with `pop_macro` at the end. Any new file that wants one of these names does the same.
  `/Wall` also reports a namespace-scope `const` in a `.cpp` that nothing reads (`C5264`, "'x': 'const' variable is not used"), and that one is invisible locally: the GCC flag list in `qbs/modules/buildconfig/buildconfig.qbs` ends in `-Wno-unused`, so the suite compiles clean while Windows stops. A `constexpr` helper left in a test's anonymous namespace did exactly that. Replace that `-Wno-unused` with `-Wunused-variable`, `-Wunused-function` and `-Wunused-const-variable=2` for one full rebuild to find them; header constants are reported per translation unit by GCC but MSVC leaves them alone, so only the ones in the `.cpp` itself matter. CI runs `valentinaTest` with `-silent` and `QT_QPA_PLATFORM=offscreen`. QTest writes to `OutputDebugString` when stderr is not a console. The autotest runner adds the environment list from `valentina.qbs`. `qbs.commonRunEnvironment` is empty, and a `PATH` entry replaces `PATH`. The Windows block used to set `PATH` to only the install directory, so the test process could not find `python`. Prepend the install directory to `Environment.getEnv("PATH")`. `QT_FORCE_STDERR_LOGGING` has to be on that same list. Until it is, the log shows only `exit code 1` after a full suite. `parserTest` is not QTest, so its output next to a silent `valentinaTest` failure is the tell. Where you have a Windows Qt 6 build, run `valentinaTest` with no `-silent`. One data row is `valentinaTest 'TestName:<data tag>'`, with no class prefix. With no Windows machine, that job's log is the result.
- `VNestingTransport::SubmitExecutable` starts the local engine with `QProcess`. On Windows that is `CreateProcess`, which does not run a shebang script. `TST_VNestingHttpClient::LocalEngineCarriesTheJob` then fails with "The nesting program did not start." The stand-in program is the Python interpreter, and the script is an argument (`SetEngine`).
- After cherry-picking a workflow, grep the destination matrix for every literal the commit branches on (macOS target names, Qt versions). A condition that matched on the source branch can match nothing after the matrix has moved, and the job still goes green. Reading the workflow file needs no extra toolchain.
- Signing, notarization, and symbol-upload secrets live on the mirror. Those steps have no local equivalent.

Read the Linux and Windows logs when those jobs finish. A macOS result arrives later and is a separate fact.

## CPU baseline

Keep generated code at the Qt 5.15 baseline: generic x86-64, SSE2. POPCNT, SSE4.2, and AVX wait for an explicit maintainer decision to raise that baseline. An MSVC intrinsic such as `__popcnt` ignores `/arch` and emits the opcode directly.

Classic simple nesting is the layout mode that keeps running on this baseline. Modern nesting implementations are likely to need a newer instruction set. They are an additional engine for machines that can run them. They leave classic simple nesting in place.

immer 0.9.1 hardcodes `#define IMMER_HAS_BUILTIN_POPCOUNT 1` with no `#ifndef`, so a compiler `-D` cannot override it. On MSVC that becomes `__popcnt` with no CPUID check, and the first insert into a `VContainer` immer map illegal-instructions any CPU older than Nehalem. `scripts/patch_immer_popcount.py` rewrites the cached header after `conan install` on Windows. If `conanfile.py` bumps immer, re-read the script. It fails when the line it expects is gone. The upstream report is [immer issue 327](https://github.com/arximboldi/immer/issues/327).

## Style

Format C++ with `clang-format-20`. The tree is not fully clean under that version. Format the lines you changed, or match the surrounding style by hand. Running `clang-format-20 -i` on a whole existing file reflows unrelated code. A new file you authored can be formatted in full.

For Sonar `cpp:S5350`, write `const T *p` when every use through the pointer is const. `T *const p` does not satisfy the rule.

## Pattern file format

A new element or attribute needs a new XSD version and a converter step, including on `develop` before a release. Copy the current max schema forward. `PatternMaxVer` is 1.2.5 in `src/libs/ifc/xml/vpatternconverter.h`. Add the new schema to `src/libs/ifc/schema.qrc`, bump `PatternMaxVer`, `PatternMaxVerStr`, and `CurrentSchema`, register it in `XSDSchemas()` and `ApplyPatches()`, and update the `IsReadOnly` static assert. Bump test `.val` files that use the new markup. `TST_XSDShema` picks the new schema up on its own. Editing the current max XSD in place ships a format change with no version.

`VAbstractConverter::ValidateInputFile` checks the schema for the version the file declares. It does not use the max schema for a version it already knows. A writer that emits a new attribute while still stamping the old version saves files the old schema rejects, and the converter never runs. The schema for that stamped version has to accept the attribute, and the new version is what the writer stamps afterwards. A new max schema alone does not open those files.

That happened to Puzzle layouts. `VPLayoutFileWriter::WriteSheet` writes `sheetOrientation` on `sheet`. The writer still stamped layout 0.2.3, and `src/libs/ifc/schema/layout/v0.2.3.xsd` did not declare the attribute, so opening the file reported that `sheetOrientation` is not declared for `sheet`. The version on the file is the stamp, not the edit that added the attribute. Layout 0.2.3 added `group` in `VPLayoutFileWriter::WritePiece` and declared it. `WriteSheet` gained `sheetOrientation` afterwards, and that writer change needed its own version even though 0.2.3 was still unreleased. Find it with `git log -S` on the attribute in the writer, not with the history of the XSD. `LayoutMaxVer` is 0.2.4 in `src/libs/ifc/xml/vlayoutconverter.h`. The 0.2.3 schema still accepts the attribute because those files say version 0.2.3. `ToV0_2_4` only sets the version. `VPLayoutFileReader::ReadSheet` calls `VPSheet::AdoptLegacySheet` when the attribute is absent, and that path transposes a landscape sheet. Adding the attribute in the converter changes those sheets.

`VAbstractConverter::Convert()` opens a `QTemporaryFile` in `QDir::tempPath()`. Launched from an MSYS shell whose `TEMP`/`TMP`/`TMPDIR` point at `/tmp`, a native Valentina sees no usable temp directory, falls back to `C:/Windows`, and every conversion of an older pattern stops with `Error opening a temp file: Toegang geweigerd.` No test drives `Convert()`, so the suite stays green while opening any older file fails. Reproduce a conversion through a `.bat` that sets `TMP`, `TEMP`, `TMPDIR` to a Windows path.

Version 1.2.5 moved the graded size stack from the pattern onto the piece. `VAbstractPattern` keeps `m_gradedPieceSizes` and `m_gradedPieceAnchors`, both keyed by piece id, `ReadGradedPieces()` fills them from `gradedSizes`/`gradedAnchor` on each `<detail>`, and `ToV1_2_5()` copies the old global pair onto the piece whose nodes contain the anchor. A pattern whose anchor names no node of any piece loses the stack on purpose: the anchor is the piece's own point. Version 1.2.6 added `gradedSeamAllowance` on the same `<detail>`, and `ToV1_2_6()` only stamps the version, so an older file draws no allowance: before 1.2.6 the stack had no switch to remember.

`VFormula` stores a raw `VContainer *` and does not copy the container. A helper that points it at a stack `VContainer` dangles after the call returns. Transient variables such as `CurrentLength` have to live in the tool's own `data` for the property-browser formula editor. The immer migration moved `RemoveVariable("CurrentLength")` earlier in `VToolCut::Create` and `VToolAlongLine::Create`, which dropped that name from the tool snapshot the editor reads. When a formula used to work, run `git log -S` on the line that mutates the shared container, not only on the function that crashes. A moved call keeps the same text, so a log of the crashing function alone hides it.


`VAbstractCurve::GetLengthByPoint` measures the polyline the drawing keeps, not the ideal curve. `VArc::ToSplinePath`
hands its approximation scale to the path, but the sub-splines were built before that and keep their own, so an arc's
polyline is coarse: a half circle of radius 100 mm came out 0.017 mm short, which no test can compare with a radius
computation at a thousandth of a millimetre. A line that cuts the curve steeply keeps the error small, because the
measured point is then a crossing of the polyline rather than a shallow slide along it: a chord of a quarter circle,
crossing at 5 and 85 degrees, was off by 0.0001.

A tool that registers a derived variable has to take back the name it registered before. `VContainer::AddVariable`
refreshes an existing name in place and does not touch the old entry when a new name is picked, so a second creation
of the same tool in one container leaves `A5_l` holding the first value beside a fresh `A5_l2`, and a formula reading
`A5_l` never sees the new one. In the application a lite parse clears `VarType::CurveLength` first, which is what makes
the plain name come back, but code that creates a tool twice — a test, or a caller that skips the clear — must look the
name up by the point's own id (`GetReferences().contains(pointId)`) before hunting for a numbered one.

A default that is empty cannot be read with `GetParametrString`. `VPattern::ParsePieceDataTag` reads the hand-filled piece label — `patternName`, `partName`, `cutQuantity` — with `GetParametrEmptyString` for the two names. `GetParametrString(domElement, name, QString())` throws `VExceptionEmptyParameter` when the attribute is absent and the default is empty, and every piece that never filled the form has it absent, so the pattern fails to open with "Got empty parameter patternName".

The piece label is three values and nothing else: the pattern name, the part name and `%1 keer knippen`, which is written also when the count is one. `VTextManager::SimpleLabelLines` prints no field name and has no interfacing line, and `VTextGraphicsItem::paint` fills the pale `LabelBackgroundColor` block for the pattern label only, so the piece label is text straight on the piece. A fourth field, or a picture, is a format change: the 1.2.7 schema still declares `interfacing`, `showLogo` and a `<logo>` child under `data` and the reader drops them, which is what lets a pattern saved while they existed open. Nothing writes them; a writer that starts again has to declare the same shape (`(line*, logo?)`, the picture last) or it saves a file its own schema rejects.

The label form's rows are Dutch (`Patroonnaam`, `Patroondeel`, `Aantal keer knippen`) while the tab names in the `.ui` are English; the font size is set on the Labels sub-tab (`comboBoxPieceLabelSize`), reaches the drawing as `VPieceLabelData::GetFontSize()` and is applied in `VToolSeamAllowance::SetLabelItem` for the details and in `VLayoutPiece::SetPieceText` for the export.

## Piece geometry and classic simple nesting

`VToolSeamAllowance::ComputePieceGeometry` and the `Render*` helpers evaluate formulas through the shared `VContainer`. qmuparser evaluation is not thread-safe across pieces, because it mutates `QSharedData` refcounts on objects the pieces share. Recompute pieces one after another on the GUI thread. A cross-piece `QtConcurrent::map` has corrupted the heap on multi-piece patterns, and only in release CI.

Classic simple nesting is the in-process layout: `VLayoutGenerator::Generate` and `VPosition::ArrangeDetail`, used when "Nest with the chosen engine" is off. A pluggable external engine or a remote nesting API goes through `GenerateLayoutOnline` and is a separate path. The thread-pool rule here is about classic simple nesting only.

That mode stays, so a machine on the CPU baseline still has a layout. The reason is in the CPU baseline section.

Classic simple nesting nests `QtConcurrent`. `GenerateLayout` runs `VLayoutGenerator::Generate` on the global pool, and `VPosition::ArrangeDetail` then starts a `QtConcurrent::mapped`. The inner `mapped` uses the dedicated `nestingThreadPool` in `src/libs/vlayout/vposition.cpp`. Blocking a global-pool worker on more global-pool work deadlocks when `QThread::idealThreadCount()` is 1: the process sits at 0% CPU with one pooled thread. `QtConcurrent::run(...).result()` can run the work on the waiting thread. `QFuture::waitForFinished()` on a `mapped` future does not. Reproduce with `taskset -c 0`.

A `QGraphicsItem` may only be changed on the GUI thread. `QGraphicsScene` starts the view-update timer from the thread that changes an item, so `prepareGeometryChange()` or `setTransformOriginPoint()` on a worker prints `QBasicTimer::start: Timers cannot be started from another thread`; `noisyFailureMsgHandler` turns that line into a modal warning box, and the next Apply of the same dialog blocks behind it. `VTextGraphicsItem::SetSize`, `Update` and `ApplyPieceLabelData` all change geometry, which is why the background piece label update is split: `PreparePieceLabelData` builds a `VTextManager` copy without touching the item and runs in `QtConcurrent::run` inside `VToolSeamAllowance::UpdateDetailLabel`, `ApplyPieceLabelData` runs in that watcher's `finished` handler with the text carried in `m_preparedPieceLabel`. `QGraphicsItem::update(rect)` alone does not print the warning, and an item with no scene prints nothing at all, so a widget test for this needs a `QGraphicsScene` plus a shown `QGraphicsView` (`TST_VPiece::TimerWarningIsDetected` is the detector, `WorkerLabelUpdateStartsNoTimer` the invariant).

Prove a seam-allowance or piece-outline change with a headless export, then assert a number:

```
valentina <file>.val --basename X --destination <dir> --format 0 --exportOnlyDetails
```

`--exportOnlyDetails` writes the Details-tab geometry before any layout pass, classic simple nesting included. In a `fill-rule="nonzero"` path, subpath 1 is the seam line and subpath 2 is the seam allowance. A screenshot hides a single bad vertex.

An export runs the GUI application, so a modal question blocks it forever with no output. `QT_QPA_PLATFORM=offscreen` is fine for `valentinaTest` and hangs all three applications at startup on Windows: `valentina --help` then never prints and never exits. Run an export with the native platform, and give the command a timeout; a pattern whose pieces carry `gradedSizes` makes the export start the graded-sizes helper per piece, and the children can hang (`Graded sizes: Size 34: the helper process wrote no geometry (exit code 143)` is the log line after the kill). A proof that has nothing to do with grading starts from a copy with `gradedSizes`/`gradedAnchor` removed, and the log line `Validation xml file ...vszc` printed last, with nothing after it, is where to look for a question that is waiting for a click.

A graduated curve is one curve whose offset width varies along its length. A parallel curve is one curve at one constant distance.

A pattern piece stays one detail on the sheet, whatever sizes it carries. `VLayoutPieceParts::gradedContours` (`src/libs/vlayout/vlayoutpiece.h`) holds every other chosen size as a `VLayoutGradedContour`: its own contour, allowance, passmarks, grainline and fold line, plus the `Qt::PenStyle` that tells it apart. `VGradedSizes::ApplyGradedContours` (`src/app/valentina/graded/vgradedsizesengine.cpp`) hangs those on the `VLayoutPiece` of the same piece id. One `VLayoutPiece` per size would print four pieces where the pattern has two, which is what the maintainer saw before this.

A graded size is stored in its own frame and moved in exactly one place. `VLayoutGradedContour` carries both anchor points, `ownAnchor` (the piece's own) and `sizeAnchor` (the same point of that size), and `VLayoutPiece::GradedContourPath` translates the contour, the allowance, the passmarks, the grainline and the fold line by `AnchorShift()` = `ownAnchor - sizeAnchor` before the piece's matrix is applied. The engine therefore writes the helper's points untouched: a producer that also shifted them would pin the size twice, and a consumer that shifted nothing would leave it where that size's measurements put it, which is what "the outlines are not lined up on the anchor" looks like. `TST_VLayoutDetail::GradedSizesArePinnedToTheAnchor` asserts the rendered path and the painted stroke reach the mapped anchor within 0.01 mm for a contour whose own anchor is 50 units away, and the anchor pair travels in the RLD stream (`VLayoutPieceData::classVersion` 9) so Puzzle computes the same move.

A stroke per size is possible because a size is an item, not a subpath. `VLayoutPiece::ContourPath` builds one `QPainterPath` whose seam line, allowance and notches all take one pen, and `VLayoutPiece::GetMainItem` sets that pen once, so a per-subpath dash inside one detail cannot be done in Qt: `QSvgGenerator`, `QPrinter` and `VDxfPaintDevice` all render items and write one style per path element. `VLayoutPiece::CreateGradedContoursItems` therefore adds one child `QGraphicsPathItem` per graded contour with its own pen, and every writer that renders the sheet picks a size's dash up for free. The AAMA and ASTM DXF writers (`VLayoutExporter::ExportToAAMADXF`) walk `VLayoutPiece` data instead of the scene, so they do not carry the extra contours; adding them means an accessor and write logic there.

The legend comes with the detail, not with the paper: `VLayoutGradedLegend` is a child of the same main item and lists the pattern's own size as a solid row plus one row per graded contour, so it travels through nesting and reaches the export without `VLayoutPaper` plumbing. The price is one legend per detail, which repeats the rows on a sheet with several graded pieces.

Every stroke of a layout detail is measured in layout units, not device pixels: a `QPen` whose `isCosmetic()` is true takes its width as device pixels, so it never scales with the sheet. The graded contours and the legend rows had a cosmetic pen with `WidthHairLine()` while `VLayoutPiece::GetMainItem` draws the piece with a layout-unit hair line. Measured in the real window at a fitted A0 preview, the extra size was a third of a pixel of antialiased gray next to a black line: drawn, exported and invisible. Set `setWidthF` and leave the pen non-cosmetic in anything that has to be seen. `TST_VLayoutDetail::TwoSizesArePainted` renders a paper into a `QImage` at 1:1 and again at 4x and counts dark runs, which is the only kind of proof that a stroke reached a pixel; counting scene items does not tell you whether anything was painted.

The chart is the only judge of its own rows, in the piece dialog and in the layout both: `VSizeChart::MissingRows(size)` walks `RowNames()` and `VGradedSizes::CheckSizes()` is the one function both call sites use. A pattern container holds far more measurement variables than a small chart declares (its measurement file, the app's own table), and asking the chart about those refused every draw with "Size '1' has no value for: ..." for rows the chart never heard of. A row the chart does not declare keeps whatever the pattern holds for it and is not an error.

A dynamic property on a widget must not reuse a name the class already declares. `VGradedPieceDialog` stored each size box's column with `box->setProperty("size", size)`, but `QWidget::size` is a `QSize`, so `setProperty` dropped the write and `property("size").toString()` came back empty; the dialog then asked the chart about size `""` and refused every draw with `Size '' has no value for: tw`. It is `gradedSize` now, guarded by `TST_VGradedPieceDialog` in `src/test/ValentinaTest`. Before adding a dynamic property, grep the class for a `Q_PROPERTY` of that name; the tests reach the dialog through a relative include, and `ValentinaTest.qbs` carries it in the "Graded piece dialog" group.

Grading is read from the document, never from the file on disk: `VGradedSizes::Evaluate` takes the pattern's XML (`doc->toByteArray()`) and writes it as the temporary work copy, so a pattern with unsaved changes is graded as the person sees it. An earlier version asked for a saved file on both call sites, and because `VAbstractPattern::SetPieceGradedSizes` marks the document modified itself, that gate refused the layout return of a stack the person had just drawn: the detail view showed the sizes and `MainWindow::ApplyGradedLayout` silently kept only the pattern's own size. Anything that runs the helper must pass the in-memory document; a check on `IsModified()` before grading is the bug, not the safeguard.

Grading is reached from the piece's own context menu, never from the window. `VToolSeamAllowance::contextMenuEvent` emits `GradingRequested(pieceId)`, and `MainWindow::ActionDetails` connects it to `MainWindow::GradePiece` with `Qt::UniqueConnection` for the pieces that are on screen, because `VToolsLib` cannot call into `src/app` directly. The stack that `GradePiece` draws is a `VGradedSizesOverlay` parented to the piece's `QGraphicsItem`, and it is the piece's extra lines, not a layer: `Qt::NoButton` and no `ItemIsSelectable`/`ItemIsMovable` flag, so an event reaching it is the bug the maintainer reported when a drag moved the graded lines and left the piece behind. Dragging the piece or any of its graded lines moves the whole drawing. The overlay never draws the pattern's own size, because the piece draws that itself.

The stack draws the marks the helper wrote for each size: `passmarks[].lines` as given, `grainline` with its arrows, `foldline` when its `line` is not null. Do not recompute a notch from the current size's tool: a size without a `passmarks` entry draws none. `VLayoutPiece::CreateFromParts` carries the same marks into the layout detail, but `VLayoutPiece::SetPassmarks` keeps them only when `IsSeamAllowance()` is true, so a graded size with its allowance switched off exports as an outline with no notches while the detail view still shows them. That gate is the layout's rule for every piece, the pattern's own size included, not something grading introduced. A piece whose own `seamAllowance` is off gets no allowance outline even when the switch is on, because the helper's `FullSeamAllowancePath` has nothing to give.

Puzzle paints a placed piece itself, so a change to how a detail is drawn needs a second paint path. `VPGraphicsPiece::PaintPiece` (`src/app/puzzle/scene/vpgraphicspiece.cpp`) builds the seam line, the allowance, the notches, the labels and the other sizes of the piece, and `boundingRect` has to union every path it builds or the repaint clips the one it forgot. The manual layout never goes through `VLayoutPaper`: `MainWindow::on_actionCreateManualLayout` writes the details to an RLD and starts Puzzle on it, and Puzzle imports them in `VPMainWindow::AddLayoutPieces`. Puzzle's app code is not linkable from `ValentinaTest` (it pulls `vpsheet` and `vplayout`), so the drawing lives in `VLayoutPiece` as `GradedContourPen` and `PaintGradedContours`, and the scene item and Puzzle's graphics item both call it. `puzzle.exe` has no CLI export: `-r` imports an RLD into the GUI and nothing more, so a headless proof of a manual layout stops at the detail export, and its log is `%LOCALAPPDATA%/Valentina/Puzzle/Logs/puzzle-<pid>.log`.

Puzzle moves a piece's own lines before it places the piece. `VPPiece::CleanPosition` (`src/app/puzzle/layout/vppiece.cpp`) rewrites the contour, the allowance, the internal paths, the passmarks, the place labels, the grainline, the label rects and the mirror lines so they start at the piece's own corner, and only then does `SetPosition` put the piece on the sheet, through the piece matrix. Anything else stored with the piece has to take that same move. The graded sizes did not: they stayed in pattern coordinates, so a placed piece drew its extra sizes 192.78 mm above itself, the whole height of the test piece, while the exported sheet - which never cleans a piece - was right. `VLayoutPiece::TranslateGradedContours` moves a size's two anchors and every line it carries by one matrix, and `CleanPosition` calls it. A consumer that rewrites piece data instead of the matrix needs that call too, and `TST_VLayoutDetail::GradedSizesRideWithAPlacedPiece` is the test that fails when it is missing.

The size chart editor shows a formula row's numbers, but stores none of them. `DialogSizeChart::RefreshComputedCells` (`src/app/tape/dialogs/dialogsizechart.cpp`) is the only place a size cell is filled: a row with a formula gets the value `VSizeChart::Evaluate` computes for that column, in italic with the formula as its tooltip and without `Qt::ItemIsEditable`, and a size that cannot be evaluated - a cycle, a name the chart does not hold - gets `?` and the error as its tooltip. `FillTable` used to fill each size cell from `HasValue`/`Value` alone, so every formula row drew an empty column although the chart computed fine. Repaint the computed cells rather than the whole table: `FillTable` rebuilds the table and takes the keyboard away from the cell being typed in, so it is for a row or a size added, removed or renamed only, and `m_refreshing` guards the refresh against its own `itemChanged`. `TST_VSizeChart` covers it through the dialog.

A size chart is two attributes on `<measurements>` and a chart is a complete set of measurements, so recording one drops the measurement file the pattern used before. `VAbstractPattern::RecordSizeChart` (`src/libs/ifc/xml/vabstractpattern.cpp`) is the one place that is done: it clears `MPath`, stores `sizeChartPath` and `sizeChartColumn`, and lifts the document's `<version>` to `PatternMaxVerStr` when the document still carries an older one, because a format that predates the chart attributes does not declare them and a file is read back against the schema of the version it stamps. Two failures came from doing it by halves: `MainWindow::LoadSizeChart` set the chart and left `MPath`, so the window title kept naming the old `.vit` and the saved file held both sources, and the save then wrote nothing at all because `on_actionSave_triggered` asks `ContinueFormatRewrite` first and returns false, without a message, when the person answers no. The version the window tracks (`m_curFileFormatVersion`) is the version on disk and is behind even after `VPatternConverter` has converted the document in memory, so `LoadSizeChart` brings it up itself and says in the status bar which format the file will be saved in. `MainWindow::GetMeasurementFileName` names the chart and its column when there is no `.vit`, so the title answers "did the chart take?". `TST_VAbstractPattern` holds the old-format cases, including the pattern the report came from when the machine has it.

A chart row cannot name a custom measurement: `VSizeChart::IsValidRowName` accepts `^[A-Za-z_][A-Za-z0-9_]*$`, while a measurement the person invented is written `@hw` in a pattern's formulas. Applying a column therefore left `hw` in the container next to formulas that read `@hw`, `VAbstractTool::CheckFormula` raised "Unexpected token "@hh"" for the tool, and the drawing kept the geometry it was saved with while the window title already named the chart. That is what "the chart is recorded but the drawing does not move" looks like. `VAbstractPattern::SizeChartVariableNames` (`src/libs/ifc/xml/vabstractpattern.cpp`) reads the rows the chart declares against `ListMeasurements()` and returns the container name each row has to fill, `hw` → `@hw` when the pattern uses the custom name; `VSizeChart::ApplyColumn` takes that map as its last argument and `MainWindow::ApplySizeChart` is the one caller that builds it, so both the file-load path and the Measurements menu go through it. The parser accepts the `@` only for a name that exists in the container, so a row that lands under the wrong name fails the parse rather than reading zero. `TST_VAbstractPattern::TheChartFeedsTheCustomMeasurementsThePatternNames` measures the pattern's own A3 formula against the chart column and expects 430 mm where the `.vit` gave 470 mm.

A size column's header is its key, not a label: the column is `<size name="32"/>` and each of its numbers is a `<v size="32">` under `<m>`, so a rename has to rewrite both. `VSizeChart::RenameSize` (`src/libs/vformat/vsizechart.cpp`) changes the attribute on the `<size>` element and on every `<v>` that carries the old name, which leaves the column at its position with its values and with whatever its formula rows compute; `RemoveSize` plus `AddSize` would move it to the end. The editor offers the rename on a double-click on the header and on F2 over a selected size column (`DialogSizeChart::RenameSizeColumn`). A pattern that stored `sizeChartColumn="32"` keeps that text, and after the rename `ApplyColumn` refuses with "The chart has no size column '32'.": a rename is a change to the chart alone. `VInternalVariable::GetValue()` has a const overload that returns `qreal` and a non-const one that returns `qreal *`, so a test holds the variable as `const VInternalVariable *` before comparing a number.

A chart from the same folder is the same problem one step worse: its rows and columns are edited between runs.
`TST_VSizeChart::MaintainersChartShowsTheFormulaResult`,
`TST_VAbstractPattern::TheChartFeedsTheCustomMeasurementsThePatternNames` and
`TST_VAbstractPattern::TheMaintainersOldPatternTakesTheChart` therefore skip, rather than fail, when that chart no
longer holds the `32` column they read. The columns were renamed to A to G and all three went red in one run with no
code change behind it. Keep the fixture half of such a test in the test and let only the real-file half skip.

A test that reads a pattern out of the maintainer's Documents folder reads a working file, not a fixture. The person saves it in the current format as soon as a fix works, so `TST_VAbstractPattern::TheMaintainersOldPatternTakesTheChart` broke with no code change behind it: the file had become 1.2.6 and the test still asked for 0.9.6. It now takes the copy the editor leaves beside it (`rok testversie(v0.9.6).val.bak`) and skips when neither is old. Assert on what the test converts, never on what the person happens to have saved.

## Operations, names, and undo

Move, rotate, and flip connect `NeedFullParsing` with `Qt::QueuedConnection` so the reparse does not delete the tool while Apply is still on the stack. The queued full parse clears the scene and recreates the tool from XML. The options dialog stays open, parented to the main window, and its connections to the old tool are dead. A second Apply does nothing.

Apply stays enabled only when the source object set is unchanged, so Apply takes the lite-parse path and the dialog survives. Adding or removing a source object is committed with OK, which closes the dialog before the full parse. Compare record ids, the same key `SyncDestination` uses. Recreating the preview on the orphaned dialog leaks it, and Apply is already dead.

Default names for curves have to be uniqueness-checked with the type-head prefix (`Spl_` and the other heads from `GetTypeHead()`). `data->IsUnique()` on the bare `base__suffix` string returns true, because the registered name carries the prefix. `FillDefSourceNames()` and `GetDefSourceName()` in `src/libs/vtools/tools/toolsdef.cpp` go through `GetSourceItemName()`, which `IsValidSourceName()` already did. Any new default-name generator does the same. `VContainer::AddGObject` accepts a duplicate name. The dialogs enforce uniqueness.

The duplicate-name warning fires only when the object being registered is `Draw::Calculation`. A modeling object is a copy of a calculation object and keeps its name on purpose. Formulas never resolve a name to a modeling object. Several modeling tools never call `setIdObject()`, so a walk back through `idObject` will not find the legitimate copies. If the warning fires again, check the `Draw::Calculation` gate.

A new per-node flag on `VPieceNode` needs a term in the node loop of both `SavePieceOptions::mergeWith` (`src/libs/vtools/undocommands/savepieceoptions.cpp`) and `SavePiecePathOptions::mergeWith` (`savepiecepathoptions.cpp`). `mergeWith` folds consecutive edits of the same piece into one undo step, and it refuses to merge when a flag differs. Leave the new flag out and its toggle is swallowed by the previous command. The file still compiles.

On a type that is both a `VAbstractTool` and a `QGraphicsItem`, call `QGraphicsItem::setData`. `VDataTool::setData(const VContainer *)` hides `QGraphicsItem::setData(int, const QVariant &)`. Child items that are not a `VDataTool` can call `setData` unqualified.

`VApplication::notify`, `MApplication::notify`, and `VPApplication::notify` terminate fatal exceptions through `TerminateOnFatalException()`, which calls `::exit`. Inside a `QCoreApplication` subclass, an unqualified `exit()` resolves to `QCoreApplication::exit()`, which flags the event loop to quit and returns. Execution continues on data already known to be bad, and the crash shows up later in teardown. A critical line that says the program will be terminated, followed by more log lines, means the process did not exit. Grep for an unqualified `exit(` in any `QCoreApplication` subclass before chasing the later crash.

`VAbstractPattern::ChangeNamePP()` renames the piece element and then rewrites every history record whose `nameDraw` is the old name. `getLocalHistory()` otherwise returns nothing for the renamed piece.

## Tape, themes, and translations

An image-title edit in Tape refreshes the Images tab through `ShowImageData()`. `ShowMData()` refreshes the Measurements tab. The diagram widget is shared, so the wrong call snaps the preview to whatever row is selected on Measurements. Open a known-measurements file with `tape --known file.vkm`. `tape file.vkm` tries to open it as `.vit` or `.vst` and reports an unknown format.

On Linux, `VTheme::IsInDarkTheme()` compares WindowText and Window lightness. When that heuristic already says dark, `InitThemeMode()` skips Valentina's own stylesheet and leaves `QPalette::PlaceholderText` unset. Read-only fields then draw near-black placeholder text. `SetPlaceholderTextPalette` runs at the end of `InitThemeMode()` on Linux so that branch is covered. A contrast bug that shows up only on Linux is this heuristic before it is a stylesheet bug.

`tx push -l` and `tx pull -l` take the local file suffix (`hr_HR`, `es_ES`), which is the right-hand side of `lang_map` in `.tx/config`. They do not take the Transifex remote code (`es`, `cs`, `nl`). `tx pull` replaces the `.ts` file with Transifex's copy, and that copy has no `type="vanished"` entries, so every vanished message for that language disappears. A small translation batch can show tens of thousands of diff lines from those blocks. Compare vanished counts against `HEAD` before treating the pull as corrupt. Active translations are still in the file.

## Clicking from a screenshot

A window capture is in device pixels. A viewer often displays that image scaled down. Multiply click coordinates by capture width divided by displayed width before sending them to the window. Check the capture size against the real window geometry when the two might already match.

<!-- pi-space:begin -->
## This space is valentina

C:/Users/Wytske/valentina is the only project this space is about. One project per space, and this is it.

- Every request that arrives in this space is about C:/Users/Wytske/valentina and nothing else. A request that
  is really about another project is not answered here: say which space owns it and give the exact
  command to run there — `cd <that project> && bin/delegate spawn <slug> --cwd <that project> "<task>"`.
  Never do another project's work in this space, not even the small bit.
- One worker at a time. Start it with `delegate spawn <slug> --cwd C:/Users/Wytske/valentina "<task>"`, then poll
  it with `delegate wait <slug> --forever` until the report file exists. If the worker dies before
  it reports, restart it with the same spec — three times, then write the report naming what you
  saw. A second worker in this space is what `delegate spawn` refuses, on purpose.
- A worker arrives as a tab in this space, and its work is about C:/Users/Wytske/valentina: the tab is opened
  `--focus false`, so nobody is moved off what they were reading. A finished worker's tab is
  closed and never reopened, and this space's Boss tab is never closed by anything but the person.
- A new worker only after the previous pull request is merged. `delegate spawn` enforces it and
  names the PR; when it does, the next action is asking the person to merge, not spawning again.
- The boss never edits files in C:/Users/Wytske/valentina. Reading is fine; a change is a worker's job, and its
  report is where the change is described.
- Learning here writes **C:/Users/Wytske/valentina's `AGENTS.md`** — on a `learn/<slug>` branch, from a sandboxed
  learner that cannot touch anything else in the project — and the person merges it. A rule that
  arrived without them reading it is a rule they will not follow.
<!-- pi-space:end -->
