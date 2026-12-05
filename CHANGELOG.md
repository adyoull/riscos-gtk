# Changelog

## Unreleased (next !GTKLibs)
- **Message_Quit no longer calls Wimp_CloseDown before exit()**
  (gdkriscos-server.c; also a second copy handing its file to the first,
  gdkiconbar-riscos.c). The program's atexit functions (Mesa's, the
  program's own) ran in a task already closed down; the PRMs put
  Wimp_CloseDown just before OS_Exit. Now the task is closed down by the
  Wimp when it exits, as it already was when main returns.

## !GTKLibs 3.24.52-35 (2026-11-26)
Scrolling 77 → 98 steps a second on a Pi 4 (tests/rol/scrollbench.c, a
900x640 text view, 300 steps; two or three runs of each):

| | steps a second |
|---|---|
| -34 (both off) | 75.7, 77.7 |
| straight to the screen only | 90.4, 92.1 |
| no clear only | 85.1, 84.7 |
| -35 (both) | 97.0, 97.5, 99.0 |

- **Windows swapped straight into screen memory** (gdkriscos-server.c:
  direct_window, blit_swapped). On a 32 bpp TBGR screen (the usual RISC OS
  desktop), an update no longer copies cairo's pixels into the window's
  sprite (red and blue swapped) for OS_SpriteOp to plot: each Wimp
  rectangle is swapped from cairo's surface onto the screen, one pass
  instead of two. Not for windows with a program's pixel area; the sprite
  is brought up to date if it's ever plotted. RISCOS_GTK_DIRECT_PLOT=0: as
  before. The Log says which.
- **No clear before a paint GTK covers** (patches/gtk+3.0 gdkwindow.c;
  gdkwindow-riscos.c, gtkriscostheme.c). GDK filled each paint's area with
  the window's background and GtkWindow then painted its own over all of
  it. A GtkWindow that isn't app-paintable, with an opaque background and
  no title bar widget of its own, is marked when mapped or restyled, and
  GDK leaves the clear out for it. RISCOS_GTK_PAINT_CLEAR=1: always clear.
- Tests: the fake counts ScreenStart reads (fake_screen_starts); tests that
  waited for a plot accept a screen write too. Suite 659 ok (frontend-fake 4
  is flaky, with or without the change).
- Checked: all eight RC19 programs on RISC OS 5.31 on Linux; RC18's L3afpad
  and ClawsMail still run on !GTKLibs -34.

## 3.24.52-riscos1.0-rc19 (2026-11-26)
- **Toolchain: riscos-crossdev 1.14** (`.riscos-deps`), with UnixLib 5.0.3.11
  (crossdev's build has word-aligned `.data`, as riscos-unixlib 5.0.3.12).
  `build/env.sh` requires it; riscos-unixlib's own 5.0.3.12 library is let
  through for test copies. 5.0.3.11 and rc10 as released, and 1.11's 5.0.3.7,
  are refused: their `.data` in five start-up objects is byte-aligned.
- **The whole of UnixLib in every program** (riscos-crossdev 1.12 and
  later, for mixed programs): a newer !GTKLibs can use any UnixLib function
  without the programs being relinked. About 750 KB more per program; the
  WimpSlots follow. Geany links only the UnixLib it uses
  (`-no-whole-unixlib`): its ctags has its own regex functions, which
  clash with UnixLib's regerror and regfree.
- **Every link is checked for word-aligned data** (`tools/check-data-align.py`,
  from riscos-crossdev) in build-app.sh, build-tests.sh and
  build-gtklibs.sh; a failure stops the build. No released program or
  library was misaligned.
- **Everything rebuilt:** !GTKLibs 3.24.52-34 (the GTK changes -19 to -33),
  L3afpad 0.8.18.1.11-riscos38, ClawsMail 4.4.0-riscos29, Geany 2.1-riscos17,
  mtPaint 3.50.14-riscos19, Gnumeric 1.12.62-riscos26, AbiWord
  3.0.8-riscos11, GTKThemeTest and GTKGLTest 3.24.52-riscos1.0-rc19.
- Docs: RELEASE-NOTES (RC19), RC-TEST-PLAN section 19, BUILDING (crossdev
  1.14), the ClawsMail and L3afpad !Help files (toolchain line).

## Gnumeric 1.12.62-riscos25, AbiWord 3.0.8-riscos10 (2026-11-26)
- **Choices... on the icon bar menu works with every window closed.** Both
  programs stay on the icon bar when their last window is closed, and their
  Preferences need a document window, so Choices... did nothing then. Now it
  opens a new empty document (as Select on the icon does) and the
  Preferences with it.
- Tests: gnumeric-fake and abiword-fake choose Choices... from the icon bar
  menu and check the Preferences appear.

## !GTKLibs 3.24.52-33 (2026-11-25)
Where the time goes, measured on a Pi 4 with UnixLib's sampling profile
(tools/profile/roprof.py) and tests/rol/scrollbench.c (a 900x640 text
view: start-up, and 300 scroll steps):
- **Start-up 3.7 s → 0.4 s** (from the second start on):
  - The desktop's fonts go to fontconfig as one folder with fontconfig's own
    cache (`<Choices$Write>.GTK.FontCacheFC`), instead of one by one: fontconfig
    opened every face and worked out what it covers at every start (1.4 s for
    117 faces). The cache is thrown away when the faces change; faces of
    fonts no longer installed are removed. RISCOS_GTK_FONT_FOLDER=0: as before.
  - The Wimp theme's pictures and icon theme are made in memory and kept in
    `<Choices$Write>.GTK.Theme`, in a folder named by their checksum, instead of
    being written to a new temporary folder at every start and deleted at
    exit (about 1.2 s of every start, and 0.3 s of every quit). Another
    desktop's sprites or colours give a new folder; the old one goes.
    RISCOS_GTK_THEME_CACHE=0: as before.
- **Scrolling 70 → 80 steps a second:** GTK draws straight into a window's
  backing sprite. GDK's own buffer for each paint (a new surface, cleared,
  then copied in) was a second off-screen copy, as the backing sprite only
  reaches the screen after the paint. RISCOS_GTK_PAINT_BUFFER=1: as before.
- Tests: riscosfonts-fake (the folder, removed faces, the old way),
  windowless-fake theme1/theme2 (the theme kept and used again).

## !GTKLibs 3.24.52-32 (2026-11-25)
- **NEON in zlib** (patches/zlib-1.3.1-riscos.diff), used when the CPU
  has it (VFPSupport_Features), with zlib's C kept for the others;
  RISCOS_GTK_NO_NEON=1 turns it off, as for GDK:
  - Adler-32 16 bytes a step (PNGs, zlib streams): 3.5 times faster
    measured on a Pi 4;
  - inflate copies matches of 16 bytes or more 16 at a time (PNGs, and
    the zip files that .xlsx, .ods and .docx are): 6 to 15 percent faster
    inflating on the Pi 4, depending on the data.
- **Printing:** the page strips' red/blue swap uses NEON as GDK's other
  swaps do.
- Tests: simdtest also compares zlib with NEON on and off (and checks
  the inflated data); tests/rol/zlibbench.c times it on a machine.

## !GTKLibs 3.24.52-31 (2026-11-25)
- **A poll word** (`gdk_riscos_set_poll_word`, GDK_RISCOS_POLL_WORD): a
  word in the RMA given to every Wimp poll (mask bit 22, bit 23 for high
  priority). When another task sets it, the poll returns PollWord_NonZero,
  the program's function is called (it clears the word), and the main
  loop's wait ends at once.
- After a Wimp event, the main loop's poll looks at GLib's fds again
  before returning, so sockets that became ready are dispatched in the
  same pass.
- Tests: pollword-fake (9 checks); tests/rol/pollworddemo.c on ROL.

## !GTKLibs 3.24.52-30 (2026-11-25)
- **A new pixel-area buffer with only its changed part redrawn**
  (`gdk_riscos_window_set_pixel_area_damaged`, GDK_RISCOS_PIXEL_AREA_DAMAGED):
  for a swap chain whose buffers are each kept whole, a new buffer in the
  same area and size takes the place of the old one and only `changed` is
  redrawn (and given to a present function), instead of the whole area.
  pixelarea-fake: 11 checks.

## !GTKLibs 3.24.52-29 (2026-11-24)
- **A program can show its pixel area itself** (with the GPU: V3DRender's
  PRESENT). `gdk_riscos_window_set_pixel_area_present (window, func,
  data)`: in each redraw and update loop GDK gathers the rectangles where
  it would have copied the pixel area (GdkRiscosPresentRect: screen pixels
  from the top left, and the place in the buffer) and calls func once
  after the loop's last Wimp_GetRectangle, before the task polls. FALSE
  from func: GDK forgets it, forces a redraw of the area and copies it
  itself. `GDK_RISCOS_PIXEL_AREA_PRESENT` is defined with it.
  pixelarea-fake: 10 checks (the rectangles cover the area, inside the
  buffer; nothing copied by GDK; FALSE forces a redraw and GDK takes over).

## !GTKLibs 3.24.52-28 (2026-11-23)
- **A program's video overlay in a GTK window.** A program showing video
  with the VideoOverlay module makes and places the overlay itself, but
  the window's owner has to call VideoOverlay_RedrawWindow (SWI &59CCA,
  PRMs) for every redraw rectangle, and that's GDK.
  `gdk_riscos_window_set_overlay (window, overlay)`: GDK calls it for each
  rectangle of the top-level's redraw and update loops, after drawing it
  (so the overlay's fill isn't drawn over). `gdk_riscos_window_to_work_area`
  gives a window point in the top-level's work area coordinates (OS units,
  y up) for VideoOverlay_SetPosition. pixelarea-fake checks both (8 checks).

## !GTKLibs 3.24.52-27 (2026-11-22)
- **A part of a window can be shown from the program's own pixels**
  (gdk_riscos_window_set_pixel_area, gdk_riscos_window_pixel_area_changed,
  gdk_riscos_screen_is_trgb), for a web browser's page drawn by another
  task into shared memory. GDK writes them straight into screen memory in
  the Wimp's redraw and update loops (clipped to the area and the Wimp's
  rectangle; red and blue swapped when the orders differ), not through its
  backing sprite, and doesn't plot its own drawing there: no copy into
  GTK's surface and no copy into the sprite. An OS_SpriteOp can't plot
  pixels where they are (an image not right after the sprite header means
  a palette: "Mask or Palette operations not supported" at 32 bpp), so on
  a screen that isn't 32 bpp they go through a sprite of GDK's. New tests
  pixelarea-fake (screen's order and the other one; the fake has VDU 24);
  ROL demo tests/rol/pixeldemo.c: a gradient with padded rows in both
  orders, the same on screen, and a changed square.

## !GTKLibs 3.24.52-26 (2026-11-22)
- **Lighter start-up for every GTK task** (measured in a web browser that
  runs several GTK tasks, some with no windows):
  - **Tasks without windows:** `gdk_riscos_set_windowless()` before
    gtk_init, or `RISCOS_GTK_NO_WINDOWS=1`: no icon bar icon, and none of
    the Wimp theme's start-up (CSS, PNGs, icons from the Wimp's sprites).
    The Log says "theme: none (a task without windows)". Fonts are still
    added (`RISCOS_GTK_RISCOS_FONTS=0` for a task drawing no text).
    New test windowless-fake.
  - **Fonts checked once a session:** checking every face's files (a
    Font_FindFont and a directory read each) was done by every task. The
    first task to check them all sets `GTK$FontCacheKey` (a checksum of
    the converter, Font$Path, the cache folder and the list of fonts);
    later tasks with the same key take the cache's Index as it is. ROL:
    the second program's fonts took 0.1 s ("checked earlier this
    session"). riscosfonts-fake checks it.
  - **The theme's PNGs aren't compressed:** they are temporary files
    read once; deflate was most of their cost.

## !GTKLibs 3.24.52-25 and Gnumeric 1.12.62-riscos24 (2026-11-22)
- **A format menu in a Save box opened from a menu works** (GTKLibs). A
  Save box opened by a click (Menu > File > Save As) is a transient
  dialogue box, opened as a Wimp menu; a pop-up menu in it (Gnumeric's
  File type) opened a new menu tree, so the Wimp closed the box, and the
  program's dialogue was left waiting. Choosing Save As again then ran a
  second dialogue inside the first and could crash (EMT trap in
  gtkmenu-riscos.c handle). Now GDK reopens such a box as a static
  dialogue box when a menu opens (gdk_riscos_display_open_menu), and a
  Select choice from a Wimp menu tidies the menu up before activating the
  item, as GTK deactivates a menu before activating it, so a choice that
  runs a dialogue leaves no stale menu state behind it. edittest checks
  the pop-up with the box open (the fake Wimp now closes a dialogue box
  opened as a menu when a new menu tree opens).
- **Gnumeric's .xls files have no black cells in Fireworkz** (riscos24,
  ms-excel-write.c). An unfilled cell's XF carried the style's pattern
  colour (black, palette 8) with pattern none; Excel writes the automatic
  colours (64, 65) there, and a reader that takes the pattern colour
  without the pattern showed every cell black. Unfilled cells now get the
  automatic colours.

## mtPaint 3.50.14-riscos18 (2026-11-20)
- **Browse... opens the directory browser.** It made a GtkFileChooserNative,
  which riscos-gtk shows as another Save or Open box unless
  RISCOS_GTK_CHOOSER is "filer"; mtPaint now sets that around the show
  (fpick.c), so Browse... gives the Filer-style browser. A name chosen
  there comes back to mtPaint's window and is saved as typed.
- riscos17's format check read the File Format menu's names after the
  window had been made, from file_selector's stack (seen after Browse...:
  "can't be saved as BMP" for a palette picture); it now uses the
  window's own format list and the format flags (canvas.c).
- Checked on ROL: Browse... → browser; Pic6/bmp through it → BMP; Pic7/jpg
  through it → the message; Pic8/gif typed → GIF.

## mtPaint 3.50.14-riscos17 (2026-11-20)
- **mtPaint saves in the format the name says, and says when it can't.**
  The File Format menu alone chose the format: a name typed as Pic/jpg was
  quietly saved as Pic/png (mtPaint swaps a known extension for the
  chosen format's). Now, on RISC OS (canvas.c), an extension typed in the
  name chooses the format when the File Format menu lists it, and when it
  doesn't (JPEG for a picture with a palette, GIF for an RGB one) mtPaint
  says so and points at Image > Convert To RGB / Convert To Indexed
  instead of saving something else. Choosing a format changes the name's
  extension, so the icon and the file type follow.
- **A new picture's Save window has a name**: Untitled/png in the last
  folder, instead of the folder's own name (which, saved as it was, went
  into <Choices$Write>). A full name starting with a system variable
  (<Choices$Write>.x) is taken as absolute, not made relative to the
  current directory (fpick.c).
- Checked on ROL: Pic2/gif (GIF), Pic3/bmp (BMP), Pic1/jpg on a palette
  picture gives the message; a new picture's name is
  <Choices$Write>.mtPaint.Untitled/png with a PNG icon.

## Gnumeric 1.12.62-riscos23 (2026-11-20)
- **Gnumeric saves in the format the name's extension says.** With
  Gnumeric's own format still chosen, a name such as Book1/xlsx (another
  format's extension) asked whether to keep the name, and Yes saved
  Gnumeric XML under it, typed by the extension. Now (RISC OS, gui-file.c)
  the saver is taken from the extension (go_file_saver_for_file_name) when
  one of Save As's formats has it, and the File type menu follows. Choosing
  a format from the menu changes the name's extension even before the
  chooser has a folder. Checked on ROL: Book1/xlsx, Book2/xls and
  Book3/ods each give that format, read by LibreOffice. CSV and other
  single-sheet formats are under File > Export, as on other platforms;
  Gnumeric has no Lotus 1-2-3 writer.
- Needs !GTKLibs 3.24.52-24 for the File type menu in the Save box.

## !GTKLibs 3.24.52-24 and AbiWord 3.0.8-riscos9 (2026-11-20)
- **A program's file format menu is in the Save box** (GTKLibs). A
  GtkFileChooserDialog's extra widget (gtk_file_chooser_set_extra_widget:
  AbiWord's "Save file as type", Gnumeric's "File type") wasn't shown in
  the RISC OS Save box or the directory browser, so the program saved in
  its default format whatever the name: AbiWord wrote its own .abw XML
  under a /doc, /docx, /rtf or /odt name, which MimeMap typed by the
  extension, and Word, EasiWriter and LibreOffice couldn't read it. The
  box now shows the widget under the name (moved in while the box is open,
  back to the dialogue after), also when the program adds it after showing
  the dialogue (AbiWord does); choosing a format changes the name's
  extension, as GTK's own dialogue does. edittest checks it.
- **AbiWord saves in the format the name's extension says** (riscos9;
  patches/abiword-3.0.8-riscos.diff, xap_UnixDlg_FileOpenSaveAs.cpp). With
  AbiWord's own format still chosen, a name such as Report/docx (another
  format's extension) now saves in that format, as auto-detect does,
  instead of asking. Checked on ROL: names ending /rtf, /docx and /odt, and
  Microsoft Word chosen from the menu, each give a file LibreOffice opens.
  (AbiWord's "Microsoft Word (.doc)" is RTF in a .doc file, as on every
  platform: AbiWord has no Word 97 writer. Word opens it; for EasiWriter
  save as Rich Text.)
- Gnumeric gets its File type menu from the new !GTKLibs; it isn't rebuilt.

## !GTKLibs 3.24.52-23 (2026-11-18)
- **A web link dragged to the Filer or the Pinboard is saved as a URI
  file.** GDK took text/uri-list first and, with no file: address in it,
  dropped the drag (the rc11 GDK saved the address as "TextFile"). It now
  asks for _NETSCAPE_URL first ("address\ntitle", as WebKit offers for a
  link) and, for one address that isn't file:, saves an AcornURI URI file
  (&F91, "URI\t100", the title as its last line, as NetSurf and Iris do)
  named from the title, when the drop's task is the Filer or the Pinboard
  (Wimp_SendMessage 19, TaskManager_TaskNameFromHandle); dropped anywhere
  else, the address as text. file: addresses are files, as before.
- **Ctrl-U deletes the whole line in a writable field** (GtkEntry), as the
  Style Guide asks; the hello test checks it.
- Only !GTKLibs changes.

## !GTKLibs 3.24.52-22 (2026-11-18)
- **Function keys with Shift and Ctrl, and Print Scrn, reach the program.**
  GDK mapped only F1-F11 unmodified, the arrows, Tab and Copy; every other
  code in the Wimp's function-key block (Print &180, Shift-Fn &19x, Ctrl-Fn
  &1Ax, Ctrl-Shift-Fn &1Bx, F10/F11/Insert with modifiers &1DA-&1FD) was
  handed back to the Wimp, so a program's <Ctrl>F2 or Print accelerator
  never fired (a browser's, following the Style Guide). keyval_for now
  decodes the whole block by the PRMs' table (+&10 Shift, +&20 Ctrl);
  F12 in every form stays the Wimp's, as the Style Guide reserves it. The
  hello test sends Ctrl-F2, Shift-F3, Print, Ctrl-Shift-F5 and Shift-F12.
  Only !GTKLibs changes.

## Unreleased (next RC): AbiWord 3.0.8-riscos8, Gnumeric 1.12.62-riscos22
- **AbiWord opens Word files from RISC OS word processors.** EasiWriter
  (and others) write Word 6 as a plain file, without the OLE container
  Word itself uses (it starts DC A5 65 00). AbiWord didn't recognise it and
  read it as text (junk). Now recognised (patches/abiword-3.0.8-riscos.diff,
  ie_imp_MsWord_97.cpp), and wv reads it as a single-stream file
  (patches/wv-1.2.9-riscos.diff, new): wv's single-stream path was never
  reached (a non-OLE file was "bad OLE"), didn't know Word 6's 0xa5dc, and
  freed the file twice when it was. Checked on ROL with an EasiWriter 9.12
  file: its text, Normal style, Times.
- **Gnumeric reads .xls files over 4 KB correctly.** Excel records were
  used straight from libgsf's read buffer, which the reader's look at the
  next record (for CONTINUE) overwrote: without mmap (RISC OS), a big
  file's FONT, FORMAT, LABEL and FORMULA records were read as the next
  record's header. A Fireworkz .xls opened with every font 2.45 pt (0x31,
  the FONT opcode, /20) and columns a quarter wide. Each record is now
  copied (patches/gnumeric-1.12.62-riscos.diff, ms-biff.c). Small files
  (under 4 KB, read whole) and Linux (mmap) weren't affected.

## !GTKLibs 3.24.52-21 (2026-11-11)
- **Floating point straight after a Wimp poll, in Thumb programs.** The
  Wimp gives a task back its VFP context lazily: the first VFP
  instruction after the poll traps into VFPSupport, which then restarts
  it at lr - 4. That is right for ARM code but 2 bytes early for Thumb
  code, so a Thumb-2 program's first floating point after the poll could
  repeat the instruction before it or stop with an Illegal Instruction
  (seen natively in a browser; riscos-unixlib's VFPPollT test shows it on
  a Pi 4 with RISC OS 5.31, the ARM build being clean). GDK, which is ARM
  code, now activates the context itself straight after each
  Wimp_PollIdle and Wimp_StartTask: VFPSupport_ChangeContext if the
  active context isn't the one active before the call, then one VFP
  instruction in ARM state, so the lazy activation happens there
  (gdk/riscos/gdkvfp-riscos.h). riscos-gtk's own programs are ARM and
  weren't affected; this covers Thumb programs using GTK. Only !GTKLibs
  changes.

## !GTKLibs 3.24.52-20 (2026-11-11)
- **No 128 MB limit on the Shared Libraries area.** RISC OS clamps dynamic
  areas to 128 MB by default, and SOManager's "Shared Libraries" area gets
  its maximum when it is first made. Iris alone needs 127.4 MB there
  (53 libraries), so with ClawsMail's 20 MB loaded first Iris couldn't
  load (Iris's own UnclampDA comes too late once the area exists).
  !GTKLibs' !Boot now runs `DAClamp`, a small Utility doing
  `OS_DynamicArea 8,0,-1,0` (as Iris's UnclampDA does for that clamp), so
  the area is made without the 128 MB limit whichever program runs first.
  Checked on a Pi: ClawsMail, then Iris.
- Only !GTKLibs changes.

## !GTKLibs 3.24.52-19 (2026-11-10, in the RC18 release)
- **!GTKLibs puts the loader and SOManager into !SharedLibs itself.**
  The ld-riscos/so/2 loader, SOManager 3.04 and the loader's licence
  (COPYRIGHT-ld, which RC18's zip lacked) are now inside !GTKLibs, in
  `SharedLibs`, and each time !GTKLibs is booted it copies them into the
  user's !SharedLibs (the one booted, else Boot:Resources'): the loader
  only where it's missing, SOManager only where it's missing or the one
  there is older (Copy's N option, by date: the files carry SOManager
  3.04's own date, 27 May 2021, so a newer SOManager is kept). So the zip
  is just `Resources.!GTKLibs`, and reinstalling or upgrading PackMan's
  SharedLibs (which puts back its own SOManager) is put right at the next
  boot. A PackMan package can't add files to another package's
  !SharedLibs, which is why. Checked on ROL 5.31: a !SharedLibs without
  so/2 and with an older SOManager gets both and L3afpad starts; one with
  a newer SOManager keeps it.
- Only !GTKLibs changes: the programs are as in RC18 (SOManager is
  loaded when the first ELF program runs, after !GTKLibs has booted).

## 3.24.52-riscos1.0-rc18 (2026-11-10)
- **The programs share one GTK: !GTKLibs.** Every program is now linked
  *mixed* with riscos-crossdev 1.11 (UnixLib 5.0.3.7): UnixLib, libstdc++
  and each program's own libraries (GOffice, wv, libetpan...) are linked
  in, and GTK 3.24.52 with riscos-gtk's backend and the 24 libraries
  under it (GLib, cairo, pango, harfbuzz, FreeType, fontconfig, pixman,
  libpng, libjpeg...) are 26 shared libraries in `!GTKLibs`, loaded by
  !SharedLibs (SOManager and ld-riscos/so/2). Programs running together
  share one copy (on a Pi with Geany and L3afpad open, SOManager's
  "Shared Libraries" area was 20 MB, as with Geany alone).
  - The programs themselves (stripped), against RC17's static ones:
    L3afpad 0.75 MB (17.2), GTKThemeTest 0.7 (17.2), mtPaint 1.5 (18.0),
    Geany 6.7 (22.6), GTKGLTest 9.3 (25.6), ClawsMail 9.6 (25.1),
    Gnumeric 11.1 (27), AbiWord 18.8 (32.8); `!GTKLibs` is 20.5 MB.
    Each WimpSlot starts at the program's size + 4 MB and grows as before.
  - `!GTKLibs` 3.24.52-18 (GTK's version, then the build number) goes in
    `!Boot.Resources`, as !SharedLibs does: PackMan installs it, or copy
    `Resources.!GTKLibs` from `GTKLibs-3.24.52-18.zip`. It has its own
    icon (`tools/mkgtklibsicon.py`).
  - The programs need a !SharedLibs with **ld-riscos/so/2** (GCCSDK 8 and
    later) in `!Boot.Resources`. PackMan's SharedLibs 4.0 has only so/1,
    so the GTKLibs zip also has `Resources.!SharedLibs` with the so/2
    loader and SOManager 3.04 (GCCSDK's, `riscos/sharedlibs-so2`), to add
    to the existing one. Each program's !Run boots !SharedLibs and
    !GTKLibs if they aren't yet and says which is missing.
  - Building: `RISCOS_GTK_MIXED=1` (build-deps.sh: position-independent
    libraries; `build/build-gtklibs.sh`: the shared libraries and
    !GTKLibs; `build/mixed-cc` and build-app.sh: the programs, in
    `out/mixed`); `make release` builds this. GLib's `g_riscos_spawn_hooks`
    (riscos-gtk's patch, set by GDK) is exported now (GLib builds with
    hidden visibility). build-abiword.sh's .la loop copes with a sysroot
    without .la files.
  - The devkit has the shared libraries too (`sysroot/riscos-gtk/so`) and
    `mixedrun.py`; docs/API.md, "Linking against !GTKLibs". Static
    linking with it works as before.
  - riscos-crossdev 1.11 (UnixLib 5.0.3.7, riscos-mesa devkit 20.3.5-18)
    is needed to build riscos-gtk now.
- Versions: Gnumeric 1.12.62-riscos21, AbiWord 3.0.8-riscos7, ClawsMail
  4.4.0-riscos28, L3afpad 0.8.18.1.11-riscos37, Geany 2.1-riscos16,
  mtPaint 3.50.14-riscos16, GTKThemeTest and GTKGLTest
  3.24.52-riscos1.0-rc18.
- **NEON for drawing and pictures** (from the Web Browser project's
  findings). pixman, libjpeg-turbo and libpng were built without their
  NEON and ARMv6 SIMD code, so every cairo fill, blend, scale and copy,
  every JPEG and every PNG row filter ran in C. Now they're built in and
  chosen at run time, so a machine without NEON still runs:
  - **pixman** (ARMv6 SIMD and NEON): `patches/pixman-0.42.2-riscos.diff`
    adds RISC OS to its CPU detection: VFPSupport_Features 0, NEON if
    MVFR1 shows Advanced SIMD loads, stores and integer operations (as
    UnixLib reads it). `PIXMAN_DISABLE="arm-neon arm-simd"` turns it off.
  - **libjpeg-turbo** (NEON): the same check in its dispatcher. Its NEON
    Huffman encoder wrote whole words to the JPEG at any byte, which
    faults on RISC OS (alignment checking); it writes a byte at a time
    there now. `JSIMD_FORCENONE=1` turns it off.
  - **libpng** (NEON row filters, checked at run time:
    `contrib/arm-neon/riscos.c`). Its routines for 3-byte pixels load
    32 bits at 3-byte steps, which faults on RISC OS; those stay in C.
  - **The red/blue swap** on a TBGR screen (the usual desktop): GDK
    copies cairo's image into the window's sprite 8 pixels at a time with
    NEON (vld4.8/vst4.8, byte loads) instead of a pixel at a time. The
    Log's `backing sprites` line says "with NEON". `RISCOS_GTK_NO_NEON=1`
    turns it off.
  - `tests/gtk/simdtest.c`: drawing, JPEG and PNG results are the same
    with the SIMD code on and off (in the suite under QEMU's Cortex-A8,
    which checks alignment as RISC OS does, and on RISC OS 5.31). The
    speed-up still needs measuring on a Pi.
- **A native front end beside GTK's windows** (asked for by the Web
  Browser project, for a Style Guide front end around WebKit's view).
  A program can own Wimp windows, menus and messages of its own in the
  same task as GTK's windows:
  - `gdk_riscos_set_wimp_filter()`: every Wimp event but null events goes
    to the program first, from the Wimp poll; it returns TRUE for the
    ones it handled (its windows' redraws, opens, closes, clicks, keys;
    its messages). Menu_Selection goes to it only when the open menu
    isn't riscos-gtk's.
  - `gdk_riscos_add_messages()`: Wimp_AddMessages, or after the task
    starts if called before `gtk_init()`.
  - `gdk_riscos_window_get_wimp_handle()`.
  - `gdk_riscos_window_set_parent()`: an undecorated GtkWindow nested in
    a Wimp window of the program's (RISC OS 5 nested windows: the
    extended Wimp_OpenWindow, R2 "TASK", R3 parent, R4 nesting flags).
    Every later open keeps it nested; parent 0 unnests it.
  - `gdk_riscos_window_parent_moved()`: the Wimp moves a child with its
    parent without an Open_Window_Request, so after reopening the parent
    the program says so and GTK learns where the child went. riscos-gtk
    also reads it before a click, pointer movement or wheel event over
    the child.
  - Tested: `tests/gtk/frontend-fake.c` (the fake Wimp: nesting, the
    filter, messages); `tests/gtk/frontend.c` on RISC OS 5.31 (a GTK
    window nested under a Wimp-drawn toolbar follows its parent's move
    and resize). The devkit's docs/API.md describes them.

## 3.24.52-riscos1.0-rc17 (2026-11-09)
- **The hourglass stayed on until the program ended (RC16).** GDK
  meant to clear the start-up hourglass with Hourglass_Smash, but called
  SWI &406C3, which is Hourglass_Start (Smash is &406C2), so once the
  program was ready the hourglass came back after its usual delay and
  stayed. Now it calls &406C2, and the pointer is back to normal as
  soon as the program is ready (checked with OS_Byte 106 on RISC OS
  5.31). The fake Wimp in the tests answers &406C2 too.
- **Ready is when the first window is drawn, too.** The hourglass goes
  at the first of: the main loop waits, a window of the program's is
  drawn, or 3 s after the main loop first ran (a program kept busy by
  its own timers would otherwise keep it till it ended).
- Every program is rebuilt: L3afpad 0.8.18.1.11-riscos36, ClawsMail
  4.4.0-riscos27, Geany 2.1-riscos15, mtPaint 3.50.14-riscos15, Gnumeric
  1.12.62-riscos20, AbiWord 3.0.8-riscos6, GTKThemeTest and GTKGLTest
  3.24.52-riscos1.0-rc17.

## 3.24.52-riscos1.0-rc16 (2026-11-09)
- **File types the programs open are named, given icons and open on a
  double-click.** A saved .xlsx was typed &A7F (MimeMap's ExcelX), but the
  desktop has no name or icon for it, so the Filer showed "?" and "&A7F"
  and it looked untyped (a user's report); a double-click
  didn't open Gnumeric either. Now a program's `app/FileTypes` lists the
  types it opens, and `build/build-app.sh` puts into its !Boot and !Run,
  for each, its name (`File$Type_xxx`, MimeMap's), its icon and its
  double-click action (`Alias$@RunType_xxx`), each only where nothing on
  the desktop has set it already. Icons are drawn for the types the
  desktop's themes have none for (`tools/mkfiletypesprites.py`, in
  `!App.Types`; loaded only when the type has no name yet).
  - Gnumeric 1.12.62-riscos19: ExcelX (icon), ODS (icon), Excel, CSV, TSV
    (icon), Lotus 1-2-3; it now also takes all of them from a double-click
    while it's running (it took CSV only).
  - AbiWord 3.0.8-riscos5: MSWordX (icon), ODT (icon), MSWord, RTF; also
    taken while running (it took MSWord only).
  - mtPaint 3.50.14-riscos14: PNG, JPEG, GIF and BMP (the desktop names
    them and has their icons): a double-click runs mtPaint when no other
    program is set for the type.
  - !Boot runs when the Filer first sees the application; PackMan's
    install (LookAt) runs it at every start-up. The !Help files say so.
- **Starting feels quicker: the hourglass at once, and the icon on the
  icon bar first.** A program used to show nothing for a few seconds
  after a double-click (Gnumeric about 4 s on RISC OS 5.31), then its
  icon and window together.
  - The hourglass: each !Run turns it on (`X HOn`) just before the
    program loads, and the program turns it on too when it starts its
    Wimp task (`gdkriscos-server.c`); GDK clears it (Hourglass_Smash)
    when GTK's main loop first goes idle, or when the program ends while
    starting (a second copy handing its file over). A process that links
    GDK but never starts a Wimp task (a web engine's helper) leaves the
    hourglass alone.
  - The icon: put up just after Wimp_Initialise, and the Wimp polled once
    (redraws only; everything else masked, as GDK can't take events yet)
    so it's drawn. The desktop's fonts and fontconfig are now set up
    after that, not before the task starts. Clicks and files for the icon
    before GTK takes it over are kept and delivered then. On RISC OS 5.31
    the icon is up 0.1-0.3 s after the program starts.
  - The Log says it: `riscos-gtk: started: the icon bar icon after 0.1 s,
    ready after 4.4 s`.
  - The devkit's template !Run has `X HOn` too.
  - Every program changes: L3afpad 0.8.18.1.11-riscos35, ClawsMail
    4.4.0-riscos26, Geany 2.1-riscos14 (Gnumeric riscos19, AbiWord
    riscos5 and mtPaint riscos14, as above).
- **The window border (tool) sprites can't stop a program starting.**
  The web browser port saw a data abort at start-up on RISC OS on Linux
  under load, in the scan of Wimp_ReadSysInfo 9's block for "uicon": a
  page within the block's claimed size wasn't there, although OS_Memory
  24 had passed the whole range (`gdkwimptheme-riscos.c`).
  - The ways of finding a tool sprite are tried in the order plain area,
    +16's table of pointers (what a RISC OS 5 Pi has), table after the
    header, and the scan of the whole block last, so on a Pi the scan
    doesn't run.
  - The scan checks each page (OS_Memory 24) as it reaches it.
  - Every read of that memory is guarded: a fault (SIGEMT, UnixLib's
    signal for a data abort; or SIGSEGV/SIGBUS) is caught, the program
    carries on without the window border sprites, and its own handlers
    are put back.
  - Every Log has a `riscos-gtk: tool sprites:` line: the block's address,
    its first word, and how the sprites were found.
  - New test: toolfault-fake (the fake's OS_Memory 24 can be made to
    pass memory that isn't there).
- **Closing a program's last window leaves it on the icon bar,** as RISC OS
  programs do. Gnumeric, AbiWord, Geany, GTKThemeTest and GTKGLTest quit
  instead (only a GtkApplication was held).
  - GTK (gtkmain.c, in the patch): a `gtk_main_quit` made while a
    window's close (GDK_DELETE: the close icon) is handled, at that main
    loop's level, is ignored when the program has its icon on the icon bar
    (`_gtk_riscos_iconbar_keep_running`, gtkiconbar-riscos.c). The Log
    says "the last window closed: the program stays on the icon bar".
    Quit on the icon bar, the program's own Quit and a desktop shutdown
    are unchanged. `RISCOS_GTK_QUIT_ON_CLOSE=1` quits on close.
  - Gnumeric: Select on the icon (or a file opened) with no workbook
    window makes a new workbook. AbiWord's Select already made a new
    document.
  - Geany: its close icon hides its window, with its documents (Geany's own
    close quits after taking itself apart); Select shows it again.
  - GTKThemeTest and GTKGLTest hide their window on close; Select shows it.
  - Tests: closelast-fake (stays; a later quit ends it; and with
    RISCOS_GTK_QUIT_ON_CLOSE=1, quits). The other tests set
    RISCOS_GTK_QUIT_ON_CLOSE=1, as the fake Wimp closes their window to
    end them.

## 3.24.52-riscos1.0-rc15 (2026-11-03)
- **Toolchain: riscos-crossdev 1.9** (`.riscos-deps`; was 1.8.2), with
  **UnixLib 5.0.3.5** (was 5.0.3.3) and riscos-mesa's devkit 20.3.5-17.
  Every program is relinked with it. For riscos-gtk this brings:
  - `rename()` of a file whose RISC OS type isn't the one MimeMap gives
    its extension (a Text `folderlist.xml`, say). It said "No such file or
    directory", so ClawsMail couldn't save its folder list there, and
    GLib's `g_file_set_contents` and other saves through a temporary file
    could fail the same way;
  - strnlen and the other POSIX 2008 string functions declared without
    `_GNU_SOURCE`;
  - `file:///` names, POSIX group and password lookups, repeating
    sub-second timers, pthread scheduling attributes.
  - `build/env.sh` knows 5.0.3.5 by its sha256 (crossdev 1.9's, or
    riscos-unixlib's own release asset) and stops a RISC OS build without
    it.
- **GTK 3.24.52** (from 3.24.41): eleven bug-fix releases. The RISC OS
  patch applies unchanged (`patches/gtk+3.0-3.24.52-riscos.diff`, with new
  offsets). GTK 3.24.52 asks each backend whether a GL context is still
  current (`is_gl_context_current`, with no default), so the RISC OS
  backend now answers from EGL's current context
  (`gdk/riscos/gdkglcontext-riscos.c`); without it GtkGLArea would crash.
- **Gnumeric 1.12.62 with GOffice 0.10.62** (from 1.12.57 and 0.10.57):
  bug and crash fixes, and new functions (XLOOKUP, XMATCH, TEXTBEFORE,
  TEXTAFTER, TEXTSPLIT and more). Their sources come from the release tags
  on GitHub (see docs/BUILDING.md). Patch changes:
  - five file-format plug-ins (Applix, Lotus 1-2-3, Quattro Pro, SYLK)
    now use strnlen, which UnixLib 5.0.3.3's string.h declared only under
    _GNU_SOURCE; UnixLib 5.0.3.5 declares it by default (see Toolchain);
  - Applix's boot.c still calls applix_write, whose source upstream
    removed: the unused save function is left out, as it stopped the
    static link.
  - build-gnumeric.sh now stops if a built-in plug-in has some of its
    objects missing (make -k had let a half-built plug-in reach the link).
  - GOffice's combo boxes ungrab through the current event's device,
    which is NULL when there's no current event (a delete event): they
    use the display's seat then (`patches/goffice-0.10.62-riscos.diff`).
  - gnumeric-fake closes Gnumeric's own window: since 0.10.62 a combo
    box's pop-up can be the newest window, which the fake Wimp closed by
    default, and that pop-up ignores delete (the test looped).
- **Files open as they're named on RISC OS.** UnixLib swaps a name's
  suffix by default: "hello.c" means c.hello, so a file called hello/c
  (which UnixLib itself calls hello.c) couldn't be opened, in Geany or any
  other program. GTK now sets `__riscosify_control` to
  `__RISCOSIFY_NO_SUFFIX | __RISCOSIFY_NO_REVERSE_SUFFIX` for every program
  (gdk/riscos/gdkdisplay-riscos.c), as riscos-unixlib recommended:
  hello/c is hello.c and c.hello is c/hello, and both open as
  themselves. Geany's own filedefs/filetypes.c and templates/files/main.c
  now load too.
  - Geany (`patches/geany-2.1-riscos.diff`): a file in a folder named
    after a suffix (c, h, s, ...) gets its type from the folder, so
    c.hello is C; and the build commands' %d, %f and %e give it as
    hello.c in the folder above, which the compiler (with UnixLib's
    default) finds as c.hello.
- **Security fixes in the libraries.** The libraries are built from their
  original tarballs, which don't have the fixes Ubuntu applies to its own
  packages of the same versions. `patches/security/` now carries them
  (154 of Ubuntu's patches, made by `tools/mksecuritypatch.sh`), applied
  before the RISC OS patches (`security_patches` in build/env.sh): zlib
  (2), GLib (49), libpng (23), FreeType (6), Expat (27), gdk-pixbuf (6),
  libxml2 (32), libxslt (5), libgsf (1), libcroco (2) and libetpan (1).
  See patches/security/README.md for what was left out and why.
  libxml2's fixes add fields to its structures, so everything using it is
  rebuilt.
- build-svg.sh removes libxml2's .la file after installing it, as the
  other libraries' are: on a clean build it led libtool to crossdev's
  libm.la, and ClawsMail's link failed.
- ClawsMail: `--subscribe URI` works.
  - Upstream 4.4.0 took the URI but then read it again as an option
    ("Unknown option") and exited (patch, main.c).
  - The main window opens after subscribing, with the new feed's or
    calendar's folder selected (as --select does, once the window is laid
    out), so its items or its week are shown (it otherwise starts on the
    icon bar, as before).
  - vCalendar's week view scrolls to about 8 o'clock once the view has
    its size (patch, day-view.c): on RISC OS the 100 ms upstream waits
    could come before the layout, and the view stayed at midnight.
  - A webcal:// calendar goes to vCalendar, not RSS: the libcurl stand-in
    (apps/claws/curl) no longer takes webcal:// URLs itself, as libcurl
    doesn't; vCalendar turns them into http:// as it always did. Before,
    RSS's subscribe, which is offered a URI first, took the calendar as an
    "Untitled feed".
- check-host.sh and BUILDING.md list flex (AbiWord's itex2MML needs it).
- **Every program rebuilt:** L3afpad 0.8.18.1.11-riscos34, ClawsMail
  4.4.0-riscos25, Geany 2.1-riscos13, mtPaint 3.50.14-riscos13, Gnumeric
  1.12.62-riscos18, AbiWord 3.0.8-riscos4 (GOffice 0.10.62),
  GTKThemeTest and GTKGLTest 3.24.52-riscos1.0-rc15.
- tools/mkgnumerichelp.py copies folders in the manual's figures (1.12.62
  has figures/icons).
- Tested (clean build, with the security fixes): the Linux suite, 576 ok (Geany and mtPaint fakes not built);
  every program on RISC OS 5.31-6 in the ROL test bed.

## 3.24.41-riscos1.0-rc14 (2026-10-29)
- **Every program rebuilt:** L3afpad 0.8.18.1.11-riscos33, ClawsMail
  4.4.0-riscos24, Geany 2.1-riscos12, mtPaint 3.50.14-riscos12, Gnumeric
  1.12.57-riscos17, AbiWord 3.0.8-riscos3, GTKThemeTest and GTKGLTest
  3.24.41-riscos1.0-rc14. The emoji package is unchanged. (AbiWord
  riscos2 and ClawsMail riscos23 were test builds only.)
- **SVG pictures in every GTK program that wants them.** librsvg 2.40.20
  (the last version written in C) with libcroco and libxml2 replaces the
  stand-in that loaded nothing (`build/build-svg.sh`). Its GdkPixbuf
  loader is built in: gdk-pixbuf refers to it weakly
  (`patches/gdk-pixbuf-2.42.10-riscos.diff`), so a program linked with
  `pkg-config --static riscos-gtk-svg` opens SVG files through
  gdk_pixbuf_new_from_file, GtkImage and icon themes, and programs
  without it are unchanged. Gnumeric (pictures and charts' images),
  AbiWord (pictures) and ClawsMail (SVG attachments and HTML mail's
  pictures) use it. Tests `svgtest` and `svgtest-nosvg`.
- **Files dragged out of a program.** A widget that offers a file
  (text/uri-list with a file:// URI: ClawsMail's attachments, a file
  list) dropped on a Filer window or another program saves that file
  there, with its own leaf name and file type (from the file, or from its
  extension through MimeMap). Before, only text could be dragged out.
  GTKThemeTest's Dialogues page has a file to drag. Test `edittest-fake`.
- **Opening files and addresses.** `gtk_show_uri_on_window()` and
  `gtk_show_uri()` work on RISC OS: a file:// URI is opened as a
  double-click in the Filer would (Filer_Run), an untyped file first
  given its type from MimeMap; anything else goes to URI_Dispatch. New
  `gdk_riscos_open_file()` (a file, with its MIME type if known) and
  `gdk_riscos_show_uri()`. Gnumeric's Help > web links, and anything else
  that uses GTK's call, now work. Test `spawn-fake`.
- **ClawsMail:** spell checking (enchant and hunspell, as AbiWord; the
  British English dictionary in the application, others in
  `<Choices$Write>.GTK.Dictionaries`); attachments open in the program
  the desktop has for them (typed from their MIME type) and can be
  dragged to a Filer window; Help > Manual opens the manual, in the
  application; SVG attachments are shown. Test `claws-fake`.
- **ClawsMail's RSS, Sieve and vCalendar plug-ins.** Linked into the
  program as GLib static modules and loaded through Claws Mail's own
  plug-in code, so Configuration > Plugins lists them and can unload
  them (they are loaded once at the first start, then as that list
  says). RSS feeds are folders of messages; Tools > Manage Sieve Filters
  edits the filters on a ManageSieve server (STARTTLS through AcornSSL);
  vCalendar reads meeting invitations in mail, keeps a calendar (day,
  week and month views) and subscribes to webcal calendars. Their
  libcurl is a subset written for the port (`apps/claws/curl`) on a
  shared HTTP and HTTPS client (`apps/claws/net/riscos-http.c`: sockets,
  AcornSSL, redirects, Basic authentication, PUT), which HTML mail's
  pictures now use too. libical 3.0.17 for vCalendar, with its own time
  zones in the application. Test `claws-fake` (a feed, a webcal
  calendar, the libcurl subset and a ManageSieve server). Found on RISC
  OS on Linux: the Sieve plug-in read its account settings with sscanf's
  `%ms` (glibc's), which UnixLib hasn't got, and the heap was overwritten
  (Manage Sieve Filters crashed); vCalendar's week view put events under
  the wrong days (its day columns were narrower than the day buttons).
  Both fixed in the Claws Mail patch.
- **ClawsMail's attachment warner and address keeper**, built in as the
  plug-ins above. The warner asks before sending a message that mentions
  an attachment ("attach", or the words in its Choices) and has none; the
  address keeper adds the addresses mailed to "Personal addresses" (on
  RISC OS it starts with that book chosen, rather than none). Each
  built-in plug-in is loaded once, the first time a version offers it, so
  people who had riscos24's first test builds get these two as well.
  Alert boxes wrap long messages at 70 characters (they were as wide as
  the screen). Test `claws-fake`.
- **AbiWord: equations.** The mathview plugin, built in, with GtkMathView
  0.8.0 (its core and libxml2 front end): Insert > Equation from LaTeX
  (itex2MML) or from a MathML file; equations in .abw and OpenDocument
  files are shown, drawn with TeX's Computer Modern fonts (BaKoMa's
  TrueType ones, in the application). Test
  `abiword-fake`.
- **Gnumeric:** Help > Contents and the dialogues' Help buttons open its
  manual (its DocBook as HTML, in the application:
  `tools/mkgnumerichelp.py`). Needs xsltproc and docbook-xsl on the build
  machine (`build/check-host.sh`).
- **AbiWord:** charts (the goffice plugin, built in with GOffice's chart
  types: bar and column, pie, XY, radar, surface, distributions, trend
  lines), as Gnumeric has them; the thesaurus (Aiksaurus); WordPerfect
  and Microsoft Works files opened (librevenge, libwpd, libwps);
  OpenOffice 1 and Hancom files; View > Presentation; Tools > Dictionary,
  Google and Wikipedia; SVG pictures. Test `abiword-fake`.
- **enchant:** a UTF-8 dictionary isn't converted through iconv. When
  g_iconv_open failed (no Iconv module) its (GIConv) -1 was taken as a
  converter and every word was reported misspelt.
- **The devkit** keeps libxml2, libcroco and librsvg, so any program
  ported with it can show SVG (`pkg-config --static riscos-gtk-svg`).
- **The desktop's fonts come from Font$Path**, as before; the
  documents said "!Fonts". Fonts a font manager (Fontastic, say) adds
  are found too.

## 3.24.41-riscos1.0-rc13 (2026-10-28)
- **AbiWord joins the release:** AbiWord 3.0.8-riscos1, the word
  processor, after its test builds ran on the Pi.
- **Every program rebuilt** with the drawing fix below: L3afpad
  0.8.18.1.11-riscos32, ClawsMail 4.4.0-riscos22, Geany 2.1-riscos11,
  mtPaint 3.50.14-riscos11, Gnumeric 1.12.57-riscos16, and the test
  programs 3.24.41-riscos1.0-rc13. TTF-Noto-Color-Emoji-2.051.0.1-1 is
  unchanged.
- **Drawing outside GTK's paint cycle reaches the screen.** A program
  drawing on a window when it likes (gdk_cairo_create outside a draw
  handler, as AbiWord's dialogue boxes draw their previews when a
  setting changes) drew into the window's copy, but nothing was copied to
  the screen until something else repainted that part: AbiWord's Format >
  Font preview didn't change when another font was chosen. GDK now marks
  what such a window covers as changed and copies and plots it once the
  program has drawn. Every program. Test `fontchooser-fake` (GTK's own
  font dialogue's preview too).

## 3.24.41-riscos1.0-rc12 (2026-10-27)
- **Every program rebuilt** with the font, menu and icon changes below:
  L3afpad 0.8.18.1.11-riscos31, ClawsMail 4.4.0-riscos21, Geany
  2.1-riscos10, mtPaint 3.50.14-riscos10, Gnumeric 1.12.57-riscos15, and
  the test programs 3.24.41-riscos1.0-rc12. TTF-Noto-Color-Emoji-2.051.0.1-1
  is unchanged. AbiWord stays a separate test build (3.0.8-riscos1-test5)
  until it has been on the Pi.
- **Fonts documents name are drawn in the right kind of font.** A
  document's Times New Roman, Arial, Courier New, Calibri, Georgia,
  Verdana... (and RISC OS's Trinity, Homerton, Corpus) became DejaVu Sans
  when the machine didn't have them, so a document's fonts all looked
  the same. GDK now adds aliases (as fontconfig's 30-metric-aliases and
  45-latin): metric-compatible stand-ins (Liberation, Carlito, Caladea)
  when installed, else serif, sans-serif or monospace. Test
  `fontconfig-fake`.
- **Left Alt + a letter opens that menu**, as Alt+F opens File in GTK's
  menu bar elsewhere: the window's menu bar title with that underlined
  letter gives its Wimp menu at the window's top left; F10 gives the
  whole menu there. GDK takes the key itself (OS_Byte 121 keyboard scan
  codes), not the character the keyboard made of it; a letter no title
  has still types that character. Right Alt (AltGr) types as before.
  Every program. Test `menuclick-fake`.
- **Spell checking for GTK programs:** enchant 2.3.3 and hunspell 1.7.2
  in the library stack (`build/build-spell.sh`,
  `patches/enchant-2.3.3-riscos.diff`: the hunspell provider linked in,
  no dlopen). Dictionaries in `<Choices$Write>.GTK.Dictionaries` serve
  every program; personal word lists in `<Choices$Write>.GTK.Enchant`;
  programs carry the British English dictionary (LibreOffice's, LGPL).
- **The desktop's own fonts in every GTK program.** Homerton, Trinity,
  Corpus, and any outline font in `!Fonts` (Sassoon, NewHall, Selwyn...)
  are in every font list and drawn as the desktop draws them. GDK lists
  the Font Manager's fonts, paints each character's outline into a
  buffer (Font_SwitchOutputToBuffer: Draw paths, no hints) and writes an
  OpenType (CFF) file per face (`gdk/riscos/gdkriscosfonts.c`,
  `gdkriscosotf.c`), kept in `<Choices$Write>.GTK.FontCache` and made
  again only when a font's files change; fontconfig adds them as
  application fonts. Contours are turned for the nonzero fill rule;
  Bold/Oblique/Italic/Light... become weights and slants, so bold and
  italic pick the right face. Fonts without outlines and WIMPSymbol are
  left out. Without FontConfig's fonts, Serif is now Trinity and
  Monospace Corpus. The Log says how many faces there are and how many
  were made (about a second for the 22 faces of a standard machine).
  `*Set RISCOS_GTK_RISCOS_FONTS 0` turns it off. No kerning yet. Test
  `riscosfonts-fake` (a stand-in Font Manager).
- **GTK's stock ids work as icon names.** Older programs ask the icon
  theme for "gtk-new", "gtk-bold"... (AbiWord's whole standard toolbar
  does); no theme has those names, so the buttons had no pictures. The
  icon theme now looks up a stock id's freedesktop.org name (document-new,
  format-text-bold...: GTK's own stock table) when the theme hasn't the
  stock id itself, and so gets the RISCOS theme's icons. Every program.
- **AbiWord test3: RISC OS icons.** An original RISC OS style application
  icon (a page of writing with a blue capital and a gold pen nib:
  `!Sprites`, `!Sprites11`, `tools/mkabiwordsprites.py`), also the
  windows' and the About box's icon ("abiword" in the RISCOS theme; the
  About box looked for it where AbiWord was built). AbiWord's own toolbar
  icons (columns, lists, tables, spacing, direction, headers and footers,
  revisions, semantic items...) drawn in the RISC OS style
  (`ICON_PACK=abiword`, `tools/riscosicons_apps.py`). Test
  `abiword-fake`: every toolbar button's icon is a RISCOS theme one.
- **AbiWord test2:** spell checking (British English); LANG en_GB with
  AbiWord's built-in English strings (a strings file needs iconv; with
  none of its strings the menus were empty, and the menu bar's build
  crashed: now each submenu without a label gets an unseen menu, and the
  Log names it). Test `abiword-fake`: fonts with UnixFC, spelling, a
  dictionary added to Choices.
- **AbiWord 3.0.8, a first test build** (`make abiword`,
  `build/build-abiword.sh`; not in a release yet): the word processor,
  with its file format plugins linked in (OpenDocument, Word .docx and
  .doc, RTF, HTML, DocBook, LaTeX, EPUB and others). Built from Debian's
  3.0.8 source with Debian's patches (`patches/abiword-3.0.8-debian`)
  and `patches/abiword-3.0.8-riscos.diff`: no X11; a crash when a window
  closed just after a resize (its zoom updater was left queued) fixed.
  Needs wv 1.2.9 (Word 97-2003 files) and Boost's headers, both built by
  the script, and autoconf-archive on the build machine. Spelling isn't
  in yet. The icon bar, Choices..., Word files double-clicked and files
  dropped on the icon are handled by `apps/abiword/riscos-abiword.cpp`.
- librsvg's stand-in also has `rsvg_handle_new`, `_write` and `_close`
  (AbiWord's SVG pictures; they still aren't shown).
- Tests: `abiword-fake` (keys typed into the document; .odt, .docx,
  .html, .abw saved and opened again; .rtf, .doc and .txt when the test
  machine has an ISO-8859-1 converter; the icon bar; File > Quit).
  `fake_riscos.h` can be included from C++.

## 3.24.41-riscos1.0-rc11 (2026-10-21)
- **Every program rebuilt** with the drawing change below: L3afpad
  0.8.18.1.11-riscos30, ClawsMail 4.4.0-riscos20, Geany 2.1-riscos9,
  mtPaint 3.50.14-riscos9, Gnumeric 1.12.57-riscos14, and the test
  programs 3.24.41-riscos1.0-rc11. TTF-Noto-Color-Emoji-2.051.0.1-1 is
  unchanged.
- **Only what changed is copied and plotted.** Each update of a window
  copied every pixel into its sprite (red and blue swapped, on the usual
  TBGR desktop) and had the Wimp plot the whole window, so one key typed
  cost a full-window copy and plot. GDK now keeps what GTK repainted
  since the last update (the paint regions, joined) and copies and
  plots only those rectangles (one Wimp_UpdateWindow each, or round them
  all when there are more than 8); the first showing, a resize and a new
  surface still do the whole window. A window's sprite left out of date
  while it was closed is copied whole before the Wimp next redraws it.
  The resize grip is plotted again only where GTK painted over it.
  Measured on the fake RISC OS (instruction counts, `tools/profile`):
  a character typed into a text view, 70.7 M -> 13.2 M; the copy itself
  3.5 M -> 0.3 M. Every program benefits: typing, the text cursor,
  highlights under the pointer, progress bars.
- **Faster start-up with a theme's translation tables.** Looking for a
  tool sprite's translation table (RISC OS 5 themes such as Raspberry)
  scanned up to a few hundred KB of the Wimp's memory with a full name
  compare at every word, once for each tool sprite. It now checks the
  first letter before the full compare, and keeps the answers for the
  same sprites (a sprite found is checked to be still there). Start-up
  of the profile window: 994 M -> 526 M instructions, with item 1.
- Tests: `damage-fake` (TBGR, TRGB and EX0 EY0): a key typed updates
  under a quarter of the window, and the screen then matches what GTK
  draws and a whole redraw, also after a change while the window was
  closed. `edittest-fake` waits longer than the double-click time before
  its drags (it depended on how fast the steps before it ran).
  `tools/profile/prof_gtk.c`: events go to the window that's open, the
  clicks are in window coordinates, the cursor doesn't blink, and the
  run says how many characters the text has (the keys now land).

## 3.24.41-riscos1.0-rc10 (2026-10-20)
- **Every program rebuilt** with the pop-over fix below: L3afpad
  0.8.18.1.11-riscos29, ClawsMail 4.4.0-riscos19, Geany 2.1-riscos8,
  mtPaint 3.50.14-riscos8, Gnumeric 1.12.57-riscos13, and the test
  programs 3.24.41-riscos1.0-rc10; with the optional
  TTF-Noto-Color-Emoji-2.051.0.1-1 package.
- **Colour emoji: an optional font package.** Without an emoji font on
  the machine, emoji came out as boxes with their code in, or as DejaVu's
  plain black glyphs (seen in ClawsMail on the Pi). The release now has
  `TTF-Noto-Color-Emoji-2.051.0.1-1.zip`, a PackMan package laid out as
  PackMan's own font packages (TTF-DejaVu-Core): Noto Color Emoji 2.051
  (SIL Open Font Licence 1.1) in `!UnixFont.truetype.noto-color-emoji`,
  depending on UnixFont and FontConfig, with triggers that run `fc-cache`.
  The programs find it through FontConfig (UnixFC), as other fontconfig
  programs on the machine do; GDK's rules (RC9) put it in the "emoji"
  family and scale it to the text's size. The programs don't carry the
  font (10 MB each). Without it, the Log's fonts line now ends by saying
  to install the package. `build/build-emoji.sh`, `make emoji`; the font
  is fetched by `fetch-sources.sh` from the noto-emoji repository's
  v2.051 tag. Test `fontconfig-fake`: the system's emoji font now always
  tried (the downloaded font, as the package installs it), and not there
  without UnixFC.
- **Pop-overs were never shown.** A GtkPopover (GtkEntry's and
  GtkTextView's emoji chooser, from Ctrl-. or "Insert Emoji" in a text
  field's menu, and GtkMenuButton pop-overs) stayed 1x1 and unseen: a
  popover is sized and placed when its window is laid out, and the
  resize queued on the popover itself didn't reach the window. GtkWindow
  now sizes and places a popover itself whenever its position or size
  is set (GTK patch, gtk/gtkwindow.c, `_gtk_window_set_popover_position`).
  Every program gets this with its next build.
- **ClawsMail 4.4.0-riscos19: Message > Insert emoji... (^.)** in the
  compose window opens GTK's emoji chooser at the caret of the field
  being typed in (the message, the Subject line or another header
  field), with the emoji grouped and a search field; the one clicked is
  typed in. Test `claws-fake`: the item is there, the chooser opens and
  is laid out (488x330, shown), the emoji picked goes into the field.

## 3.24.41-riscos1.0-rc9 (2026-10-20)
- **Every program rebuilt** with the emoji change below: L3afpad
  0.8.18.1.11-riscos28, ClawsMail 4.4.0-riscos18, Geany 2.1-riscos7,
  mtPaint 3.50.14-riscos7, Gnumeric 1.12.57-riscos12, and the test
  programs 3.24.41-riscos1.0-rc9.
- **Emoji were much bigger than the text around them.** Colour emoji
  fonts (Noto Color Emoji and the like, installed in UnixFont through
  PackMan's FontConfig) are bitmaps, 109 pixels high in Noto's case;
  fontconfig scales bitmap fonts to the size asked for with its
  `conf.d/10-scale-bitmap-fonts.conf`, which a UnixFC set-up that doesn't
  read conf.d lacks, so an emoji came out ten times the size of 12 pt
  text. GDK now adds those rules when the set-up's config files don't
  include them (never twice), and appends the colour emoji fonts and
  Symbola to the "emoji" family pango asks for, for a config without
  conf.d's 60-generic.conf. The Log's fonts line says which font emoji
  get, and when riscos-gtk's scaling rules were added. Test
  `fontconfig-fake`: an emoji from Noto Color Emoji next to 12 pt text,
  with the system's scaling rules and without (where the host has the
  font). `gdk/riscos/gdkfontconfig-riscos.c`.

## 3.24.41-riscos1.0-rc8 (2026-10-19)
- **Every program rebuilt** with the font changes below: L3afpad
  0.8.18.1.11-riscos27, ClawsMail 4.4.0-riscos17, Geany 2.1-riscos6,
  mtPaint 3.50.14-riscos6, Gnumeric 1.12.57-riscos11, and the test
  programs 3.24.41-riscos1.0-rc8.
- **With UnixFC, Serif and Monospace still looked like Sans.** On a Pi
  with PackMan's FontConfig the Log showed DejaVu Serif and Sans Mono
  installed, but "Serif DejaVu Sans, Monospace DejaVu Sans": the system's
  config had no rules saying which fonts serif and monospace are
  (fontconfig's conf.d, 60-latin.conf, didn't apply). GDK now adds its own
  after the system's: sans-serif, serif and monospace get DejaVu Sans /
  Serif / Sans Mono, then Liberation and FreeFont, right after the generic
  name, so they're found when installed; a system that has its own
  preferences still wins. The Log line also gives the number of config
  files fontconfig read (the first three named), to show whether conf.d
  loaded. Test `fontconfig-fake` bare: a UnixFC config without those
  rules. Gnumeric 1.12.57-riscos11 (test build).
- **Gnumeric: Insert > Chart had no chart types** ("cb_pending_plot_types_load:
  assertion 'doc != NULL ...' failed" in the Log, one per chart plugin). The
  package had each plugin's plugin.xml but not the files their services
  read: GOffice's chart types (`plot-types.xml`), trend lines
  (`reg-types.xml`) and smoothing (`types.xml`). `build-gnumeric.sh` now
  copies every file a plugin.xml names in `<file>`, and stops if one is
  missing. Test `gnumeric-fake`: the chart families (Line, Bar, Pie, XY,
  Surface...) and a trend line. Gnumeric 1.12.57-riscos10 (test build).
- **The Log says why UnixFC wasn't used:** "UnixFC$Dir isn't set:
  PackMan's FontConfig isn't installed, or hasn't been booted since it
  was" (or that RISCOS_GTK_FONTS is own).
- **Font choosers: Serif and Monospace looked the same as Sans.** In
  Gnumeric's Format Cells > Font, choosing Serif or Monospace changed the
  preview's size but not its face. Programs carry only DejaVu Sans; other
  fonts come from the system, through PackMan's FontConfig (UnixFC), and
  without it every family is drawn with DejaVu Sans. With UnixFC, Serif
  and Monospace are what its fonts.conf makes them (DejaVu Serif and Sans
  Mono when they're installed). `gdk/riscos/gdkfontconfig-riscos.c`:
  - **The Log says what fontconfig has:** the set-up (UnixFC's or the
    program's own), how many fonts and families (the first few named),
    the font folders, and what Sans, Serif and Monospace become, e.g.
    `riscos-gtk: fonts: the system's (UnixFC, ...): 41 fonts (3 the
    program's own) in 9 families (...); folders /UnixFont:truetype; Sans
    is DejaVu Sans, Serif DejaVu Serif, Monospace DejaVu Sans Mono`.
    If UnixFC$Dir is set but its fonts.conf can't be read, it says so.
  - **The program's own fonts are added one file at a time,** any its
    fonts.conf's folder didn't give: FileCore doesn't change a folder's
    date when files are added, so a font cache made by an older copy of
    the program would hide new ones.
  - Tests: `gnumeric-fake` picks Sans, Serif and Monospace in GOffice's
    font chooser with a stand-in UnixFC (fontconfig's own rules for sans,
    mono, sans-serif, serif and monospace) and checks the preview's face;
    `fontconfig-fake` checks what each name gives with and without UnixFC,
    and that the program's own fonts are added.
  - Gnumeric 1.12.57-riscos9 (test build); its !Help says to install
    PackMan's FontConfig and fonts for more than DejaVu Sans.

## 3.24.41-riscos1.0-rc7 (2026-10-18)
- **Gnumeric is part of the release:** `Gnumeric-1.12.57-riscos7.zip`, a
  direct download beside the other programs (`make-release.sh` builds it;
  `GNUMERIC_VERSION`). riscos7 is riscos6 with its !Help no longer calling
  it a test build. GTK, GLib and the icons changed since RC6, so every
  program was rebuilt: L3afpad 0.8.18.1.11-riscos26, ClawsMail
  4.4.0-riscos16, Geany 2.1-riscos5, mtPaint 3.50.14-riscos5, and the
  test programs 3.24.41-riscos1.0-rc7.
- **git in containers:** `build/env.sh` adds the repository and
  riscos-crossdev to git's `safe.directory` for the build's own git
  commands (through `GIT_CONFIG_COUNT`), so the devkit and the packages
  name their commit when the checkout belongs to another user (GitHub's
  container jobs stopped at `make sdk` with "dubious ownership", and
  `build-app.sh` wrote "unknown" as the commit).
- **File > Properties: Group showed rubbish (Gnumeric).** RISC OS has no
  /etc/group, and UnixLib's `getgrgid_r` (and `getpwuid_r`) then return
  -1 without setting the result pointer, which GLib read anyway. GLib now
  ignores the result when the call fails, so the group shows as its
  number, as on Unix for an unknown group; GOffice copes with a file that
  has no owner or group name (`patches/glib-2.80.0-riscos.diff`,
  `patches/goffice-0.10.57-riscos.diff`). Gnumeric 1.12.57-riscos6. UnixLib
  handoff: `getgrgid_r`/`getgrnam_r`/`getpwuid_r` should set `*result` to
  NULL on failure.
- **Builds on GitHub, with a pull request when riscos-crossdev releases.**
  `.riscos-deps` (`riscos-crossdev v1.8.2`) and the two workflows from
  riscos-crossdev's `ci/`: `make deps tests hello check sdk` in the
  riscos-crossdev image on every push, and a daily check that opens a
  pull request, built and tested, when there's a newer riscos-crossdev.
  The build now uses riscos-crossdev 1.8.2 (the same toolchain; devkit
  20.3.5-16). `build/check-host.sh` names any missing host package; GTK's
  host tools are no longer needed (the symbolic icons are drawn: 88 of
  them, including the emoji chooser's and the gestures). See
  docs/BUILDING.md. GOffice and Gnumeric download from Ubuntu's universe
  (their main URLs were wrong; the first GitHub run found it).
  libffi comes from its own release tarball, which has its configure
  script: Ubuntu's needed autoconf 2.71, and the image has 2.69. A failed
  library build now shows the end of its log.
- **RISC OS-style icons for every program.** The RISCOS icon theme now
  has riscos-gtk's own icons, drawn in the style of ClawsMail's, for all
  130 full-colour names it ships (folders, file types and discs too,
  for a desktop without those sprites) and 72 of the one-colour
  (symbolic) icons GTK's widgets use (arrows, the field clear button,
  window controls, the file chooser's places...; emoji and gesture
  pictures stay Adwaita's). Programs' own icons get the same treatment:
  Gnumeric's 100 (toolbars, borders, alignment, sheet objects) and
  Geany's 11 (symbol list, Build, Save all, Close all), drawn by
  `tools/riscosicons_apps.py` and put in their RISCOS theme by
  `build-app.sh` (`ICON_PACK`). This covers the names programs use for
  toolbars, menus and dialogue boxes
  (open, save, print, cut, copy, paste, undo, find, go, zoom, text
  formatting, media, warning and error...), at 16, 22, 24, 32 and 48
  pixels, in place of Adwaita's (`tools/mkriscosicons.py`). The drawing
  is shared with ClawsMail's icons (`tools/riscosdraw.py`, unchanged
  output for ClawsMail) and comes with the devkit for ports' own icons.
  Test `themetest-fake`.
- **The directory browser's Discs: the icon bar's on a real desktop.**
  On the Pi the list showed every filing system, as if there were no icon
  bar. The Filers are module tasks, so their icons' text is in the RMA,
  and it was read with Wimp_TransferBlock, which failed: every icon was
  skipped. A module task's text is now read directly (checked with
  OS_Memory 24); an application's still with Wimp_TransferBlock. If
  Wimp_WhichIcon can't list the icon bar, each icon handle is tried in
  turn. The Log gets one line saying what was read
  (`riscos-gtk: icon bar; SDFS Filer "RISCOSpi"; ...`). Test
  `browser-fake`: the Filers are module tasks, and the sidebar is clicked
  with the mouse (`gdk/riscos/gdkfiles-riscos.c`).
- **Names beyond ASCII in the Save and Open boxes and the browser.** A
  file name with a hard space or an accented letter (Latin-1) was put
  into GTK as it was: invalid UTF-8 (Pango warnings, wrong text). The
  boxes now convert RISC OS names to UTF-8 to show them and back to
  Latin-1 to use them, and the program's suggested name (UTF-8) to
  Latin-1 (`gtk/riscos/gtkfilechooser-riscos.c`; `browser-fake`).
- Gnumeric 1.12.57-riscos3 (test build) has both; riscos4 adds the icons, riscos5 its own icons and the symbolic ones.
- **Gnumeric 1.12.57-riscos2 (test build): File > Open works, and
  scrolling past a sheet's controls no longer stops it.** From the first
  Pi run (riscos1):
  - **Open and Save boxes took no clicks.** GOffice shows its file
    dialogue and then adds a grab to it; the dialogue is shown as a RISC
    OS box and stays hidden, so every event went to it. GTK now gives no
    grab to a dialogue shown as a box (`gtk/gtkmain.c`); the box has its
    own when it's modal. Affects any program that does the same.
  - **It stopped when the sheet scrolled** past a check box, button or
    list on it: GOffice draws them through an offscreen box that asks for
    a native child window, which the RISC OS GDK can't make (an
    assertion). GDK now keeps such windows drawn in their top-level
    (`gdk_window_ensure_native`, `gdk/gdkwindow.c`).
  - **A spreadsheet dropped on its window wasn't opened:** every file's
    type was `application/octet-stream`, as no program carried the MIME
    database. Every application now has `share/mime` (shared-mime-info
    2.4's names and magic, `build/mkmime.sh`), so GIO knows types from
    names, for all programs. Gnumeric also takes .xlsx, CSV and files of
    unknown type dropped on it.
  - **File names with characters beyond ASCII** (a hard space) showed as
    invalid text: GLib now takes RISC OS file names as Latin-1, not
    UTF-8 (`g_get_filename_charsets`; `G_FILENAME_ENCODING` overrides),
    and GOffice converts a file's name for display.
  - `g_module_open (NULL)` (the program itself, as GTK asks) gives a
    module with no symbols instead of NULL, so no criticals at start.
  - Test `gnumeric-fake`: 12 checks (scrolling with a check box, file
    types, the grab).
- **Gnumeric 1.12.57-riscos1 (new), a test build.** The spreadsheet, with
  GOffice 0.10.57 for its charts and libgsf 1.14.51, libxml2 2.9.14 and
  libxslt 1.1.39 for its files (`build/build-gnumeric.sh`, `make gnumeric`).
  - Its plugins (functions, file formats, chart types: 34 of Gnumeric's,
    GOffice's 9) are linked in and found through GLib's new static
    module registry, below.
  - Gnumeric's and GOffice's files come from `/<Gnumeric$Dir>` and
    `/<GOffice$Dir>` (`patches/gnumeric-1.12.57-riscos.diff`,
    `patches/goffice-0.10.57-riscos.diff`); settings in
    `<Choices$Write>.Gnumeric`; the icon bar, Choices, CSV files (&DFE).
  - SVG pictures aren't shown: librsvg is written in Rust, so a stand-in
    (`riscos/rsvg-stub`) says it can't load them.
  - Test `gnumeric-fake` (9 checks): formulas from three function
    plugins, saving .ods and .xlsx, reopening the .xlsx, a bar chart plot,
    quitting.
- **GModule plugins can be linked into a program.** RISC OS has no
  `dlopen`, so `g_module_open()` failed and programs that load plugins
  lost them. GLib now has a registry of linked-in modules:
  `g_module_register_static (name, symbols)`; `g_module_open()` of a path
  ending in that name (with or without `.so`) opens it, and
  `g_module_symbol()` finds its symbols. `tools/mkstaticmodules.py` does
  the rest: it renames each plugin's symbols so that several can define
  `go_plugin_init`, archives them and writes the registration function
  (`patches/glib-2.80.0-riscos.diff`; test `staticmodule-test`, 10
  checks).
- **Icons a program adds from its resources are found.**
  `gtk_icon_theme_add_resource_path()` icons (Gnumeric's toolbar) are
  looked for as part of hicolor, in the folders hicolor's `index.theme`
  lists; the packaged theme listed only the program's own, so they were
  missing. `build/mkicons.py` now lists hicolor's standard folders too.
- **ClawsMail 4.4.0-riscos15: files dragged to a message window are
  attached or inserted.** Both failed ("Could not get size of the file",
  "File ///RAM::RamDisc0/$/... doesn't exist"): Claws Mail took the name
  from a `file:///` URI by removing only `file:`, and UnixLib can't open a
  name starting `///`. It now drops the URI's `//` and host
  (`patches/claws-mail-4.4.0-riscos.diff`, `src/common/utils.c`); test in
  `claws-fake`.
- **File names in UnixLib's own form.** `gdk_riscos_path_to_unix` and
  `gdk_riscos_path_from_unix` use UnixLib's `__unixify_std` and
  `__riscosify_std` on RISC OS, so a dropped or opened file is named as
  UnixLib names it (`/RAM::RamDisc0.$/Textfile.txt`, not
  `/RAM::RamDisc0/$/Textfile.txt`; `c.hello` is `hello.c`), and `/tmp` is
  the scrap directory. The tests' fake RISC OS keeps the simple swap.

## 3.24.41-riscos1.0-rc6 (2026-10-11)
Programs: L3afpad 0.8.18.1.11-riscos25, ClawsMail 4.4.0-riscos14, Geany
2.1-riscos4, mtPaint 3.50.14-riscos4 (new), GTKThemeTest and GTKGLTest
3.24.41-riscos1.0-rc6.

- **Menu gives the program's menu anywhere in its windows.** Before, a
  widget that used button 3 itself (a paint program's canvas, a toolbar,
  an insensitive button) swallowed the click, so Menu only worked over
  parts of a window (reported with mtPaint).
  - The widget under the pointer still has the click first. If it opens
    a menu of its own, that menu is the window menu's first entry, as
    before; if not, the window's menu opens all the same.
  - Tool windows with no menu of their own (not dialogue boxes) give the
    menu of the window they belong to, or of the program's only window
    with a menu.
  - `gtk/riscos/gtkmenu-riscos.c`; test `menuclick-fake` (7 checks).
- **Programs started with `g_spawn_async*()` run as RISC OS tasks,**
  alongside the program. Before, UnixLib ran them in place of the
  program until they ended, and their output couldn't be read as it came.
  - With the output read through pipes, the command runs in a TaskWindow
    with the program as its parent: its output reaches the pipe as it
    comes, the working directory is set, and `Sys$ReturnCode` is the exit
    status. Without, it is started with Wimp_StartTask. Child watches see
    it end.
  - Unix file names in the command are given as RISC OS names.
  - `gdk_riscos_spawn_kill()` ends one. `RISCOS_GTK_SPAWN=exec` turns it
    off; `RISCOS_GTK_TASK_WIMPSLOT` sets a TaskWindow's memory.
  - `gdk/riscos/gdkspawn-riscos.c`; GLib: spawn and child watch hooks
    (`patches/glib-2.80.0-riscos.diff`); test `spawn-fake` (13 checks).
- **The directory browser's Discs are the icon bar's.** It listed every
  filing system FileSwitch knows (devices without discs, filing systems
  with nothing mounted) and opened `<FS>:$`, which is no use for network
  filing systems with several mounts (LanMan98 couldn't be opened).
  - Now it lists the discs and mounts the Filers have on the icon bar,
    left to right, with their names and sprites (RISCOSpi, RAMDisc0,
    Apps, a LanMan98 mount...), and opens each one's own root
    (`LanMan98::Server.$`; a floppy drive `ADFS::0.$`).
  - `gdk_riscos_discs()` (`gdk/riscos/gdkfiles-riscos.c`). Without an icon
    bar to read, each filing system whose current disc can be found.
    `RISCOS_GTK_DISCS=all` uses that list always. Test `browser-fake`.
- **The DDE's throwback for spawned builds.** While a TaskWindow started
  by `g_spawn_async*()` runs, the program is registered with DDEUtils,
  so `cc`, `objasm`, `link` and `amu` given `-throwback` send it their
  errors. They are written to the task's output as GCC-style lines with
  Unix file names (`c.hello` as `hello.c`), so Geany's Compiler tab lists
  them and goes to the line. `RISCOS_GTK_THROWBACK=0` turns it off. Test
  `spawn-fake` (17 checks).
- **!Geany 2.1-riscos4 (riscos2 and riscos3 were test builds): Build and Execute work.** Compile, Build, Make and
  the other Build commands run in a TaskWindow, with their messages
  (errors linked to the lines) in Geany's Compiler tab; Stop ends them.
  Execute runs the program in a task window of its own, from an Obey file
  that sets the directory and shows its return code (`./prog` runs
  `prog`). The commands must be ones RISC OS has (GCC and make from
  PackMan for C). Settings from older versions that name xterm get the
  task window instead. Test `geany-fake` (11 checks).
- **Windows keep their title bar on the screen.** A program that puts its
  window at the top of the screen (`gtk_window_move (w, 0, 0)`: GTK means
  the frame's corner) had the title bar off the top, so the window
  couldn't be moved or closed (mtPaint's main window). The window is now
  moved down to show it, and GTK is told; maximised windows fill the
  screen below their title bar.
  - `gdk/riscos/gdkriscos-server.c` (Wimp_GetWindowOutline after opening),
    `gdk/riscos/gdkwindow-riscos.c`; test `menuclick-fake` (14 checks).
- **Pop-up windows with a title get a title bar and a close icon.**
  Programs open some windows as GTK pop-ups (no frame), which on RISC OS
  could only be closed with Escape or a click elsewhere (mtPaint's Pan
  Window and Pattern Chooser).
  - A pop-up with a title (`GTK_WINDOW_POPUP`, a normal window, not a
    menu, tooltip or drop-down) is now an ordinary Wimp window with a
    title bar and close icon. Pop-ups with no title stay plain.
  - Its close icon sends it Escape, as the program expects; if it is
    still open a moment later, it is sent delete-event.
  - `*Set RISCOS_GTK_PLAIN_POPUPS 1` keeps them plain.
  - `gdk/riscos/gdkwindow-riscos.c`, `gdk/riscos/gdkeventsource.c`;
    tests `menuclick-fake`, `mtpaint-fake` (12 checks).
- **!mtPaint 3.50.14-riscos4, a new port** (riscos1 to riscos3 were test builds): mtPaint, the painting
  program (`build/build-mtpaint.sh`, `apps/mtpaint`,
  `patches/mtpaint-3.50.14-riscos.diff`).
  - Its own file picker becomes a RISC OS one: a draggable file icon for
    saving, files dropped on it from the Filer, a full RISC OS name, and
    Browse... for riscos-gtk's Save and Open boxes and directory browser;
    mtPaint's format options stay under it.
  - Adjust does what the right button does elsewhere (colour B; a tool
    button's settings); Menu is the menu.
  - The icon bar (Info, Choices... for its Preferences, Quit; PNG, JPEG,
    GIF and BMP files), the Log, settings in `<Choices$Write>.mtPaint`.
  - Its toolbar icons (XPM) load: riscos-gtk's gdk-pixbuf has the XPM
    loader built in. A build against a gdk-pixbuf that loads loaders as
    modules can't, in a static RISC OS program.
  - Test `mtpaint-fake` (12 checks; needs MTPAINT_LA).

## 3.24.41-riscos1.0-rc5 (2026-10-11)
- **A directory browser for Save and Open, like a Filer window.**
  - `*Set RISCOS_GTK_CHOOSER filer` shows it instead of the Save and Open
    boxes, for one program (in its !Run) or every program. The Save and
    Open boxes have a Browse... button that switches to it (Menu over a
    box offers "Directory browser..." too), and its own menu offers the
    box back. The Save box is a little wider for the button, on the
    Selection line.
  - The window: the folder's objects with their Wimp sprites, as large
    icons, small icons or full info (type names, sizes, dates), sorted
    by name, type, size or date (Menu > Display, as the Filer's). Parent
    and the folder's full name along the top (type one and Return).
  - A sidebar like the Finder's: Discs (every filing system that holds
    directories, with its icon bar sprite), Places (the program's
    folder, Boot, Choices, Scrap) and Recent (the last ten folders used).
  - Double-click a directory to go in, a file to open it. A directory
    dragged in from the Filer is shown; a file dragged in is chosen. The
    program's file filters are offered (file types matched to MIME
    types). Save keeps the file icon, which can still be dragged to a
    Filer window. Choosing a folder and choosing several files work.
    New directory... in Save.
  - The view, sort and recent folders are kept in
    `<Choices$Write>.GTK.Browser`.
  - New GDK calls for it (`gdk/riscos/gdkfiles-riscos.c`):
    `gdk_riscos_read_dir` (OS_GBPB 12), `gdk_riscos_filing_systems`
    (OS_FSControl 33), `gdk_riscos_canonicalise` (37) and
    `gdk_riscos_filetype_name` (18).
  - Test: `browser-fake` (27 checks). The fake RISC OS answers OS_GBPB 12
    and OS_FSControl 33 and 18.
- **A program's file dialogue gets its folder.** GTK's hidden file
  chooser widget sets the folder a program gives it only once it has read
  it, so a dialogue shown at once (Geany's Open) started nowhere.
  `gtk_file_chooser_set_current_folder_file` now keeps the folder for
  the box and the browser (patches/gtk+3.0-3.24.41-riscos.diff).
- **Stock button labels:** a program's dialogue buttons made from stock
  items (Geany's) gave the box "gtk-open" and "gtk-cancel". The stock
  labels are used.
- **!Geany 2.1-riscos1, a demo:** Geany 2.1, the programmer's editor, built with
  its own autotools build against riscos-gtk (`build/build-geany.sh`).
  - Changed only where it finds its data (`/<Geany$Dir>/share`,
    patches/geany-2.1-riscos.diff); `apps/geany/riscos-geany.c` adds the
    icon bar (Info, Choices... for its Preferences, Quit; text, HTML,
    XML, CSS, JavaScript, JSON and CSV files), the Log and RISC OS names.
  - Settings in `<Choices$Write>.geany`. No plugins, terminal or
    Execute.
  - Test: `geany-fake` runs Geany 2.1 on the fake desktop, with the box
    and with the browser (6 checks each), when a Geany build for the
    test target is given (GEANY_LA).
- **Packaging:** a program's own icons in `share/icons/hicolor` are
  listed in hicolor's index.theme, so GTK finds them (Geany's toolbar
  and symbol icons). `build-app.sh` packages a program built by its own
  build (PREBUILT).
- **Versions: the program's own version and `-riscosN`,** as riscos-gtk's
  other ports number theirs, with N carrying on from the old 0.x count:
  !L3afpad 0.8.18.1.11-riscos24 and !ClawsMail 4.4.0-riscos13 (their Save
  and Open dialogues get the folder fix and the directory browser),
  !Geany 2.1-riscos1 (new). The test programs, with no upstream version,
  take the release's: GTKThemeTest and !GTKGLTest 3.24.41-riscos1.0-rc5.
  The Info box shows the version as it is. The release now has GTKGLTest
  and Geany.

## Since RC4 (2026-10-11)
- **GTK's GSettings schemas for programs that ship none.**
  - **The report:** Geany, built by GCCSDK's autobuilder against
    riscos-gtk, crashed on every Open and Save
    (Crossdev-public/handoffs/2026-10-11-gtk-geany-load-save-crash.md).
  - **The cause:** the package had no GSettings schemas. GTK's file
    chooser asks for org.gtk.Settings.FileChooser when it's made, and
    GLib stops the program when no schema is installed. riscos-gtk's own
    packages ship them, so they never hit it.
  - **The fix:** riscos-gtk carries GTK's compiled schemas
    (`gdk/riscos/gdkschemas-riscos.h`, made by
    `tools/mkgtkschemas.sh`). `gdkschemas-riscos.c` checks at start-up
    whether GLib will find GTK's schema. If not, it writes the copy to
    `<Wimp$ScrapDir>.riscos-gtk-schemas` and puts that folder first in
    GSETTINGS_SCHEMA_DIR. The Log says so.
  - **Test:** new `schemas-fake` covers both cases.
  - **Geany 2.0 on the fake desktop:** built for ARM Linux against the
    fake RISC OS, by hand, not in `make check`. Starting with a file,
    saving it, Open... with a file dropped on the Open box, and Save
    as... with the Save box's icon dragged to a Filer all work. Without
    schemas it stopped at Open before the fix, and it works after.
- **Devkit:**
  - pkg-config is a wrapper that adds `--static`, so autotools programs
    link GTK's dependencies.
  - `env.sh` prints a `sed` fix when the toolchain's `.la` files name a
    missing build path, which libtool's C++ links trip on.
  - PORTING.md has notes from Geany: `-DHAVE_SCANDIR` for its ctags.
- !L3afpad 0.23, !ClawsMail 0.12, GTKThemeTest 0.47 and !GTKGLTest 0.3, with the system fontconfig set-up.
- **Fonts: the system's fontconfig set-up when it's installed.**
  - With PackMan's FontConfig (UnixFC) installed, GTK programs use its
    fonts.conf: the system's fonts in UnixFont:, its mapping and its
    shared font cache. Their own fonts folder is added as application
    fonts.
  - Otherwise, or if it doesn't load, they use their own fonts.conf and
    a cache in scrap, as before.
  - `gdk/riscos/gdkfontconfig-riscos.c` does this when the display
    opens, after riscos-warzone2100's `riscos_fontconfig.c`.
  - `RISCOS_GTK_FONTS=own` opts out. The Log says which set-up was
    used.
  - New test `fontconfig-fake` covers both cases.
- **Devkit `app.h`:** it no longer sets `GSETTINGS_BACKEND=keyfile`.
  GLib's keyfile backend needs a file monitor RISC OS hasn't got (seen
  on the Pi in October). That is why the backend uses memory.
- !L3afpad 0.22, !ClawsMail 0.11, GTKThemeTest 0.46 and !GTKGLTest
  0.2. These are built with riscos-crossdev 1.5, and their !Run files
  now make the font cache folder.
- The RISC OS build maps SRC and SYSROOT out of `__FILE__` as well as
  the repository. A build with them outside the repository leaked
  `/tmp/...` through GLib's `gobjectnotifyqueue.c`, and build-app.sh's
  check caught it.
- **The font cache folder:** each program's fonts.conf keeps
  fontconfig's cache in `<Wimp$ScrapDir>.<Program>.fontcache`, but only
  `<Wimp$ScrapDir>.<Program>` was made. That left fontconfig to create
  the cache folder itself, and a report says L3afpad has trouble there.
  - Every !Run (L3afpad, ClawsMail, GTKThemeTest, GTKGLTest, and the
    devkit's template and example) now makes the folder with `CDir`.
  - The devkit's `riscos_gtk_app_init` makes it as well.
- **riscos-crossdev 1.5** (toolchain 1.4: UnixLib 5.0.3.3 built from
  its release's diff; riscos-mesa devkit 20.3.5-15).
  - riscos-gtk now builds with it, and `build/unixlib-overlay.sh`, the
    stop-gap that put 5.0.3.3 into crossdev 1.3, is gone.
  - `env.sh` recognises 5.0.3.3 by `__pthread_held_wait`, since 1.4's
    library isn't byte for byte the release's. A RISC OS build with an
    older UnixLib now stops.
  - The devkit's `env.sh` checks the same way and asks for crossdev
    1.5.
  - The GL test and !GTKGLTest use crossdev's own devkit
    (`make devkit`) by default; 20.3.5-15 is enough.
  - Docs: BUILDING, README, the devkit README, RELEASE-NOTES, DECISIONS
    and PORTING-NOTES.
  - All libraries rebuilt from clean with it; tests below.
- **OpenGL: GtkGLArea through riscos-mesa.**
  - **What it uses:** riscos-mesa's EGL and OSMesa (devkit 20.3.5-16):
    OpenGL 2.1 with GLSL 1.20, or ES 2.0 with `GDK_GL=gles`.
  - **`gdk/riscos/gdkglcontext-riscos.c`:** each GdkGLContext is an
    EGL context on a shared 1x1 pbuffer, and contexts share with the
    window's paint context. GTK's request for 3.2 core becomes a 2.1
    "legacy" context, as GTK does elsewhere without core profiles. EGL
    is declared here and referenced weakly, so GTK builds without
    riscos-mesa's headers.
  - **GTK patch (`gdkwindow.c`):** RISC OS windows are never painted
    with GL. `gdk_cairo_draw_from_gl()` takes GTK's software path,
    reading the area's pixels back into the backing sprite: one copy of
    the area a frame.
  - **libepoxy patch:** GL functions come from a weak
    `eglGetProcAddress` instead of dlopen.
  - **Linking:** a program that doesn't link
    `-Wl,-u,eglGetProcAddress -lEGL -lOSMesa` has no Mesa in it, and
    GtkGLArea reports "OpenGL is not available: this program wasn't
    linked with riscos-mesa's EGL and OSMesa".
  - **New program:** !GTKGLTest 0.1 (`tests/gtk/gltest.c`,
    `build/build-gltest.sh`, `make gltest`). `build-app.sh` takes
    EXTRA_CFLAGS and EXTRA_LIBS.
  - **Devkit:**
    - `env.sh` sets `RISCOS_GTK_GL_LIBS` and writes pkg-config's
      `riscos-gtk-gl` when `RISCOS_MESA_DEVKIT` (default crossdev's
      RISCOS_DEVKIT) has riscos-mesa's devkit.
    - `riscos-gtk-package` adds `LicenceMesa` to programs with Mesa
      linked in.
    - New `examples/glarea/`: a GLSL triangle with a vertex buffer.
    - API and PORTING have an OpenGL section; `mktemplatesprites.py`
      takes a name and draws a GL icon.
  - **Tests:**
    - `gltest-fake` links riscos-mesa's real RISC OS libEGL.a and
      libOSMesa.a into the ARM Linux test, through
      `tests/fake/mesa-shim.c` (adapted from riscos-mesa's ARM checks)
      and objcopy-renamed errno and mutex symbols. The fake answers
      VFPSupport_Features.
    - It checks the context, the renderer, the background, the
      triangle, the way up (a white square top left) and a resize, at
      EIG 1 and EIG 0.
    - `gltest-nogl` checks a program without Mesa reports it and runs
      on.
    - Both run in `make check`; the Mesa one only with MESA_DEVKIT.
- **M5: the riscos-gtk devkit** (`sdk/`, `build/make-sdk.sh`,
  `make sdk`; `make release` now includes it). It lets other developers
  build GTK 3 programs for RISC OS with riscos-crossdev 1.3 (plus
  UnixLib 5.0.3.3) without building riscos-gtk:
  - **Libraries:** `sysroot/riscos-gtk`, with headers, static libraries
    (without debug information) and pkg-config files. It leaves out the
    libraries only ClawsMail uses.
  - **`env.sh`:** sets the compiler, pkg-config, `RISCOS_GTK_CFLAGS` and
    `RISCOS_GTK_LIBS`.
  - **Other build systems:** compiler wrappers that drop `-pthread`, a
    meson cross file generator and a CMake toolchain file.
  - **`riscos-gtk-package`:** makes the !App and its zip. It adds the
    theme, icons, schemas (with the program's own), fonts,
    PThreadTicker, the LGPL and a Source file, and runs crossdev's
    checks.
  - **`<riscos-gtk/app.h>`:**
    - start-up: fonts, theme and settings directories, the Log, and
      files from the Filer;
    - `riscos_gtk_open_uri()`: a web address through URI_Dispatch,
      starting Iris or NetSurf first.
  - **`template/`:** a small GtkApplication program, with a menu bar,
    Save and Open boxes, icon bar, unsaved-work question and a web link.
    It has 90 and 180 dpi sprites (`tools/mktemplatesprites.py`) and a
    Makefile.
  - **`docs/`:** README (setup, building, what a program must ship),
    API (every RISC OS function and environment variable), PORTING
    (UnixLib's limits, alignment, files, fonts, menus).
- **Tests:**
  - `template-fake` runs the template on the fake desktop at EIG 1 and
    EIG 0. It checks the file is loaded, the title, the icon bar sprite,
    the Say hello button, the Menu, and that the "quit" action ends the
    program. This is the first test of `GtkApplication` on riscos-gtk.
  - Built from the devkit alone in a clean directory, the template
    passes crossdev's checks with make, meson and CMake.

## 3.24.41-riscos1.0-rc4 — public beta (2026-10-10)
Support for EX0 EY0 (180 dpi) screen modes, with high-resolution icons;
this release is the public beta RC4.
- Release notes, README and RC test plan updated for RC4; test plan
  lines 1.5 to 1.7 for 180 dpi modes.
- **EX0 EY0 (180 dpi) screen modes.** GTK laid windows out in the
  screen's pixels, so in a 180 dpi mode (one OS unit a pixel) everything
  came out half its usual size. Now:
  - In an EX0 EY0 mode GDK's scale factor is 2. GTK lays out in 90 dpi
    pixels (two OS units each, as on the usual EX1 EY1 desktop) and draws
    at the screen's resolution, so text and widgets are their usual size
    and sharp. `RISCOS_GTK_SCALE=1` or `2` overrides; the Log says
    "GDK scale 2".
  - The server keeps the screen's own eigen factors for the backing
    sprites (`dev_xeig`, `dev_yeig`) apart from GDK's (`xeig`, `yeig`).
    Backing sprites are twice the pixels each way with cairo's device
    scale set. The scale is decided when the program starts; a later
    mode change keeps it, and windows stay the right size.
  - The desktop's sprites are made at GDK pixel size (the "22" tool
    sprites in a 180 dpi mode). The theme's CSS gives each a second
    picture at the screen's resolution through `-gtk-scaled()`: the
    180 dpi sprite where the desktop has one, otherwise the 90 dpi one
    doubled pixel for pixel, as the Wimp shows it. New
    `gdk_riscos_scale_factor`, `gdk_riscos_wimp_sprite_scaled` and
    `gdk_riscos_wimp_tool_sprite_scaled`.
  - The scroll bar strip's image is drawn at the window's scale; the
    monitor reports its scale and a 90 dpi physical size.
  - Not changed: the pointer shapes riscos-gtk draws itself (up to
    32 pixels) are half size in a 180 dpi mode.
- Tests: the fake screen at `FAKE_EIG=0` has twice the pixels each way,
  and the test coordinates and `fake_screen_pixel` are in GDK pixels. The
  whole suite passes at EIG 1 and at EIG 0. `make check` now also runs
  hellotest and themetest-fake at EIG 0. The fake's `OS_ReadModeVariable`
  returns a numbered mode's own eigen factors.
- !L3afpad 0.20, !ClawsMail 0.9, GTKThemeTest 0.44.
- **High-resolution icons for 180 dpi modes** (0.20 and 0.9 ran on the
  Pi):
  - **GTK:** a GdkPixbuf tagged `riscos-gtk-scale` 2 is shown by GtkImage
    and GtkCellRendererPixbuf at half its pixel size, so a picture with
    twice the pixels fills the screen's pixels at GDK scale 2. This is a
    small change to `gtkiconhelper.c` and `gtkcellrendererpixbuf.c`, under
    GDK_WINDOWING_RISCOS.
  - **ClawsMail:**
    - `tools/mkclawsicons.py` also draws every RISC OS icon at twice the
      size (`NAME@2.png`), and the logo at 272 pixels.
    - At scale 2, `riscos_claws_stock_hires` gives Claws Mail those
      pictures, tagged: the toolbar and the message list's marks. The
      folder icons are made from the desktop's 180 dpi or doubled
      sprites with `@2` emblems.
    - Claws Mail's own lists and icon overlays read a tagged pixbuf's
      size and paint it at scale (`riscos-pixbuf-scale.h`, included in
      gtkcmclist.c, gtkcmctree.c and stock_pixmap.c).
    - The About box's logo is sharp too.
  - **Application icons:** `!Sprites11` files (180 dpi: 68 x 68 and
    34 x 34, PRMs "Icon Sets") for !ClawsMail (drawn by mkclawsicons.py)
    and !L3afpad (from L3afpad's own SVG drawing, by
    `tools/mkl3afpadsprites.py`). `tools/png2sprite.py --dpi 180` makes
    180 dpi sprites.
  - claws-fake's icon checks expect the `@2` pictures, tagged, at GDK
    scale 2.
- !L3afpad 0.21, !ClawsMail 0.10, GTKThemeTest 0.45.

## 3.24.41-riscos1.0-rc3 — public beta (2026-10-09)
ClawsMail 0.8's functionality confirmed on the Pi, links opening in Iris
included; this release is the public beta RC3.
- !ClawsMail 0.8 (the two sections below). L3afpad 0.19 and GTKThemeTest
  0.43 are unchanged since RC2, rebuilt to name this release.
- Release notes: public beta status, a "Reporting problems" section, what
  has been confirmed on the Pi (stated as functionality confirmed, not
  quoted), and ClawsMail's HTML mail, links, icons and
  About box. The assumed review decisions are now stated as decided:
  - the overlay toolchain is documented;
  - GTKHello and GTKTest are left out;
  - the source is published on GitHub releases;
  - UnixLib's source is referred to, not included.
- RC test plan: lines 4.15 to 4.20 for ClawsMail 0.8; the lines
  confirmed on the Pi are marked "yes".

## ClawsMail 0.8 (2026-10-09)
Fixes from testing 0.7 on the Pi, and follow-ups:
- **The HTML view was on a grey background:** litehtml leaves an
  uncoloured page transparent, so the theme's grey showed through. Now
  the canvas is painted white first (`lh_widget::draw`), as in a browser.
- **The HTML view didn't show the headers the text view shows:**
  - The litehtml viewer replaces the text view, which is where Claws
    Mail prints the headers.
  - It now has a Claws Mail TextView above the HTML showing the
    message's headers exactly as the text view does: same fonts and
    colours, clickable addresses.
  - New `textview_show_message_headers`. It's hidden when Claws Mail's
    header pane is on.
- **Menu clicks didn't work in the HTML view:**
  - The viewer swallowed every Menu click. Away from a link it now lets
    the click through, so the window's menu opens.
  - On a link, its own menu (Open Link, Copy Link) is "Link >" in the
    window's menu.
  - Copy Link copies to the global clipboard. RISC OS has no PRIMARY
    selection.
- **Links open in !Iris or NetSurf (not through MimeMap):**
  - MimeMap maps MIME types to file types. Links go through the Acorn
    URI handler instead.
  - Claws Mail's `open_uri` calls `riscos_claws_open_uri`:
    - `mailto:` starts a message.
    - Anything else is sent with URI_Dispatch (&4E381), which a running
      browser claims.
    - If neither Iris nor NetSurf is running, Iris (Iris$Dir), else
      NetSurf (NetSurf$Dir), is started with Wimp_StartTask. The link is
      dispatched once it shows in the task list (polled every 0.5 s, for
      up to 30 s).
    - If nothing takes the link, an error box says so.
- **The About box said GnuTLS and showed the old logo:**
  - The About box's feature list says AcornSSL.
  - The logo, in the About box and the set-up wizard, is the new
    application icon drawn large (`riscos_claws_priv_pixbuf`;
    `claws_mail_logo*.png` and `claws_mail_icon*.png` in the RISC OS
    theme, drawn by mkclawsicons.py).
- Tests: claws-fake 36 checks (7 new):
  - headers above the HTML;
  - a white canvas;
  - Menu away from a link and on a link;
  - a link click starting Iris and dispatching the link (a faked
    URI_Dispatch, Wimp_StartTask and TaskManager);
  - the About box's AcornSSL line and logo.

## ClawsMail 0.7 (2026-10-09)
- **HTML mail** (chosen: litehtml with remote images):
  - Claws Mail's litehtml viewer plug-in is built and linked into the
    program; `riscos-claws.c` starts it (`riscos_claws_plugins`, called
    from main.c just before Claws Mail loads its plug-ins). UnixLib has
    no dlopen, so plug-ins are linked in.
  - gumbo 0.12.0 (the HTML parser litehtml uses) is built by
    `build-claws.sh` (Ubuntu's orig tarball; in SHA256SUMS).
  - Remote images: `apps/claws/litehtml/http.cpp` replaces the
    plug-in's libcurl loader. It uses plain sockets and, for https,
    Claws Mail's `ssl_init_socket`, so AcornSSL checks the certificate.
    It runs in the viewer's GTask thread, with no signals. Redirects,
    chunked bodies, a 16 MB limit and a 10 s connect timeout.
  - Remote content is still off by default (the plug-in's own
    privacy setting, Choices... > Plugins > LiteHTML).
  - New default on RISC OS: the HTML part of multipart/alternative
    messages is shown.
- **RISC OS icons** for the application itself and its toolbar (the GTK 3
  ones looked out of place):
  - Original icons drawn by `tools/mkclawsicons.py` in the style of the
    RISC OS 5 desktop: 57 toolbar icons, 22 message-list marks, the
    folder icons, and a new !ClawsMail application icon (34 x 34 and
    17 x 17).
  - They are a Claws Mail icon theme in the application,
    `share/claws-mail/themes/RISCOS`, listed in Choices... > Display >
    Themes. It is the default on RISC OS.
  - The folder list's icons are the desktop's own small_dir / small_diro
    sprites, so they match the Filer in any desktop theme, with an
    emblem for Inbox, Sent, Queue and Drafts. The list check boxes are
    the Wimp's option sprites. This is in `riscos_claws_stock_pixbuf`,
    called from a patched `stock_pixmap.c`.
  - The two new defaults (the icons and HTML parts) are set once, the
    first time 0.7 runs (`<Choices$Write>.ClawsMail.claws-mail.RISCOSDefaults`).
    A later choice in Preferences is kept.
- Tests: claws-fake 29 checks (8 new):
  - the theme is chosen, Get Mail's icon is the theme's PNG, and the
    inbox's icon is the desktop sprite with the emblem;
  - HTML: the HTML part is shown by the litehtml viewer, laid out (a CSS
    block measured on screen), with a remote image over http (through a
    redirect, sent chunked) and one over https (through the fake
    AcornSSL).

  mailserver.py gains an HTTP server. `claws-fake-claws.c` has the calls
  that need Claws Mail's headers.
- Packages carry LicenceLiteHTML and LicenceGumbo.

## 3.24.41-riscos1.0-rc2 (2026-10-09)
- **One menu per window.** Menu in ClawsMail gave a different menu
  depending on where it was clicked. Now the window's main menu opens,
  with the context menu as a submenu:
  - `gtk/riscos/gtkmenu-riscos.c`: a widget's context menu opened by a
    Menu click, in a window with a menu, opens the window's menu with the
    context menu as its first entry.
  - The entry's name comes from "riscos-gtk-context-name" on the widget
    or an ancestor, defaulting to "Selection".
  - `riscos-claws.c` names the message list "Message" and the folder list
    "Folder".
  - Text views still give the window's menu directly.
  - This is GTK-wide, so every program gets it.
- Tests:
  - claws-fake 21 checks (3 new): Menu over the message list, over the
    folder list and over the status bar. The first two give the window's
    menu with "Message >" or "Folder >" first, then File; the status bar
    gives File first. The poll limit is raised for the longer run.
  - themetest-fake's context menu checks now expect "Selection >" in the
    window menu.
- !ClawsMail 0.6, !L3afpad 0.19, GTKThemeTest 0.43.

## 3.24.41-riscos1.0-rc1 (release candidate, signed off on the Pi, 2026-10-09)
The first release candidate: !L3afpad 0.18, !ClawsMail 0.5, GTKThemeTest
0.42, and the complete source. Everything above "Unreleased" below.
- ClawsMail 0.4 on the Pi: two size icons appeared at first start
  until something redrew the window; the main window opened at start
  rather than starting on the icon bar; closing it quit (it should stay on
  the icon bar). Fixed:
  - `gtkriscostheme.c`: when the grip moves between the window's corner
    and the outside scroll bar, GTK redraws the corner, so the grip drawn
    there in the first frame doesn't stay;
  - Claws patch, main.c: on RISC OS the main window isn't shown at start
    (only the first time, after the set-up wizard); Select on the icon
    shows it. mainwindow.c: its close icon hides it (Quit: icon bar menu,
    File > Exit). !Help says so.
  - claws-fake 18 checks (3 new: starts on the icon bar, Select shows the
    window, closing hides it; plus a guard that the corner has no second
    grip, though the fake didn't reproduce the Pi's case).
- A clean build from a fresh clone (`make deps` then `make release`)
  succeeds: 34 static libraries, three packages, the source tar and the
  manifest.
- Signed off on the Pi: size icon right in all three programs; ClawsMail
  IMAP receive and SMTP send with TLS 1.2 through AcornSSL; starts on the
  icon bar, closing the last window leaves it there; all working.
- Version named `3.24.41-riscos1.0-rc1` (a .x point number added).
- Release documents: `docs/RELEASE-NOTES.md`, `docs/RC-TEST-PLAN.md` (the
  Pi sign-off), `docs/BUILDING.md`, `docs/SOURCE-AND-LICENCES.md`; the
  README rewritten for the release.
- `build/make-release.sh` / `make release RELEASE=...`: from a committed
  tree, the three programs, `riscos-gtk-<release>-src.tar` (the
  repository at the commit plus every upstream tarball) and
  `MANIFEST.txt` (SHA-256s, commit, toolchain, UnixLib). Makefile targets
  `l3afpad`, `themetest`, `claws`, `release`.
- Every package now carries `LicenceLGPL` (one copy in
  `riscos/licences/`) and a `Source` file (commit, release, what it links,
  where the source archive is, a three-year offer); GTKThemeTest gains its
  MIT `Licence`. !Help licence paragraphs list them. ClawsMail's default
  version in build-claws.sh is 0.4.
- LICENCES.md: the LGPL obligation is met by the source archive (all
  three programs are open source), not an object-file relink kit; UnixLib
  5.0.3.3.

## Unreleased (only a bar in the corner takes the grip: !ClawsMail 0.4, !L3afpad 0.17, GTKThemeTest 0.41, 2026-10-07)
- A scroll bar must run to the bottom right edge to claim the grip. So
  0.3's grip at the foot of a bar that ends above the
  corner is gone: only a vertical bar running down into the bottom right
  corner takes the grip (at the window's foot, under the bar); a window
  without one has the empty scroll bar outside it, as in 0.2. Claws Mail's
  main window (message list's bar ends above the message view) has the
  outside bar again; L3afpad's text and the compose window keep the grip
  under their bar. A scrolled area in the corner whose bar comes and goes
  shows it always (so the window doesn't change width); one elsewhere is
  left alone.
- claws-fake check 11 now: the main window has the scroll bar of its own
  (its Wimp window a bar wider than GTK's).

## Unreleased (the app's own scroll bar takes the grip: !ClawsMail 0.3, !L3afpad 0.16, GTKThemeTest 0.40, 2026-10-07)
- A program's own scroll bar on the window's right edge makes the extra
  Wimp scroll bar unneeded. Now:
  - any vertical GTK scroll bar at the window's right edge takes the
    grip, not only one running into the corner. The lowest such bar is
    used. One with something under it (Claws Mail's message list, above
    the message view and status bar) stops a grip's height short and the
    grip sits at its foot, covering nothing;
  - a scrolled area at the right edge whose vertical bar comes and goes
    (GTK_POLICY_AUTOMATIC) shows it always, as RISC OS windows' scroll
    bars are always there, so the window doesn't change width as the bar
    comes and goes;
  - only a window with no scroll bar at its right edge at all gets the
    empty scroll bar outside it.
  - GDK: `gdk_riscos_window_set_size_grip_place (window, x, y, width)`
    (y: the grip's top; -1 for the window's foot).
- Tests: claws-fake 15 checks: the main window has no extra scroll bar
  (its Wimp window is as wide as GTK's).

## Unreleased (IMAP; the size grip's scroll bar: !ClawsMail 0.2, !L3afpad 0.15, GTKThemeTest 0.39, 2026-10-07)
- **!ClawsMail 0.2: IMAP** (stage 2), through libetpan 1.9.4, its TLS
  through AcornSSL like the rest (AcornSSL is used for all SSL and
  TLS). libetpan is built for GnuTLS against Claws Mail's GnuTLS-subset
  headers, so its sessions are AcornSSL sessions in `ssl_acornssl.c`;
  the shim gained what libetpan uses (GnuTLS 2 type names,
  gnutls_retr2_st, set_retrieve_function, set_default_priority,
  dh_set_prime_bits, handshake_set_timeout, perror, bye,
  GNUTLS_VERSION_NUMBER). IMAP runs in Claws Mail's own thread (UnixLib
  pthreads): the handshake only runs Claws Mail's idle from the main
  thread. `etpan_certificate_check` trusts AcornSSL's own check (it
  doesn't hand certificates out). libetpan is linked as C (automake
  picked the C++ linker for a Windows-only file, and libtool then read
  the toolchain's .la files, which name another machine's paths). No
  OpenSSL, SASL, Berkeley DB, curl, expat or zlib. libetpan's and
  Claws Mail's etpan code: no cast-align warnings.
- Tests: claws-fake 14 checks (4 new): a second account (IMAP over imaps,
  `tests/claws/mailserver.py` now serves IMAP4rev1 too) has its INBOX
  found and scanned, logs in, selects, fetches the message whole into
  the cache, through a third AcornSSL session.
- **The size grip no longer covers a window's contents** (it
  overhung part of the contents and needs a scroll bar to sit on). A
  document window whose bottom right corner has no GTK scroll bar running
  into it (Claws Mail's main window, with its
  status bar; GTKThemeTest) gets an empty vertical scroll bar down its
  right edge, outside GTK's window, as the Wimp's furniture is outside
  the work area, with the grip at its foot: GTK draws the bar (with the
  theme's scroll bar style) into an image (`gtkriscostheme.c`); GDK's new
  `gdk_riscos_window_set_size_strip` widens the Wimp window by it and
  plots it, and clicks on it (other than the grip) do nothing. GTK's
  window keeps its size and place, so nothing is laid out again or
  moves. A vertical bar that ends above the corner (something under it)
  no longer gets the grip in its column. `RISCOS_GTK_DEBUG_GRIP=1` logs
  the decisions. hellotest's toggle-size check allows for the strip.

## Unreleased (Claws Mail: !ClawsMail 0.1, 2026-10-07)
- **!ClawsMail 0.1: Claws Mail 4.4.0, the second GTK program** (chosen
  as an email client that can use AcornSSL). Stage 1:
  POP3 and SMTP, local MH folders, no plug-ins, no IMAP (libetpan: stage
  2). `build/build-claws.sh` (Nettle 3.10.2 built into the stage for its
  stored-password DES), `patches/claws-mail-4.4.0-riscos.diff`,
  `apps/claws/`.
  - **TLS through AcornSSL**: Claws Mail's GnuTLS code is kept (pop3s,
    smtps, STARTTLS, its settings) against a small GnuTLS-subset shim
    (`src/common/gnutls-acornssl/gnutls/*.h`, `src/common/ssl_acornssl.c`,
    included by ssl.c): a session is AcornSSL_CreateSession on the
    socket's RISC OS handle, with the server name (SNI and AcornSSL's
    certificate check); the handshake steps run inside Recv (1-byte
    MSG_PEEK) with the desktop kept going (claws_do_idle) for up to 180 s
    - AcornSSL may be asking about a certificate; record_recv/send are
    AcornSSL_Recv/Send, EWOULDBLOCK as GNUTLS_E_AGAIN; check_pending a
    peek. Client certificates, certificate files, PKCS#12 and GnuTLS's
    ciphers aren't available (stored passwords: `--with-password-
    encryption=old`).
  - RISC OS: no fork() for name lookups (UnixLib's is a vfork): the lookup
    is done in place and handed over from an idle (socket.c); no Unix
    domain socket for a single copy (main.c: the icon bar does it);
    AI_ADDRCONFIG 0; a SOCKS5 port stored byte by byte (unaligned);
    gtk_unit_get_type renamed (clashed with GTK's when linked statically);
    UnixLib has no fputs_unlocked, so the plain stdio calls.
  - `apps/claws/riscos-claws.c`: fonts and GTK's data from the
    application; HOME = <Choices$Write>.ClawsMail (settings, and the
    mailbox unless another place is chosen at first start); the Log in
    <Wimp$ScrapDir>.ClawsMail; the icon bar (Select: the main window;
    Menu: Info, Choices... = Preferences, Quit through Claws Mail's own
    quit, which keeps open messages in Drafts); a file dropped on the
    icon or the application starts a message with it attached, its MIME
    type (and an extension, if the name has none) from its file type.
  - !Run needs AcornSSL (System:Modules.Network.URL.AcornSSL, RISC OS
    5.28+).
- Tests: **claws-fake** (11 checks) runs Claws Mail on the fake Wimp
  against `tests/claws/mailserver.py` (POP3; SMTP that refuses MAIL
  before STARTTLS) through a fake AcornSSL in the fake RISC OS (SWIs
  &50F80-&50F90, from riscos-ffmpeg's tests): it starts with its main
  window, asks for the POP3 password, fetches over pop3s into the MH
  inbox, opens the compose window from a mailto: URL, sends with
  STARTTLS, files the message in Sent; a session and handshake for each,
  SNI "localhost", sessions closed before their sockets. The linuxarm
  build defines __riscos, so it runs the RISC OS code paths.
  `check-unaligned.sh` over Claws Mail's sources: 20 casts checked by
  hand (`apps/claws/unaligned-safe.txt`), one fixed (SOCKS5).

## Unreleased (multiple windows: !L3afpad 0.14, GTKThemeTest 0.38, 2026-10-07)
- **!L3afpad: a window per document in one task** (each
  file its own window, as Edit). Select on the icon bar and File > New
  open a new empty window (a hidden empty one first); a file dropped on
  the icon or double-clicked opens in a window of its own, 48 OS units
  down and right of the last; a file that's open already has its window
  brought forward. Closing a window asks to save, then closes it (the
  last one is emptied and hidden: L3afpad stays on the icon bar). Quit /
  PreQuit ask if any window has unsaved text; File > Quit asks in each.
  Choices apply to every window.
  - How: L3afpad keeps a window's state in `pub` and file-level variables.
    The patch lists them per file (`src/riscos-windows.h`, tables in
    callback.c, hlight.c, indent.c, linenum.c, menu.c, undo.c, view.c;
    callback.c's two function statics moved to file level) and factors
    the window set-up out of main() (`l3afpad_setup_window`);
    `apps/l3afpad/riscos-l3afpad.c` keeps a Doc per window and swaps the
    variables (and `pub`) when an input event (click, key, focus in, drop,
    close) goes to another window or one of its dialogue boxes or menus -
    not while a modal dialogue box holds the input. A new window starts
    from the variables' values at program start. Search history and the
    clipboard stay shared.
- **GDK:** `gdk_riscos_set_event_watch` - a program sees each event before
  GTK without replacing GTK's handler (riscos-gtk's own Menu-over-text
  handler is already installed with gdk_event_handler_set).
- Tests: l3afpad-fake 44 checks (7 new): the icon drop opens a second
  window (the first keeps its file), offset 24,24 pixels; typing in the
  second leaves the first unmodified with nothing to undo; Edit > Undo in
  the first (after a click in it) leaves both texts alone (fails without
  the variables being swapped); Select with windows open gives a third,
  empty window; the open file again gives no new window (acknowledged);
  closing one of several destroys it.

## Unreleased (vector printing: !L3afpad 0.13, GTKThemeTest 0.37, 2026-10-07)
- **Printed text was poor** (the job seen in the printer's
  viewer: thin, broken letters). Pages were bitmaps; a PDF/PostScript
  driver or a viewer scaling them shows that. Now text, lines and solid
  shapes are sent as **Draw paths** (Draw_Fill / Draw_Stroke, colours by
  ColourTrans_SetGCOL), as sharp as the printer prints; what can't be a
  vector (images, gradients, transparency, clip paths, colour glyphs) is
  printed as before, as bitmaps over them, only where it is.
  - cairo: new `cairo_riscos_page_vectors` (`cairo/cairo-riscos-print.c`,
    `cairo/cairo-riscos.h`; `patches/cairo-1.18.0-riscos.diff` made by
    `build/mkcairopatch.sh`; `build/dev-cairo.sh` rebuilds an existing
    cairo): cairo's analysis surface (as for PDF/PostScript) against a
    surface of ours that accepts opaque solid fills, strokes (uniform
    scale; dashes, caps, joins, mitre limit) and outline text (unhinted
    fonts), unclipped or in one rectangle; the NATIVE region is replayed to
    callbacks as paths, the rest returned as a region.
  - GDK: the paths kept as Draw paths (1/256 OS unit, y up from the
    paper's bottom), drawn in every rectangle PDriver asks for; the image
    region in strips at up to 600 dpi on top (sprites can now be a part
    of a row: x position). `RISCOS_GTK_PRINT_BITMAP=1`: all bitmap, as
    0.12.
- Tests: the fake printer draws Draw_Fill/Draw_Stroke into the page with
  cairo; l3afpad-fake checks the text page is all vectors (3 Draw calls a
  band, no sprites) with the header and text where they were. New
  printvec-fake (7 checks): a solid even-odd rectangle and a scaled dashed
  curve come out as vectors; a gradient, a half-transparent fill and a
  circle-clipped paint as the image region; a solid square over the
  gradient stays in the image.

## Unreleased (start-up crash, real cause: !L3afpad 0.12, GTKThemeTest 0.36, 2026-10-07)
- **0.11 still stopped at start-up with "EMT trap"** under the Raspberry
  theme. The backtrace, read against 0.11's own build, is in block_find at
  the name comparison, after `readable()` had passed: the Wimp's block
  holds words that are addresses of memory that is mapped (so
  OS_ValidateAddress passes) but not readable in user mode (privileged),
  and reading it aborts. 0.10's crash was the same line; 0.11's "wrapping
  range" diagnosis was wrong (its guard stays, harmless).
  `readable()` now asks OS_Memory 24 (Check memory access, RISC OS 5.21+)
  for bit 0, "completely readable in user mode", falling back to
  OS_ValidateAddress where OS_Memory 24 isn't there.
- Fake: OS_Memory 24 from the process's map (/proc/self/maps);
  toolsprites-fake puts a mapped PROT_NONE page among the tool block's
  pointers: 0.11's code segfaults on it, 0.12's passes.

## Unreleased (start-up crash: !L3afpad 0.11, GTKThemeTest 0.35, 2026-10-07)
- **0.10 stopped at start-up with "EMT trap" under the Raspberry theme**
  (a Pi's Log: backtrace block_find < try_block < tool_area < tool_uri <
  make_css < gtk_init). Looking for the tool sprites, the Wimp's block is
  tried as a table of pointers; with the Raspberry theme loaded one of its
  words is near the top of memory, and OS_ValidateAddress on start .. start
  + 48 wrapped past &FFFFFFFF, which faults in the kernel (the check is
  older than 0.10; which words the block holds depends on the theme).
  `readable()` now refuses ranges that wrap, are over 64 MB or start in the
  bottom page; span_find's window is clamped likewise.
- The fake OS_ValidateAddress now aborts on a wrapping range, as the Pi
  does; toolsprites-fake puts &FFFFFFF0 and &10 in the tool block (without
  the fix it aborts).

## Unreleased (Raspberry theme: !L3afpad 0.10, GTKThemeTest 0.34, 2026-10-07)
- **The Raspberry theme's scroll bars came out in garbled colours**
  (seen on the Pi). That theme's tool sprites are 8bpp without a palette;
  the RISC OS 5 Wimp colours them through translation tables kept in the
  same Tools file as sprites "table_<Wimp colour>" (the Wimp's
  Doc/ToolTables: a 256-word image, &00BBGGRR each; table_2 when there's
  none for the colour). We read them with the standard 256-colour palette.
  Now such a sprite uses the table for the colour its part is drawn in (a
  document window's: slider = scroll bar inner 1, well and arrows = outer
  3, gadgets = title background 2), else table_2. The Pi's Wimp gives
  pointers only to the sprites it knows by name, so the tables are found
  by name in the memory around them.
- New test `toolsprites-fake` (3 checks): a Pi-style tool block with 8bpp
  unpaletted sprites and table_1 / table_2 beside them.

## Unreleased (print layout and resolution, size icon: !L3afpad 0.9, GTKThemeTest 0.33, 2026-10-07)
- **Printed pages were laid out in pixels, not points** (seen on the Pi:
  L3afpad's header printed over the first line). GTK's default unit is the
  surface's own, which programs take to be points (GTK's PDF and
  PostScript surfaces on Unix are 72 dpi); our page bitmap was in printer
  pixels, so offsets such as L3afpad's "10 mm above the margin" came out
  a quarter as far at 300 dpi. GTK now gets 72 dpi contexts: each printed
  page is drawn into a cairo recording surface in points, and the preview's
  bitmap has a device scale of 90/72.
- **Higher resolution:** pages print at the printer's own resolution up
  to 600 dpi (was 300; Draft still 150). The recording is drawn at that
  resolution a strip at a time (at most 4 MB of sprite) for each rectangle
  PDriver_GetRectangle asks for, so memory doesn't grow with resolution
  and banding printer drivers get only their band. Strips are plotted at
  180/dpi OS units a pixel (OS_SpriteOp 52 scale 90/dpi) from rows a whole
  number of OS units down, so they meet exactly.
- **Size icon in the scroll bar's column** (seen on the Pi: a few pixels
  right of the scroll bar and narrower). GTK's vertical scroll bar stops
  short of the window's right edge (the text's frame), and the sicon
  sprite is not quite the bar's width; the grip is now drawn under the bar,
  as wide as it (new `gdk_riscos_window_set_size_grip_column`, set from the
  theme's scroll bar fitting), and the click area follows it.
- Tests: the fake printer asks for the page in 3 bands and puts the page
  together from the strips (FAKE_PRINT_DUMP=file.ppm writes it);
  l3afpad-fake 37 checks: strips per band, header apart from the text in
  the top margin (2 lines of ink, first at row 186 of 3508), the grip under
  the scroll bar.

## Unreleased (print residue: !L3afpad 0.8, GTKThemeTest 0.32, 2026-10-07)
- **Printing left the Print box's area unredrawn** over the window and the
  pinboard (seen on the Pi). The print job stayed selected while GTK went
  back to Wimp_Poll between pages, so the redraws the Wimp asked for went
  to the printer driver instead of the screen. The job is now suspended
  (PDriver_SelectJob 0) except while a page prints and at EndJob/AbortJob.
- Fake printer: SelectJob tracks the selected job; Wimp_Poll counts polls
  made while a job is selected. l3afpad-fake has 35 checks, adding "no
  Wimp_Poll while the job is selected" (a mutation without the suspend
  gives 7).

## Unreleased (printing: !L3afpad 0.7, GTKThemeTest 0.31, 2026-10-06)
- **Printing** through RISC OS's printer drivers (chosen: the
  Toolbox Print box, bitmap pages, a preview window of our own).
  - GTK patch: gtkprintoperation-unix.c hands every platform function to
    the new `gtk/gtkprint-riscos.c` on RISC OS (GTK's print back-end
    modules aren't used).
  - **Print box:** the Toolbox PrintDbox, laid out from the Toolbox
    manual's print-2.png (320 x 196 pixels at 2 OS units): All / From [ ]
    to [ ]; Copies; Scale %; Upright / Sideways; Draft; Save, Cancel,
    Print (default). Its title is the printer's name. Save keeps the
    settings for the program's next Print without printing.
  - **Pages:** GTK draws each page into a white 32bpp sprite on the
    printer's paper (PDriver_PageSize) at its resolution, at most 300 dpi
    (Draft 150); sideways pages are turned by GTK; scale by GTK; copies by
    the printer driver.
  - **GDK (`gdk/riscos/gdkprint-riscos.c`):** the printer protocol with
    !Printers (Message_PrintSave broadcast; PrintFile then PrintTypeOdd
    answered with PrintTypeKnown; PrintError shown; a DataSaveAck (busy,
    wants to queue) refused; no !Printers: straight to the driver), then
    "printer:" + PDriver_SelectJob, and per page PDriver_GiveRectangle
    (the whole paper in OS units at its bottom left), PDriver_DrawPage
    with the copies, OS_SpriteOp 52 scaled to the paper for each
    rectangle, PDriver_GetRectangle; PDriver_EndJob (AbortJob on an
    error), the previous job back, hourglass on meanwhile. PrintFile,
    PrintError, PrintTypeOdd and SetPrinter added to Wimp_Initialise's
    list. The PDriver SWIs aren't in the 2026 PRM: numbers and registers
    from the RISC OS 3 PRMs as in DeskLib's PDriver veneers and Print
    library.
  - **Print Preview:** the pages drawn at 90 dpi (actual size on the
    desktop) and shown in a window: Page n of m, Back, Next, and Print
    (the program's own Print menu item). Page Up/Down, Escape.
  - New API (gdkriscoswimp.h): `gdk_riscos_printer_info`,
    `gdk_riscos_print_begin/_page_surface/_page/_end`.
- **!L3afpad 0.7:** printing on (File > Print..., Print Preview); !Help.
- Tests: l3afpad-fake 34 (Print box gadgets and layout, the !Printers
  messages, the printed job: one page, 2 copies, the A4 paper 1488 x 2105
  OS units at 300 dpi = 2480 x 3508 pixels, the text inside L3afpad's
  margins; the preview). Fake Wimp: a fake printer (PDriver SWIs,
  "printer:", hourglass) recording what it's given.

## UnixLib 5.0.3.3: !L3afpad 0.6, GTKThemeTest 0.30, GTKHello 0.5, GTKTest 0.6 (2026-10-06)
- **Relinked against UnixLib 5.0.3.3** (riscos-unixlib
  handoff 2026-10-06-all-ports-unixlib-5.0.3.3: fork with threads, waits
  in read/write/stdio (eventfd, used by GLib, can be cancelled), getserv*,
  heap gaps, swprintf, exit codes). No riscos-crossdev release has it yet,
  so `build/unixlib-overlay.sh` makes a copy of crossdev
  1.3 with the v5.0.3.3 release's libunixlib.a (sha256 e24f16c3…, checked);
  the public headers are the same as 5.0.3.2's, so only the link changes.
  `build/env.sh` sets UNIXLIB_VERSION from the library's checksum and
  notes when it isn't 5.0.3.3. Every program checked to contain 5.0.3.3's
  `__pthread_held_wait`. !Help files say "riscos-crossdev 1.3 and UnixLib
  5.0.3.3". PThreadTicker stays 0.03.

## !L3afpad 0.5, GTKThemeTest 0.29 (2026-10-06)
- **Windows open in the middle of the screen** (the application and
  Choices windows among them). A toplevel GTK hasn't placed (no position
  asked for: GTK_WIN_POS_NONE, no gtk_window_move, so no GDK_HINT_POS /
  USER_POS) is centred on the screen the first time it's shown, then
  reopens where it was (gdkwindow-riscos.c, `placed`). Windows GTK places
  keep their place: Save/Open boxes at the pointer, message dialogues on
  their parent. `RISCOS_GTK_CENTRE=0` turns it off.
- Tests: l3afpad-fake 27 (L3afpad's window and the Choices window open
  centred).

## !L3afpad 0.4, GTKThemeTest 0.28 (2026-10-06)
- **The icon bar done as our other RISC OS programs do it** (0.3's
  didn't follow RISC OS practice; modelled on Reel, !FFmpeg's front end,
  YTDL, NetStats, RDPClient):
  - the icon: non-indirected sprite icon, flags &301A, 0,0,68,68 (as
    Reel/!FFmpeg);
  - the menu: the program's name as title, **Info, Choices... (only if the
    program has settings), Quit**: no Open.../Close (files go by dragging
    to the icon or double-clicking; the close icon closes); plain 12-byte
    items &07000021, width 16 a letter + 16; at x-64, top 96 + 44 a line
    (exactly: the OS-units-to-pixels round trip no longer adds 2); Adjust
    keeps it open (reopened), as !FFmpeg's;
  - Info: the same About this program window as proginfo.h (Name:,
    Purpose:, Author:, Version: right-aligned on grey; grey R2 display
    fields, centred, &1700013D; 152 + value width + 12, rows 52);
  - Quit with unsaved work, and Message_PreQuit: a RISC OS question box
    (Wimp_ReportError, question, Cancel / Discard), as !FFmpeg's Convert
    asks; Cancel on PreQuit objects (acknowledged), Discard lets
    Message_Quit come. No GTK dialogue, no Ctrl-Shift-F12 dance;
  - one copy: a second copy (TaskManager_EnumerateTasks, same task name)
    hands its start-up file to the first (Message_DataLoad, window -2,
    icon -1) and closes down, as Reel does; DataLoad to icon -1 accepted;
    a directory dropped on the icon gets "That's a directory" (as Reel).
  - API: handlers are now show, open_file, choices, quit, unsaved; new
    gdk_riscos_iconbar_set_start_file, gdk_riscos_ask; the resume and
    PreQuit-event API is gone.
- !L3afpad 0.4: Quit from the icon bar asks via the question box then
  quits; passes its start-up file to a running copy.
- Tests: l3afpad-fake 25 (menu lines and position, icon flags, PreQuit and
  Quit question boxes). Fake Wimp: Wimp_ReportError recorded and answered
  (fake_report_answer).

## !L3afpad 0.3, GTKThemeTest 0.27 (2026-10-06)
- **The icon bar** (GTK programs had no icon bar icon).
  Decided: every program gets one automatically, with hooks; a
  program stays on the icon bar when its last window closes; L3afpad
  gets a new Choices window.
  - GDK (`gdk/riscos/gdkiconbar-riscos.c`): Wimp_CreateIcon on the icon
    bar's right side, the program's sprite (`!` + program name, else
    `application`); Mouse_Click with window -2; Message_DataOpen for the
    claimed types and Message_DataLoad to the icon, both acknowledged with
    DataLoadAck; Message_DataSave to the icon answered with a DataSaveAck
    to <Wimp$Scrap>; Message_PreQuit objected to (acknowledged) when the
    program has unsaved work, and after a desktop shutdown it carries on
    with Ctrl-Shift-F12 (Wimp_ProcessKey &1FC) when the program exits;
    the Info box is a Wimp window (Name, Purpose, Author, Version), the
    Info item's submenu. DataOpen (5) added to Wimp_Initialise's list.
  - GTK (`gtk/gtkiconbar-riscos.c`, from gtk_init): Select/Adjust show
    the program's window; Menu opens Info >, Open..., Close, Choices...,
    Quit at the Style Guide's place (64 OS units left of the click, top at
    96 + its height); items it can't do are shaded. Each comes from the
    program's handlers, else its GtkApplication (activate, open, the
    "preferences" and "quit" actions; the application is held so it stays
    on the icon bar), else its own menu items found by label.
  - API (gdkriscoswimp.h): gdk_riscos_iconbar_set_handlers (show,
    open_file, open, close, choices, quit, unsaved), _set_info,
    _set_sprite, _add_filetype, _disable; RISCOS_GTK_ICONBAR=0 for none.
  - Opening another menu now closes the one that was open (its owner is
    told), so the icon bar menu and GTK's Wimp menus don't trip over each
    other.
- **!L3afpad 0.3**: starts on the icon bar (a window only when given a
  file); Select opens the window; the close icon empties the window
  (asking to save) and hides it; text files double-clicked in the Filer
  (while it's loaded), dropped on the icon or saved to it from another
  program are opened (the last as untitled); Choices... opens "L3afpad
  choices" (font, tab width, word wrap, line numbers, auto indent; Cancel
  / Set), kept in <Choices$Write>.L3afpad.Choices; Info gives the
  version; PreQuit with unsaved text asks first.
- Tests: l3afpad-fake 23 (icon, Select, the icon bar menu and Info box,
  Choices, close-to-icon-bar, DataOpen, a drop on the icon, PreQuit +
  Cancel, Quit from the icon bar); themetest-fake 38 (a program with no
  sprite gets "application"). Fake Wimp: Wimp_CreateIcon (icon bar),
  Wimp_ProcessKey's key, Mouse_Click icon handles.

## !L3afpad 0.2, GTKThemeTest 0.26 (2026-10-06)
- **Options > Font crashed !L3afpad** (the Log: "Unknown type
  PangoFontFamily specified in treemodel model", then an EMT trap).
  GtkBuilder finds types it hasn't seen by looking up `*_get_type` in the
  program with GModule, which a statically linked RISC OS program can't
  do; GTK's own types are covered by gtk_test_register_all_types, but the
  font chooser's list store names Pango types. GTK patch (gtkbuilder.c):
  on RISC OS, a table of the Pango, GdkPixbuf and GIO types builder files
  name (PangoFontFamily/Face, GAppInfo, GIcon, GFile, GMenu...).
- **Size grip** (the draggable corner at the bottom right). The
  Wimp only puts its Adjust Size icon where a window's scroll bars meet,
  and GTK windows have no Wimp scroll bars. Resizable document windows
  (not dialogue boxes) now show the desktop's own size icon sprite
  (`sicon`, from the window border sprites; a plain ridged corner if
  there isn't one) in the work area's bottom right corner; Select or
  Adjust on it starts the Wimp's own size drag (Wimp_DragBox 2), Select
  bringing the window to the front. A GTK scroll bar running into that
  corner is given a margin so it stops above (or beside) the grip, as a
  Wimp scroll bar stops at the Adjust Size icon (gtkriscostheme.c).
  New `gdk_riscos_window_get_size_grip()`. `RISCOS_GTK_SIZE_GRIP=0` turns
  it off.
- Tests: l3afpad-fake 15 (font dialogue opens and lists fonts; grip drawn,
  starts DragBox 2 without a GTK click; scroll bar ends above it; no grip
  on a dialogue). Fake Wimp has `sicon`/`psicon` tool sprites.

## !L3afpad 0.1, GTKThemeTest 0.25 (2026-10-06)
- 0.24 confirmed on the Pi (the Log: no warnings left,
  icons from sprites 25 of 25).
- **!L3afpad 0.1**: L3afpad 0.8.18.1.11 (GPL-2+; Ubuntu universe source),
  the first real GTK program ported. build/build-l3afpad.sh: no configure
  (apps/l3afpad/config.h; printing off), patches/l3afpad-*-riscos.diff:
  New empties the window (asking to save) instead of starting a second
  copy; extra dropped files ignored (no second copy); no stdin read.
  apps/l3afpad/riscos-l3afpad.c: fonts and data from the application,
  messages to <Wimp$ScrapDir>.L3afpad.Log (opened once), a RISC OS file
  name from !Run made a UnixLib one, RISCOS_GTK_DEFAULT_FILETYPE=fff.
  App: !Run (%*0: a file dropped on the application opens), !Boot,
  !Sprites (from L3afpad's icon, tools/png2sprite.py), !Help, Licence
  (GPL-2) and LicenceLGPL, DejaVu Sans Mono too.
- Found by L3afpad, fixed in the backend:
  - **Typing lost e, o and space** in a window with a menu: the keymap
    (gdkkeys-riscos.c) left translate_keyboard_state's consumed modifiers
    unset, so GTK's key hash matched menu mnemonics (Alt+E _Edit, Alt+O
    _Options...) on plain keys. Now 0.
  - **Text dropped on a GtkTextView went in twice** (GTK asks twice: the
    view's drag-drop and GTK_DEST_DEFAULT_DROP). Drop data is now given
    one request at a time from the main loop, so the second comes after
    gtk_drag_finish and gets nothing, as on X11.
  - **Menu over a multi-line text view in a window with a menu** opens the
    program's menu (as in Edit or StrongED), not GTK's Cut/Copy/Paste menu
    for the view; text fields keep theirs (gtkmenu-riscos.c, an event
    handler ahead of GTK's).
  - Save boxes: a name without an extension is the program's type if it
    sets RISCOS_GTK_DEFAULT_FILETYPE (hex), else Data.
  - RISCOS_GTK_KEY_DEBUG logs each key (code, keyval) to the Log.
- build-app.sh: copies any other files the application has (!Boot,
  !Sprites, Licence...), fills @VERSION@ in !Help, EXTRA_FONTS.
- Tests: l3afpad-fake (10: start, type, Menu gives L3afpad's menu, File >
  Save As is a Save box, drag-save as Text, saved, title, a Latin-1 text
  file dropped in once, no warnings, quit) added to build-linuxarm.sh.

## Unreleased (GTKThemeTest 0.24, 2026-10-06)
- 0.23's Pi Log: icons from sprites 25 of 25 (every Wimp sprite looked
  for was there). Two warnings remained, both fixed:
  - "GLib-GIO-WARNING: Failed to create file monitor for .../!UnixHome/
    home/.config/glib-2.0/settings/keyfile": GLib chose its keyfile
    GSettings backend (writes under UnixHome, needs a file monitor RISC
    OS hasn't got). The backend now sets GSETTINGS_BACKEND=memory when
    the program hasn't chosen one (gdkdisplay-riscos.c).
  - "Gtk-WARNING: Unknown value of _NL_TIME_WEEK_1STDAY" (GtkCalendar):
    UnixLib's nl_langinfo isn't glibc's. GTK patch (gtkcalendar.c): on
    RISC OS the week starts on the territory's first working day
    (Territory_ReadCalendarInformation; Monday in the UK, else Monday).
- themetest-fake 37 (GSettings in memory).

## Unreleased (GTKThemeTest 0.23, 2026-10-06)
- Icons (chosen: the desktop's sprites first, a shipped set for
  the rest):
  - At start-up the theme makes an icon theme "RISCOS-Wimp" of the
    desktop's own sprites for the names RISC OS has pictures for:
    directories (directory, small_dir), applications, file types
    (file_xxx / small_xxx for text, HTML, CSV, images, PDF, archives,
    fonts, data...), discs, and the error box symbols where the Wimp has
    them. The Log line says how many ("icons from sprites n of 25").
  - It inherits "RISCOS", shipped in each app's share/icons: Adwaita 3.36's
    icons (GNOME Project, LGPL-3 / CC-BY-SA 3.0) for the 199 names GTK and
    programs use (stock items, toolbar actions, dialogue symbols, the file
    chooser's), PNGs at 16-48 pixels, symbolic icons as GTK's
    .symbolic.png (no SVG loader on RISC OS). 3.2 MB, made at build time
    by build/mkicons.py from theme/icons-list.txt.
  - An empty hicolor theme is shipped too, so GTK no longer warns about a
    missing icon theme (the file chooser's "user-home-symbolic-ltr").
  - The backend's default gtk-icon-theme-name is now RISCOS.
- themetest-fake 36 (folder from the desktop's sprite, toolbar icons and
  image-missing from RISCOS, symbolic icons load). The fake Wimp pool has
  a "directory" sprite.

## Unreleased (GTKThemeTest 0.22, 2026-10-06)
- GtkFileChooserDialog (a program's own file dialogue, what most GTK
  programs use) is shown as the RISC OS Save box or Open box too. The
  dialogue stays hidden (GTK patch: its show() opens the box instead); when
  the box closes the dialogue gets its response (its own Save/Open
  button's id, or Cancel / delete), and gtk_file_chooser_get_file() and
  friends return the chosen file (GTK patch to gtk_file_chooser_get_files,
  "riscos-gtk-files"). The box takes the dialogue's title, button labels,
  current name and folder; a name that already exists there starts as its
  full name, so Save saves it again. gtk_dialog_run() and the response
  signal both work. RISCOS_GTK_NATIVE_CHOOSER=0 still gives GTK's own.
- GTKThemeTest: "Save (dialogue)..." and "Open (dialogue)..." buttons.
  edittest-fake 44 (dialogue Save box, save, Open box, cancel).

## Unreleased (GTKThemeTest 0.21, 2026-10-06)
- Theme layout checked against the Toolbox manual (riscos.com, chapter 16
  Window class gadget pictures, chapter 5 Discard/Cancel/Save), measured
  pixel by pixel. Decision: keep the theme's colours (only layout and sizes
  to follow the manual); widgets still read from the desktop's sprites.
  - number range: the field has its own border; the adjuster arrows sit
    outside it on the grey, bare (no slab), 4px to its right.
  - slider: a well with a 4px margin inside its border, the bar from the
    start to the value, no knob (bar colour unchanged, dark blue).
  - a window with a title bar but no title (GTK message dialogues) shows
    the program's name, as the Discard/Cancel/Save box does.
- Already matched: action buttons and their sizes, display fields,
  writables (52 OS units), labelled boxes, option/radio icons and scroll
  bars (the desktop's sprites), Wimp menus, the Save box (0.20).
- Noted, not changed (colours, as decided): the manual's default
  button channel is cream, labelled boxes are light grey/white, slider
  bars grey. GTK 3 paints box-shadows in list order (last on top), so the
  default button shows only its outer grey ring; left as it is.

## Unreleased (GTKThemeTest 0.20, 2026-10-06)
- 0.19's Save box shape and size were wrong (wide and short). Now
  laid out from measurements of the Toolbox manual's picture of the
  SaveAs box (1 pixel = 2 OS units): work area 155 x 148, icon 34 x 34
  centred 6 from the top, writable 26 high inset 18/17, the Selection
  option (shaded: GTK has no selection to save) 6 in, Cancel 64 x 28 and
  Save 56 x 28 (default channel round it) along the bottom, 10 below.
  Widths grow only if the desktop font needs it.

## Unreleased (GTKThemeTest 0.19, 2026-10-06)
- 0.18 works, but the Save box looked nothing like RISC OS's.
  Redone after the Toolbox SaveAs dialogue (riscos.com Toolbox manual,
  ch. 14, and its picture): file icon, the name centred under it with the
  caret at its end, Cancel and Save (default) the same width across the
  bottom; a small dialogue box with a title bar only.
- Transient like the Toolbox's: a Save box opened by a click or from a
  menu is opened as a menu (Wimp_CreateMenu with its window handle), so a
  click elsewhere closes it (Message_MenusDeleted -> cancelled). Opened
  from the keyboard it's static. The Open box is always static.
- Save with only a leaf name: the Save As module's error box ("To save,
  drag the icon to a directory display", Wimp_ReportError).
- Window furniture follows GTK: title bar unless undecorated; close icon
  unless gtk_window_set_deletable (FALSE); toggle/adjust size only if
  resizable; back icon on ordinary windows, not dialogue boxes. A Wimp
  window is made again before it's shown when that changes.
- New GDK API: gdk_riscos_window_set_transient_dbox, gdk_riscos_report_error.
- edittest-fake 40 (window flags, transient box, MenusDeleted cancel).

## Unreleased (GTKThemeTest 0.18, 2026-10-05)
- M4 starts: RISC OS Save boxes and Open boxes for GtkFileChooserNative
  (GTK patch: MODE_RISCOS in gtkfilechoosernative.c; gtk/riscos/
  gtkfilechooser-riscos.c). Save: drag the file icon (Wimp sprite
  file_xxx for the name's type, DragASprite) to a Filer window or another
  program; DataSave / DataSaveAck give the name; after the program saves,
  the file gets its type (OS_File 18) and the receiver Message_DataLoad.
  OK takes a full name, or the program's current folder plus the leaf.
  Open / Select folder: drag a file (directory) from the Filer to the box,
  or type its full name. RISCOS_GTK_NATIVE_CHOOSER=0 keeps GTK's own.
- Files dropped from the Filer on a GTK window (Message_DataLoad) reach the
  widget as a file:// URI (text/uri-list); text files also as their text.
  gdk_riscos_window_set_load_func() lets a window take dropped files
  itself.
- New GDK API (gdkriscoswimp.h): gdk_riscos_path_to_unix/_from_unix,
  gdk_riscos_save_drag_begin/_drop/_done, gdk_riscos_window_set_load_func.
- Apps ship GTK's compiled GSettings schemas (share/glib-2.0/schemas):
  GtkFileChooserNative builds GTK's own chooser too, which needs
  org.gtk.Settings.FileChooser, and GLib stops the program without it.
- GTKThemeTest: Save as..., Open... and a file drop area on the Dialogues
  page. edittest-fake: 9 new checks (35).

## Unreleased (GTKThemeTest 0.17, 2026-10-05)
- 0.16's scroll bars are correct on the Pi (tool sprites through
  the pointer table). "All sheets (mixed)" didn't change when clicked:
  GTK keeps a check button inconsistent until the program clears it, and
  themetest didn't. It now clears it on the first toggle (mixed -> on ->
  off), as a tri-state option should behave.

## Unreleased (GTKThemeTest 0.16, 2026-10-05)
- 0.15's Pi Log: Wimp_ReadSysInfo 9's block: +16 and +20 both
  &201A3058, which points to a table of addresses &2047xxxx (the sprites,
  elsewhere); +24 &234, +28 &20, +32 an address inside the block. New
  fourth way: the table of sprite pointers at +16's address (count from
  +4). Debug also prints the first table entries as sprites.
- The fake Wimp's tool block is now laid out as the Pi's (header, +16/+20
  -> table -> sprites outside the block); the suite takes that way.

## Unreleased (GTKThemeTest 0.15, 2026-10-05)
- 0.14's Pi Log: Wimp sprites 7 of 7 (pool via Wimp_BaseOfSprites;
  4bpp mode 20 without palettes), true colours right. Tool sprites still
  0: Wimp_ReadSysInfo 9's block at &20045AE0 starts 00008D90 0000005A
  0042F3A4 00438124 201A3058: size and count (90) of a sprite area, but
  first/free aren't offsets into it. Tool sprites are now found in such a
  block three ways: a plain area; by name anywhere in the block (header
  checked); or through a table of sprite pointers after the header.
  RISCOS_GTK_DEBUG names the way used, or dumps more of the block.
- The fake Wimp's tool block has the Pi's odd first/free words, so the
  suite takes the by-name path; TT_ICONS takes the plain-area path.

## Unreleased (GTKThemeTest 0.14, 2026-10-05)
- 0.13's Pi Log: "Wimp sprites 0 of 7; window border sprites 0 of 27";
  Wimp_ReadSysInfo 9 = &20045AE0 not taken as a sprite area; the Wimp
  colours came as #f0f0f0 for white.
- Wimp_ReadPalette with R2 = "TRUE" (true colours; without it the bottom
  4 bits of each component are 0, per the PRMs).
- Wimp sprites: searched in the pool's two areas (Wimp_BaseOfSprites: RAM
  part first, then ROM), Wimp_SpriteOp 24 as a fallback.
- RISCOS_GTK_DEBUG: why each Wimp sprite wasn't found or decoded, each
  sprite's format, and the first words at Wimp_ReadSysInfo 9's R0/R1.
- Fake Wimp: the sprite pool is a real sprite area (header), returned by
  Wimp_BaseOfSprites.

## Unreleased (GTKThemeTest 0.13, 2026-10-05)
- 0.12 still didn't use the RISC OS widgets on the Pi. The theme now
  always writes one line to the program's log: Wimp colours read or not,
  Wimp sprites found (of 7), window border sprites found (of 27), and
  whether the PNGs could be written (and where), to see on the Pi which
  step fails.

## Unreleased (GTKThemeTest 0.12, 2026-10-05)
- 0.11 on the Pi: GTK's scroll bars didn't follow the desktop's
  theme (RISC OS 5 is themeable). Scroll bars are now drawn with the
  Wimp's window border (tool) sprites, names from the PRMs' "Naming
  Convention": uicon/dicon/licon/ricon (and pressed p...), the wells
  (v/hwell caps and section) and sliders (v/hbar ends and middle, pressed
  while dragged), blicon in the corner. GDK: gdk_riscos_wimp_tool_sprite
  reads the tool sprite area from Wimp_ReadSysInfo 9 (not in the 2026 PRM
  text, so the area is checked: readable, sane header, an uicon in it),
  preferring the screen's resolution suffix (uicon22 at EIG 1). Decoding:
  8bpp sprites with a 16-entry (old-style) palette.
- Test data: a few RISC OS 5 (Sovereign) tool and Wimp sprites as PNGs from
  marutan/riscos-free-icons (Apache-2.0), tests/data/riscos-free-icons;
  TT_ICONS=that/Sovereign themetest-fake previews widgets in them. The
  fake Wimp has a tool sprite area (Wimp_ReadSysInfo 9); themetest-fake
  checks a scrolled window draws with it (33 checks).

## Unreleased (GTKThemeTest 0.11, 2026-10-05)
- Theming redone with the Wimp's sprites read. At start-up
  (gtk_init_check, GTK patch) gtk/riscos/gtkriscostheme.c adds a style
  provider just above the theme (GTK_STYLE_PROVIDER_PRIORITY_SETTINGS + 1:
  GtkSettings adds the theme at SETTINGS, not THEME) that redefines
  @wimp0-15 as the desktop's Wimp colours (Wimp_ReadPalette) and uses the
  Wimp sprite pool's optoff/opton, radiooff/radioon, gright (pop-up
  button) and left/right (adjusters), written as PNGs to a temporary
  directory (removed at exit). Missing sprites keep the theme's pictures;
  the mixed state keeps the theme's (RISC OS has none).
  RISCOS_GTK_WIMP_THEME=0 turns it off; RISCOS_GTK_DEBUG logs the CSS.
- GDK: gdk_riscos_wimp_palette, gdk_riscos_wimp_sprite (new public header
  gdkriscoswimp.h, gdk/riscos/gdkwimptheme-riscos.c): reads a Wimp sprite
  (Wimp_SpriteOp 24) and decodes it: 1/2/4/8 bpp with or without palette
  (Wimp colours / standard 256-colour palette), 16/32 bpp, old-style,
  1bpp and RISC OS 5 alpha masks, old numbered modes and both mode word
  forms; scaled to screen pixels by eig.
- Fake Wimp: Wimp_ReadPalette and a sprite pool in those formats.
  themetest-fake checks each format decodes, and that the theme draws in
  a changed desktop palette and with the Wimp's option/radio sprites
  (32 checks).

## Unreleased (GTKThemeTest 0.10, 2026-10-05)
- 0.9's pointers are right on the Pi; the scroll wheel did nothing. Windows
  now ask for extended scroll requests (extra window flags bit 1, window
  block +39); the wheel's Scroll_Request (+32/+36 in OS units, multiples
  of 4, y positive = up) becomes GDK scroll events at the pointer, one
  step per 64 OS units (at least one, at most 8), up/down/left/right
  (the protocol's scroll message gained left and right). Which window the
  wheel goes to is the Wimp's choice (*WimpScroll -Type).
  RISCOS_GTK_DEBUG logs each request's amounts, to tune the step on the Pi.
- Fake Wimp: Scroll_Request (script reason 10). edittest-fake scrolls the
  long list down three nudges and up one (26 checks).

## Unreleased (GTKThemeTest 0.9, 2026-10-05)
- Pointers in the RISC OS pointer colours, and the text pointer
  and caret as RISC OS has them.
- Our pointer sprites now use the desktop's pointer colours: filled with
  the lighter of pointer colours 1 and 2, outlined with the darker (read
  with OS_ReadPalette, R1 = 25), and OS_SpriteOp 36 keeps the pointer
  palette (R3 bit 5).
- The text pointer is the Wimp's own ptr_write (Wimp_SpriteOp 36, active
  point in its middle from Wimp_SpriteOp 40), ours if the Wimp hasn't one.
- GTK patch: the text caret is the RISC OS caret, an I: red stem with a bar
  2 px each side across its top and bottom (gtkstylecontext.c); GtkTextView
  redraws that much (gtktextview.c).
- Fake Wimp: OS_ReadPalette 25, Wimp_SpriteOp 40 and ptr_write.
  edittest-fake checks ptr_write, the colours, and the caret's bars (24).

## Unreleased (M3: pointer shapes; GTKThemeTest 0.8, 2026-10-05)
- Pointer shapes (new gdk/riscos/gdkpointer-riscos.c): GTK's cursor names
  map to RISC OS shapes (gdkcursor-riscos.c): I-beam (text), hand (links),
  horizontal/vertical/diagonal resize, cross-hair, move. Each is a 2bpp
  sprite with a palette made at start-up (white shape, black outline, 90
  dpi, no mask so the given active point is used), set as pointer shape 2
  with OS_SpriteOp 36. The server shows the shape of the window under the
  pointer and the normal pointer (Wimp_SpriteOp 36 "ptr_default", shape 1,
  which also restores the palette) everywhere else, after a mode change,
  and at exit.
- Fake Wimp: OS_SpriteOp 36 (user area by name; 2bpp with palette
  checked) and Wimp_SpriteOp 36. edittest-fake checks the I-beam over a
  field, the hand over a link, the normal pointer elsewhere and over
  another task's window, and pictures the pointers (22 checks).

## Unreleased (GTKThemeTest 0.7, 2026-10-05)
- Pi report on 0.6: dragging text showed a black rectangle and didn't
  always copy. The rectangle was GTK's drag icon window: GTK gives a
  popup's type hint in gdk_window_new's attributes, which the backend
  ignored, so the DND window was opened on the Wimp (unpainted) under the
  pointer; Wimp_GetPointerInfo then reported it, and the drop went to the
  icon instead of the field or other task's window. The hint is now taken
  from the attributes, and a DND window is never opened.
- Fake Wimp: Wimp_GetPointerInfo reports the frontmost window (the last
  opened), not the scripted target first, which had hidden this.
  edittest-fake checks no window of ours is under the pointer while
  dragging (18 checks).

## Unreleased (M3: text fields, the clipboard, dragging text; GTKThemeTest 0.6, 2026-10-05)
- Pi report: text fields had no Cut/Copy/Paste menu, and dragging text
  did nothing. GtkEntry/GtkTextView open their menu only after asking the
  clipboard for its TARGETS; the backend's convert_selection was a stub,
  so the answer never came (GTK gives up after 30 s). Selections now work:
  window properties are kept in memory (gdkproperty-riscos.c), a
  conversion goes to an owner in this program as a selection request, and
  the answer comes back as a selection notify.
- The RISC OS clipboard (gdktransfer-riscos.c): Copy/Cut broadcasts
  Message_ClaimEntity; another task's claim clears GTK's owner. Paste
  from another task: Message_DataRequest, DataSave, RAMFetch/RAMTransmit
  (or DataSaveAck/<Wimp$Scrap>/DataLoad). Another task pasting ours: its
  DataRequest gets DataSave, then RAM transfer or a file. Latin-1 <-> UTF-8.
- Drag and drop: between our widgets in-process (as GDK's Win32 "local"
  protocol); onto another task's window, icon bar or Filer window, the
  text is saved there with Message_DataSave; text saved into our window by
  another task (DataSave) or a text file from the Filer (DataLoad &FFF) is
  dropped into the widget under the pointer. Wimp_DragBox (dashed box)
  while dragging; GTK's drag icon window is not shown.
- GTK patch: gtk_drag_begin_internal works on a copy of the trigger event
  (without a GDK-managed drag, its own grab cancelled GtkEntry's gesture,
  which freed the event, and it was read afterwards).
- Backend: each pointer motion is handed to GLib at once (it was queued
  until a non-null Wimp event, so GTK only saw where a drag ended up).
- gtk-enable-primary-paste off: Adjust no longer pastes X's PRIMARY.
- edittest-fake (new, 17 checks): the field's menu, Copy to and Paste from
  another task, dragging text out, between fields, and in. The fake Wimp
  has Wimp_SendMessage (with a hook), queued messages from "other tasks",
  Wimp_TransferBlock and Wimp_DragBox. hellotest gives GTK's frame clock
  real time after the toggle-size request (it could fail under load).
- Groundwork for pointer shapes: GDK cursor names map to RISC OS shapes
  (not applied yet).

## Unreleased (M3: the window menu; GTKThemeTest 0.5, 2026-10-05)
- GTK programs now use menus as RISC OS does, Menu anywhere.
  A GtkMenuBar now takes no room and draws nothing (gtkmenubar.c patch);
  a Menu click in its window that no widget used opens one Wimp menu at
  the pointer (-64 OS units), titled with the program's name, with the
  menu bar's titles leading to their menus as submenus. Shortcuts,
  ticks, Adjust all as before; widgets' own context menus come first.
  RISCOS_GTK_MENUBAR (or RISCOS_GTK_MENUS) keeps GTK's menu bar.
- The hidden bar lays its items out at their natural size (clipped by its
  1px window) so GTK doesn't warn about negative content heights.
- themetest-fake: File > Save and View > Show grid (Adjust) through the
  window menu, release off the window, menu bar takes no room (25/25).

## Unreleased (GTKThemeTest 0.4, 2026-10-05)
- Pi report: the bottom of the tab area moved when Apply (the default
  button) was clicked and took focus. The theme's 4px margin on
  button.default came and went as GTK restyled the default button on
  focus, so the button row changed height by 8px. The R6 channel is now
  only a box-shadow, no margin (theme rev 3.2). themetest-fake gives the
  window the caret (Gain_Caret) so clicks focus buttons as on the Pi, and
  checks the tab area's height when Apply takes focus (23/23; 556 -> 564
  before the fix).

## Unreleased (GTKThemeTest 0.3, 2026-10-05)
- Pi report: menu bar menus showed garbled text until reopened. GTK pops
  a menu bar menu up twice (press, then release); the second time the
  Wimp menu was closed, its memory freed and a new one opened, and the
  Wimp drew from the freed block. Now the open menu is kept, and menu
  memory is freed late (the last 8 menus are kept).
- Backend: implicit grab. A button release with the pointer off our
  windows (over a Wimp menu just opened from the menu bar) was dropped,
  so GDK thought the button still held and sent the next click anywhere in
  the window to the menu bar title (which reopened its menu). Events of a
  held button now go to the window it went down in.
- Debugging on the Pi: RISCOS_GTK_MENU_DEBUG traces menus, RISCOS_GTK_DEBUG
  logs mouse buttons, both to the program's log.
- Fake Wimp: Open_Window_Request can move a window; FAKE_SLEEP;
  fake_target_window (scripted events to a chosen window, not the newest);
  fake_wimp_script_pos(). themetest-fake 22/22: Edit opened, pointer off
  the window onto the menu and released there (menu stays, text intact),
  the next click reaches Apply, the window stays where the Wimp moved it.

## Unreleased (M3: Wimp menus; GTKThemeTest 0.2, 2026-10-04)
- GtkMenus are shown as Wimp menus (`gtk/riscos/gtkmenu-riscos.c`, hooked
  into gtk_menu_popup_internal / gtk_menu_popdown and
  gtk_menu_shell_activate by the GTK patch): titles, keyboard short-cuts
  in a column (^O, F3, Shift-F3), ticks for check and radio items, shaded
  items, dotted lines for separators, submenus. Menu bar menus open below
  their title, combo boxes to the right of the field (as Toolbox
  pop-ups), context menus 64 OS units left of the pointer. The Wimp
  closes them (click elsewhere, Escape: Message_MenusDeleted); a choice
  activates the item from an idle callback; Adjust reopens the menu with
  ticks updated before the next Wimp_Poll (the backend holds its poll
  until GTK is done). RISCOS_GTK_MENUS set: GTK's own menus.
- Backend: Wimp menu API (`gdk/riscos/gdkriscosmenu.h`), Menu_Selection
  and Message_MenusDeleted, Wimp_TextOp widths, UTF-8 to Latin-1.
- Fake Wimp: menu position, closing, Wimp_TextOp 1, MenusDeleted with the
  menu pointer, FAKE_BUTTONS (Adjust), the tree closes on a choice.
- themetest-fake rewritten around real use: pop-up, File (Save), View
  (Adjust on Show grid, then closed), tabs, context menu (Info): checks
  menu contents, ticks, separators, shading, positions and the actions
  (19/19).

## Unreleased (GTKThemeTest 0.1, 2026-10-04)
- `tests/gtk/themetest.c` / !GTKThemeTest: every common GTK 3 widget in
  the RISCOS theme on four pages, a menu bar with ticks and a submenu, a
  context menu, popover, message dialogue, tooltips, info bars, calendar;
  every interaction logged. `build/build-app.sh` builds any test app
  (build-hello.sh and build-themetest.sh use it).
- `tests/gtk/themetest-fake.c` (QEMU, fake Wimp): clicks every tab, opens
  the File menu, closes it with Escape, pictures each page; checks window
  size, menu item names drawn, no GTK warnings (8/8).
- Backend: a client-side resize is confirmed with a configure event, as
  Broadway's server does. GTK freezes a mapped window's drawing until it
  arrives, so any window that changed size after opening stopped drawing.
- Backend: the screen resolution is set to 90 dpi
  (gdk_screen_set_resolution); gtk-xft-dpi alone wasn't applied, so text
  was laid out at 96 dpi. hellotest checks it (15/15).
- Theme: hover rules in menus use child selectors. GTK 3 makes a submenu
  a CSS descendant of the item it hangs from, so the highlighted menu bar
  title turned every label in its menu white on white.
- tests/gtk/riscos-freopen.c: the one-write-open wrapper, shared by the
  QEMU tests.

## Unreleased (GTKHello 0.4, 2026-10-04)
- Colours: on the Pi (TBGR desktop) red and blue were swapped:
  OS_SpriteOp doesn't convert a TRGB sprite when plotting on a TBGR screen.
  Backing sprites are now made in the screen's colour order; on TBGR
  screens cairo draws into its own buffer, copied into the sprite with R/B
  swapped before each plot. The log says which (with the sprite mode word).
- Toggle size / corner resize: GDK now takes sizes the Wimp started from
  the configure event (window size, new backing surface, relayout);
  Broadway never needed this.
- Redraws paint the part of a window the sprite doesn't cover in Wimp
  colour 1, so nothing stale shows or smears.
- Fake Wimp: `fake_sprite_plot_converts` (0 = the Pi's behaviour),
  Wimp_SetColour, OS_Plot rectangle fills. hellotest: colour order on a
  TBGR screen, toggle size relayout and painting (14/14; the old backend
  fails all three). dev-gdk.sh refreshes the fake on linuxarm.

## Unreleased (GTKHello 0.3, 2026-10-04)
- Fix: GTKHello 0.1/0.2 quit at once on the Pi with an empty log. hello.c
  freopen()ed the log for stdout and again for stderr; RISC OS allows one
  write-open per file, so the second failed and hello_main returned. Now
  the log is opened once (stderr) and dup2()ed onto stdout, and a failed
  log no longer stops the program.
- hellotest runs hello with a log as !Run does, linked with
  `-Wl,--wrap=freopen` emulating RISC OS's one-write-open rule; it checks
  the log has both streams (11/11; the old hello.c fails it).

## Unreleased (theme revision 3, 2026-10-04)
- Theme toward the RISC OS 5 default desktop (chosen: fonts and
  sizes; buttons and fields; scroll bars, menus, lists): Style Guide heights
  in OS units (buttons/writables 52 = 26px, menu entries and option rows 44
  = 22px), R6 default-button channel, Wimp-style scroll bars (colour 3 well,
  colour 1 slider, raised arrows, 20px), Wimp menus (1px black outline,
  22px entries), 23px list rows, radio icons lit from the top left, all 16
  Wimp colours. See theme/README.md.
- The backend returns the desktop's GTK settings (`gdkscreen-riscos.c`):
  RISCOS theme, DejaVu Sans 12 at 90 dpi (Homerton.Medium 12pt), no
  animations, no overlay scroll bars or dialog header bars. hello.c no
  longer sets them; hellotest checks them (10/10).
- GTKHello 0.2 (the new theme and defaults); theme/shoot.sh renders with
  the backend's settings in a private HOME.

## Unreleased (M2 started, 2026-10-04)
- GTK 3.24.41 cross-builds with a new `riscos` GDK backend
  (`patches/gtk+3.0-3.24.41-riscos.diff`: meson option, backend
  registration; print backends allowed to be empty; IM modules built in).
- `gdk/riscos/`: GTK's Broadway client code renamed, with
  `gdkriscos-server.c` implementing Broadway's server interface on the
  Wimp: Wimp windows with native furniture, TRGB sprite backing stores
  drawn into by cairo directly, GLib's poll function waiting in
  Wimp_PollIdle, clicks/releases/motion/crossings from Mouse_Click and
  pointer polling, keys with synthesised releases, caret focus, titles in
  Latin-1, open requests as configure events, close as delete.
- `tests/gtk/hellotest.c`: GTK + the backend on the fake Wimp under
  qemu-arm-aligntrap: the window draws in the RISCOS theme, a click on the
  button fires "clicked", typing reaches the entry, the check box toggles,
  the title arrives in Latin-1 (9/9).
- !GTKHello 0.1 for the Pi (`make hello`).
- `build/dev-gdk.sh`: incremental rebuild of the backend.
- riscos-crossdev 1.3 (UnixLib 5.0.3.2, static-only toolchain): the
  UnixLib overlay toolchain (`make toolchain-unixlib`) and the wrapper's
  `-static` are gone.

## M1 done (2026-10-04)
- GTKTest 0.5 on a Raspberry Pi (UnixLib 5.0.3.2-rc2): glibtest 29/29,
  rendertest 22/22 (DejaVu Sans through fontconfig, harfbuzz kerning, cairo,
  pixman, gdk-pixbuf). First text layout and draw, font loading included:
  127 ms. Results and the picture in tests/glib/results/.
- fonts.conf escapes < > & (RISC OS paths); rendertest takes the fonts.conf
  as an argument (no *Set: it GSTrans'd the path).

## Unreleased (UnixLib 5.0.3.2-rc2, 2026-10-03)
- Built against riscos-unixlib 5.0.3.2-rc2 (`make toolchain-unixlib`:
  crossdev 1.2's toolchain plus the release's libunixlib.a and limits.h).
- Dropped the workarounds UnixLib fixed: `riscos/fixincludes/limits.h`
  (LLONG_MIN) and GLib's getservbyname_r meson change.
- !GTKTest 0.3: the same tests linked with UnixLib 5.0.3.2-rc2.

## Unreleased (M1: all dependencies, 2026-10-03)
- libpng 1.6.37, libjpeg-turbo 2.1.5, FreeType 2.10.1, expat 2.2.9,
  fontconfig 2.14.1 (Warzone's patch), fribidi 1.0.13, harfbuzz 8.3.0,
  pixman 0.42.2, cairo 1.18.0, pango 1.52.1, gdk-pixbuf 2.42.10 (all loaders
  built in; patch for three bugs), ATK 2.36.0, libepoxy 1.5.10 (patch).
- `riscos/fixincludes/limits.h` (UnixLib's LLONG_MIN), `riscos/dl` (libdl).
- `TARGET=linuxarm`: the whole stack again as ARM Linux code; build-linuxarm.sh
  runs every test under qemu-arm-aligntrap.
- `tests/render/rendertest.c` (21 checks): fontconfig, pango (harfbuzz
  kerning, fribidi), cairo/pixman, gdk-pixbuf PNG/JPEG. Passes under QEMU.
- !GTKTest 0.2 replaces !GLibTest: both tests, DejaVu Sans, fonts.conf.
- build-deps.sh stops on the first failure (set -e didn't see failures
  inside "x || { ... }" blocks).

## Unreleased (M0 + M1 started, 2026-10-03)
- Repo created. Theme revision 2 imported as `theme/` (from
  RISCOS-gtk3-theme.zip, sha256 9b32281c…d11); font changed to DejaVu Sans.
- Build: riscos-crossdev 1.2 toolchain (GCC 10.2, UnixLib 5.0.3.1); build
  scripts adapted from riscos-warzone2100; static libraries installed into
  `sysroot/riscos-gtk` with no build paths compiled in.
- M1: zlib 1.3.1, libffi 3.4.6, PCRE2 10.42, a minimal libintl, GLib 2.80.0
  (four small patches) cross-built for RISC OS.
- `tests/glib/glibtest.c` (29 checks): passes under qemu-arm-aligntrap
  (arm-linux build of the same GLib); !GLibTest 0.1 built for the Pi,
  passes riscos-crossdev's checks; on the Pi: 29/29.
- `tests/fake/`: riscos-mesa's fake Wimp/screen and event harnesses, for
  the GDK backend's host tests.
