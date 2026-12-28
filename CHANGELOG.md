# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Conventional Commits](https://www.conventionalcommits.org/) and this project adheres to [Semantic Versioning](https://semver.org/).

## [0.10.0] - 2026-12-28

### 🚀 Features

- Cycle themes from the logo ([b90aa01](https://github.com/DMsuDev/Sortly/commit/b90aa0196f7886f515aa8c7144df926f83d29532))

- Add the side column with algorithms and array size ([edf6950](https://github.com/DMsuDev/Sortly/commit/edf6950082e20b3748de633266a77cdd2ac07cba))

- Leave only speed in the playback bar beside the column ([bab1c86](https://github.com/DMsuDev/Sortly/commit/bab1c869826d20572c84b22d34e9e4689d7571bf))

- Show each run's figures on its card ([871755d](https://github.com/DMsuDev/Sortly/commit/871755d0f18003acbb7823bf257a0c2b907b1c1c))

- Run the rail down the whole left edge ([2752410](https://github.com/DMsuDev/Sortly/commit/2752410a66019b7af891dee1714551c293d1ecbe))

### 🚜 Refactor

- Describe the distribution in one table ([0e1513b](https://github.com/DMsuDev/Sortly/commit/0e1513be9c0877c0963ebb6c0c2919f98ea06605))

### 🔧 Maintenance

- Let .claude ignore itself ([6800844](https://github.com/DMsuDev/Sortly/commit/6800844d5074d0b2c0e2ac01388773d09bdf7484))

  The local .claude folder has its own .gitignore, so the root rules for .claude and specs are no longer needed.

- Merge the graphify graph with its driver ([858e88e](https://github.com/DMsuDev/Sortly/commit/858e88e4f0f576bfce2de189701d8c9b82f19a6c))

## [0.9.0] - 2026-12-25

### 💥 Breaking Changes

- **ui**: Replace the side panels with a rail and floating windows ([73ec94d](https://github.com/DMsuDev/Sortly/commit/73ec94dfb6887a73853b315fcbf2d7004aaafa3f))

  The menu bar and both side panels give way to a rail of sections whose content opens in one animated floating window over the charts. On narrow or short windows the rail becomes a menu that rises from the bottom, and speed and size fold behind a button when the playback bar runs out of room.

  The comparison now follows the chosen algorithms, from one to four, and each one keeps its color. Cards show only the name, the state with its percentage and the plot.

  Preview mode and the theme switch on the logo are gone. R goes back to the start instead of rebuilding, Z opens or closes the last section and Esc closes it.

### 🚀 Features

- **core**: Add the section list, tweens and floating window geometry ([937e169](https://github.com/DMsuDev/Sortly/commit/937e1693824581ce7f5d3c44cb5f5ff1d3b61810))

  Pure functions for the new layout: the sections of the rail and the menu, an animated value that can change target halfway, where a floating window goes and which mode the playback bar uses.

- **theme**: Harmonize the palettes and add glow levels ([cb50aa5](https://github.com/DMsuDev/Sortly/commit/cb50aa5f6eebebccaa63a742ac4d8206e142bf5a))

  The five built-in themes share one color structure, with text at 4.5:1 on its surface and bars and algorithm colors at 3:1 over the plot.

  Appearance gains a glow level (subtle, medium or intense) that is separate from the theme and is not remembered between sessions.

- **ui**: Add soft shadows, glows and a labelled rail card ([217c27d](https://github.com/DMsuDev/Sortly/commit/217c27d86f849458c8126dd2d4fabebb9c1cc862))

  Buttons, windows, run cards and the playback bar get soft shadows, colored halos and hover motion, the charts are shaded and two faint lights sit behind the workspace.

  The rail is now a card apart from the window edges, with an icon over each name. Console, shortcuts and about wait behind More, and the playback bar spans the window below the rail.

  The speed and size window is two low rows, and icon buttons stay centered however narrow they are.

- **ui**: Show the results as one table ([758a46e](https://github.com/DMsuDev/Sortly/commit/758a46e3efe5ace576dd43c0081979c64c7a8684))

- **ui**: Turn the rail into a centered dock ([20a0124](https://github.com/DMsuDev/Sortly/commit/20a012421e559316b700c67bb54cce81805c4193))

### 🐛 Bug Fixes

- **web**: Send the touch position before the click ([c337394](https://github.com/DMsuDev/Sortly/commit/c337394a6ff89140ac40ac9cde0885f7d6d3a8b6))

  Emscripten's GLFW reports a touch as a mouse button event without a position, so ImGui applied each tap where the previous one had landed.

- **web**: Fit the canvas to the visible viewport ([18078ad](https://github.com/DMsuDev/Sortly/commit/18078adcc1b40756655e1fbb566917348c520a99))

  The canvas was shown at 100vh but drawn at the size of the page, so mobile browser bars stretched the image and hid the tab bar.

- **ui**: Center the icon glyphs ([47883e1](https://github.com/DMsuDev/Sortly/commit/47883e1409236e287532326247f351b513670190))

  lucide.ttf puts every glyph on the bottom-left corner of the em, and some declare a box taller than their drawing, so one offset for the whole font could not center them.

  Each icon is now moved after the atlas is built, so that what is painted sits in the middle of its slot.

- **ui**: Keep the legend visible and name the duration unit ([599f888](https://github.com/DMsuDev/Sortly/commit/599f88805e44b22ac78e3664d96831e7f932f535))

  A card scrolled half away painted its surface past the scroll area and covered the legend under it.

  Results is now the only place that shows the compute time, so its label carries the unit.

- **ui**: Size the top bar controls alike and name the fullscreen button ([20ca93a](https://github.com/DMsuDev/Sortly/commit/20ca93aea82be12f278e701b8b41d698c3324abe))

### ⚡ Performance

- **ui**: Shade the charts in integers and precompute the halos ([28fec24](https://github.com/DMsuDev/Sortly/commit/28fec2483adc86b3b65adae46d71e9aea8f591c7))

  Building a frame of four charts of 1024 elements drops from about 0.60 ms to 0.33 ms of CPU, against 0.30 ms on main.

## [0.8.0] - 2026-12-24

### 🚀 Features

- **ui**: Use larger algorithm rows and a scrollbar outside the content ([e9689b2](https://github.com/DMsuDev/Sortly/commit/e9689b28efadf99984e0920411eaff647344da14))

  Algorithm rows are taller and further apart, show the complexity and number the selected ones after their card. The side panels keep their content width when a scrollbar appears, which now sits in the right margin.

- **ui**: Move card statistics behind a button when space is short ([adc0d47](https://github.com/DMsuDev/Sortly/commit/adc0d47f4fcd3270c37e4b43584f1927ec48c29b))

  A card that cannot show the statistics column without squeezing its plot now offers a Stats button: hovering it shows them and clicking keeps them open until a click elsewhere. The row of statistics under the plot is gone.

- **ui**: Drop the numbers from the algorithm rows ([16b7e78](https://github.com/DMsuDev/Sortly/commit/16b7e7813089eabf9e7a21381e1ef1fa62777214))

  A selected row is marked by a circle filled with the color of its card, without the slot number.

- **animation**: Fade element colors between states ([cf46ddd](https://github.com/DMsuDev/Sortly/commit/cf46ddd1bdb6e21a0cd436332e01163e1efe3f38))

  Colors now ease in and out, and they travel with their bar through a swap. A highlight appears within half a playback step, and its trail shortens as the speed goes up so it does not bury the comparisons. The menu option is now called Smooth animations and also turns the fades off.

- **chart**: Add chart options with gapless bars ([915f8c0](https://github.com/DMsuDev/Sortly/commit/915f8c010a33254511122ec2276c46f12e72dc4d))

- **chart**: Add a line view with optional fill ([ad03a0e](https://github.com/DMsuDev/Sortly/commit/ad03a0e8a0197e6316f1eb970aa1c792830777bf))

- **theme**: Add heatmap colors ([5d13d69](https://github.com/DMsuDev/Sortly/commit/5d13d699e7e27662f8e2f8d6c1b447dcf6533ff9))

- **chart**: Add a heatmap view ([1f4ff0c](https://github.com/DMsuDev/Sortly/commit/1f4ff0cfb313cc521dcb8149b725d71d6ddc7e6b))

- **chart**: Add downsampling from x2 to x16 ([03df0ed](https://github.com/DMsuDev/Sortly/commit/03df0ed778c097a0fb1912d8d5878540c77139de))

  Draws one of every N values, keeping at least 16 on screen. Each drawn element is the one of its group that the algorithm used last, so activity elsewhere in the group stays visible. The algorithm and its statistics still use every value.

- **settings**: Allow arrays of up to 1024 values ([4a00bc2](https://github.com/DMsuDev/Sortly/commit/4a00bc2ffbff3f17d94b7b4d7f3b4495f11a8242))

  Counts that no longer fit in the summary table, the comparison chart or a card's statistics column are shortened to three digits. The summary table shows the full number on hover.

- **animation**: Reveal new arrays element by element ([d1bc889](https://github.com/DMsuDev/Sortly/commit/d1bc889f5e5db204a40157e0904f90e0cb4354d9))

  Each card keeps what it last showed. A new one brings its elements in one at a time, and a new array replaces the old values behind a marker with a short trail. Playing, stepping or turning smooth animations off ends it at once.

- **animation**: Grow and shrink the chart with the array size ([2c19f5a](https://github.com/DMsuDev/Sortly/commit/2c19f5a7a7ae10a5f6fd51206f19b66a8d3a7c8f))

  With more elements the pass runs left to right and widens the view. With fewer it runs right to left, taking the surplus away before replacing the rest.

- **settings**: Scale the playback speed with the array size ([de94630](https://github.com/DMsuDev/Sortly/commit/de94630d43bb0ca141950f74de026bdae58515aa))

  Above 64 values each speed runs faster in proportion, so a 1024-value bubble sort no longer takes an hour at the default speed.

- **ui**: Add shortcuts for the chart views ([820e287](https://github.com/DMsuDev/Sortly/commit/820e287b9a308450f6d576eee588532862f51c65))

  B, L and H pick bars, lines and heatmap. The View menu and the shortcuts window list them.

- **chart**: Show the color scale of the heatmap ([05e1a25](https://github.com/DMsuDev/Sortly/commit/05e1a25e32ee3c1fce1a8d8bed78c61da7885110))

  A low to high ramp follows the legend in the heatmap view, and is left out where it does not fit.

- **playback**: Jump to any step ([92a6487](https://github.com/DMsuDev/Sortly/commit/92a648799ab0b418529e12fb6c25b43be91395a4))

  RunController seeks every run to the same step and stops the shorter ones at their end, so a timeline can move the whole comparison.

- **ui**: Drive the playback from a timeline below the charts ([bdd5c83](https://github.com/DMsuDev/Sortly/commit/bdd5c836bb0e4574935a575bfa209501873d3fda))

  A draggable timeline with a finish mark per algorithm replaces the playback bar. It holds the buttons, the legend and the speed, which leave the settings column.

- **ui**: Put the timeline on one row ([807612a](https://github.com/DMsuDev/Sortly/commit/807612aa41a38bd2f49b9fffc781e97f3be74d5b))

  The buttons, the bar and the speed share a row where there is width for them. The legend moves under the title, replacing the fixed sentence, and the cards drop their own progress bar to gain height.

- **window**: Add an option to use the system's title bar ([fdebd27](https://github.com/DMsuDev/Sortly/commit/fdebd27d6c6f4dffb653c300ea4109045a3b4e4a))

  SORTLY_NATIVE_FRAME frames the main window and the tool windows with the system's title bar. Fullscreen hides it while it lasts.

### 🐛 Bug Fixes

- **ui**: Balance the header margins around the logo ([a6275bf](https://github.com/DMsuDev/Sortly/commit/a6275bfc50d2d703df90d4435671f2918562c59c))

  The clear border of logo.png added to a 20 px brand margin, so the mark sat further from the left edge than the actions sit from the right. Both sides now share one margin, in the wide and the compact header.

- **ui**: Keep card titles and states apart in narrow cards ([88d9b31](https://github.com/DMsuDev/Sortly/commit/88d9b31213dc30f6b0da76e9540268df755efd12))

  The state becomes a colored dot with a tooltip when its label does not fit beside the title, and the footer drops the step counts before they reach the Stats button.

- **layout**: Keep the full workspace on scaled displays ([f36cd5a](https://github.com/DMsuDev/Sortly/commit/f36cd5a5c075492e96d51b631f3e70e5ea0b3cc2))

  The compact view now starts at 900 instead of 1160, so the default window no longer sits at its edge on a 1920x1080 display at 125%, or below it at 150%. The settings column narrows gradually to make room, and cards go one per row when two would be too narrow for their titles.

- **ui**: Center the view selector in narrow windows ([2a99471](https://github.com/DMsuDev/Sortly/commit/2a994711e207a5ae63d7995e5bfdd660397dd1cf))

- **ui**: Fit the settings column into short windows ([ac446b6](https://github.com/DMsuDev/Sortly/commit/ac446b6853b42c99963a521e7435392ee11f129c))

  At the size the desktop app opens with, the array size slider was cut in half. The algorithm rows and separators now pack just enough for every setting to fit, and keep their size where there is room and in narrow windows.

- **ui**: Keep the array size in range and its value readable ([b87a40a](https://github.com/DMsuDev/Sortly/commit/b87a40ac008f3b2dc1d9cba8f4119a3c645248c7))

  A value typed with Ctrl+click is clamped, the slider is logarithmic, and both sliders show their value beside the title instead of under the grab.

- **settings**: Give every element its own value in large arrays ([5cb3b61](https://github.com/DMsuDev/Sortly/commit/5cb3b613af6da3269c778e9738611c545cba4b3a))

  Values went from 1 to 500, so arrays above that repeated them. The range now grows with the element count.

- **theme**: Make the high heatmap color visible in light themes ([ec5a276](https://github.com/DMsuDev/Sortly/commit/ec5a2760752ecad74c05e3af187f960075908ded))

  The light themes inherited the pale yellow of Dark, which nearly matched their background. They now ramp up to amber.

- **chart**: Draw the line from edge to edge ([fd678db](https://github.com/DMsuDev/Sortly/commit/fd678db4233ed6180ac43f046f337821230cfc7b))

  In the Lines view the axis left half a slot before the first element and after the last one, room that only bars need.

- **window**: Let the window manager do fullscreen on Linux ([8648355](https://github.com/DMsuDev/Sortly/commit/86483557185c89ef47616c3d541328d74d1097bf))

  A window moved and resized to cover the screen is still a normal one to the window manager, which may keep its gaps or ignore the position and leave it growing to one side.

- **web**: Narrow the seek step to size_t ([3a8b3f8](https://github.com/DMsuDev/Sortly/commit/3a8b3f8f0f7dede00765674cd9f3ca82e4394166))

  size_t is 32-bit on wasm32, so passing std::stoull to seekAll failed the web-dist build with -Werror,-Wshorten-64-to-32.

### 🚜 Refactor

- **animation**: Classify element states in core ([6a2c6d3](https://github.com/DMsuDev/Sortly/commit/6a2c6d3a78023b6e40128fb87e91d67acb0a676e))

  Which state each element is in now lives in libs/core, where it can be tested without a window. The plot only chooses the colors.

- **ui**: Drop the settings column packing ([b50f0ac](https://github.com/DMsuDev/Sortly/commit/b50f0ac6400af0fedb70a34f782e382c93c50d52))

  Without the pinned controls the settings fit at the default height, so the column no longer squeezes its rows. Short windows scroll.

### 🛠️ Build System

- **deps**: Update sortrace to 0.3.0, vigil to 0.12.0 and foundry to 0.9.0 ([387975d](https://github.com/DMsuDev/Sortly/commit/387975d53f40a637bf5db15b038b85318240358a))

  sortrace 0.2.0 removed SeedProvider, so SessionManager now takes the dataset seed directly and builds the same data for a given seed. Shell Sort is now listed as O(n^2), as sortrace corrected it.

### 🔧 Maintenance

- Stop running the build when only VERSION changes ([535fd28](https://github.com/DMsuDev/Sortly/commit/535fd28fd53def9d154ec2b9e313905499012f3f))

  A version bump on its own no longer builds or republishes the web demo. The release workflows still read VERSION to validate the tag.

- Fix clang-tidy warnings ([baa2e95](https://github.com/DMsuDev/Sortly/commit/baa2e95005b5b5652b8ac5a108b9cae03d7e394f))

## [0.7.0] - 2026-12-23

### 🚀 Features

- **branding**: Add vector brand sources and icon generator script ([9a007a5](https://github.com/DMsuDev/Sortly/commit/9a007a52aaab7110f46104375a7e51b07ac66263))

- **core**: Add RAII GPU texture wrapper and embedded UI textures ([315b030](https://github.com/DMsuDev/Sortly/commit/315b030193f8e473b5ac86e30c78725b94d33f08))

  Implement `ui::Texture` for decoding PNG buffers from memory into OpenGL/WebGL textures, embed `logo.png` into `Sortly::Core`, and bind texture lifecycle management to `GuiApplication` init and teardown.

- **desktop**: Configure platform icons, bundle metadata, and WM classes ([6911efe](https://github.com/DMsuDev/Sortly/commit/6911efebcb098674a428c3ac43eb479373f6bb9d))

  Embed window icons, add Windows `.rc` version/icon resources, configure macOS `.app` bundle properties, install Linux hicolor icons and `.desktop` entry, and set X11/Wayland app IDs in `Window`.

- **web**: Add SVG/ICO favicons and Apple touch icon to HTML shell ([698b524](https://github.com/DMsuDev/Sortly/commit/698b52442e55555bb8430a30bfc513b3c1ea4fad))

  Include generated multi-resolution favicons and iOS home-screen touch icon in `apps/web/public` and link them in `shell.html`.

- **theme**: Fade between theme presets ([d26ec42](https://github.com/DMsuDev/Sortly/commit/d26ec42528d2a148e09b772f1a91c715ec124eb0))

  Colors and sizes ease over 0.18 s. Automatic ImPlot colors switch at
  once. Applying a theme directly cancels a running fade.

- **controls**: Pick algorithms with colored chips ([d5a3a34](https://github.com/DMsuDev/Sortly/commit/d5a3a346b1e95d0a46ce7d79b8f13ebba775a27b))

  Replaces the checkboxes. A selected chip takes the color of its run slot,
  the same one its card and table column use.

- **input**: Press N for a new array ([54d1d8f](https://github.com/DMsuDev/Sortly/commit/54d1d8f433ade6a2b7342bbc3f11479405a25b7b))

- **ui**: Add a menu bar with View and Themes ([5638cc7](https://github.com/DMsuDev/Sortly/commit/5638cc7d79a189d4534078c725e0309759964bed))

  View holds fullscreen and smooth bar motion, which had no control before.
  Themes lists every theme, so picking one no longer means cycling the logo.
  The identity row is shorter to give the panels their height back.

- **layout**: Compute panel positions without ImGui ([db37986](https://github.com/DMsuDev/Sortly/commit/db37986f5262be101282c35febf43b2854da602f))

  Panels declare a region and sizes; solveLayout() turns the list and the window size into rectangles, so the rules are tested without a window.

- **ui**: Make the header a flat bar in two rows ([ca0a753](https://github.com/DMsuDev/Sortly/commit/ca0a753a04c906c0c1b7bdb4b99a28fba7740148))

  The menu row is shaded and holds the window buttons, flush with the corner and as tall as the row. Brand, view selector and Fullscreen sit in the row below.

- **menu**: Describe the menus as data ([748da68](https://github.com/DMsuDev/Sortly/commit/748da68227e39d76efb5928abce33da105b64df4))

  buildMenus() returns View and Themes with the command each option runs, so the same list can feed a menu bar or a compact menu button.

- **ui**: Give the menus the app's look ([c88fdba](https://github.com/DMsuDev/Sortly/commit/c88fdba80f389e0e402771a8fa180ea2ba622b68))

  The menu bar is now drawn from buildMenus(), with a rounded highlight, a bordered popup, an icon column and the shortcut of each command.

  Escape closes the open menu. ImGui only does that with keyboard navigation on, which the app leaves off.

- **preview**: Hide the side panels with Z ([d7b5cba](https://github.com/DMsuDev/Sortly/commit/d7b5cba50c6281d729f5148375772a3c0b41619f))

  Preview mode keeps the header and the charts. A one-row playback strip appears above the cards, since the column that held the buttons is gone.

  Z and View > Preview mode toggle it, and Escape leaves it. An open menu or popup takes Escape first.

- **ui**: Add a preview switch to the header ([64ca152](https://github.com/DMsuDev/Sortly/commit/64ca152a3b77d77d146dca9b3f6b8a6cf535fbd8))

  The switch sits next to Fullscreen and shows whether preview mode is on. When the header gets tight it loses its label after the caption and the long view names.

- **layout**: Show one panel at a time on narrow windows ([f13d61c](https://github.com/DMsuDev/Sortly/commit/f13d61cdc3f3251613bd4bfcbbe4a55e0a17c791))

  At 640 wide or less, or below 500 tall, every panel takes the same place and a bottom bar switches between Visualizer, Settings and Summary. The playback strip moves above the cards there, as it does in preview mode.

- **ui**: Fit the header in one row on narrow windows ([6f6f8b0](https://github.com/DMsuDev/Sortly/commit/6f6f8b0181f0a029bfc018122220d87ce396d0ad))

  The row holds the logo, the view selector as 1 to 4, a menu button and the window buttons. The button opens the same menus as the bar, as one titled list. Preview mode is left out of it, since there are no side panels to hide.

- **ui**: Stack the cards in one column on narrow windows ([1971eed](https://github.com/DMsuDev/Sortly/commit/1971eeda9f51bbb31c6ebe721b34462189b727e6))

  The cards take one column and scroll on their own, so the title, the playback strip and the legend stay put. The window can now shrink to 390 by 640.

  Below 900 wide the view selector could run into the preview switch; it now moves left when it has to.

- **platform**: Let windows leave the main window ([9deb069](https://github.com/DMsuDev/Sortly/commit/9deb06902521ecc6566fa59918277b3aff00b4c9))

  Dear ImGui can now open windows of its own outside the main one, except on Wayland. The main window only shows resize cursors while the pointer is really over it, and X11 windows get the Sortly icon.

- **ui**: Add a tool window with the app's own header ([a20f9fb](https://github.com/DMsuDev/Sortly/commit/a20f9fbd2762e1052e0b30835bb06d4763d59909))

  A tool window lives in an OS window of its own where the platform allows it, and floats inside the main one elsewhere. Its header shows the logo, the title, minimize and close, and reuses the button the main header draws.

- **console**: Show the log in its own window ([d6022ed](https://github.com/DMsuDev/Sortly/commit/d6022eda71abe1a8433f2f47eaaf7bc5691766b9))

  Ctrl+` opens it. It keeps the last 1000 lines with their time and level, filters by level and follows new lines unless you scroll up. While the main window is minimized the console stays on screen and keeps updating, with playback paused.

- **ui**: Add settings, shortcuts and about windows ([1a5b165](https://github.com/DMsuDev/Sortly/commit/1a5b1658a044b0a7aa380b78bf44e557a2376a3b))

  Ctrl+, opens the settings: speed, smooth bar motion and theme. The shortcuts window lists keyBindings(), so a new shortcut shows up there on its own; each one now says what it does. About shows the version, system and graphics driver.

- **menu**: Add Tools and Help ([74ea8a2](https://github.com/DMsuDev/Sortly/commit/74ea8a28b7328814f486d1a954ef6b7d309332b0))

  Tools opens the integrated console and the settings; Help opens the keyboard shortcuts and About. Dev Tools is listed but disabled, with "Work in progress" as its tooltip.

- **layout**: Use the compact view up to tablet widths ([0b95832](https://github.com/DMsuDev/Sortly/commit/0b958326f2458c5449cc4e23672930924c38b974))

  Up to 1160 wide the window shows one panel at a time, so the cards no longer give up height to the summary. Cards sit two per row when both stay readable and scroll instead of being clipped. The title makes room and the legend joins the playback buttons when it fits.

- **preview**: Give the charts the window under a one-row header ([58bb2fa](https://github.com/DMsuDev/Sortly/commit/58bb2faf3390069c7a7a7dc235aae3f6d5970621))

  Preview works at any size now. The header shrinks to one row with the switch and the menu button, and the title and tab bar go.

- **theme**: Report why a theme cannot be added ([d646288](https://github.com/DMsuDev/Sortly/commit/d6462884d51d0a73b07256a937191b1506990d88))

  importTheme() parses the file once, returns the theme's name or the reason it was turned down, and can keep a copy in a folder. Built-in themes cannot be replaced, and a missing or circular base is caught before the theme reaches the menu.

- **platform**: Pick a theme file ([ca8e65c](https://github.com/DMsuDev/Sortly/commit/ca8e65c63a67fdeba4ef0b0e564d25b5a55e13f8))

  Desktop opens the system's file dialog (GetOpenFileNameW on Windows, osascript on macOS, zenity or kdialog on Linux) and the web build uses the browser's file picker. Desktop also names the user folder where imported themes are kept.

- **theme**: Import themes and keep them ([f5f2418](https://github.com/DMsuDev/Sortly/commit/f5f24186189df957cda4bd7f6a9066d951eed3fc))

  Themes > Import theme, also in the settings, asks for a .json file, applies it and adds it to the menu. Desktop keeps a copy in the user's themes folder and loads it on the next start; on the web it lasts until the page reloads. A notice under the header says what happened.

- **ui**: Use a 1 to 100 speed scale ([df78b31](https://github.com/DMsuDev/Sortly/commit/df78b313d42ef89875303c62cf361acf95e220b0))

  Replaces the 0.25x to 64x multiplier with the scale of the sortrace web demo: about 8 steps per second at 1, about 10,000 at 100, starting at 45.

### 🐛 Bug Fixes

- **cards**: Increase kGlowRings to improve cornerGlow resolution ([cd8eebe](https://github.com/DMsuDev/Sortly/commit/cd8eebe808833175e90e3b4021fe34ca602968a2))

- **system**: Convert paths to UTF-8 before logging or loading them ([26e5704](https://github.com/DMsuDev/Sortly/commit/26e5704954450aa8fefbb2b1503ba7bc3763bb20))

- **summary**: Draw chart grid lines with the theme border color ([c0669f2](https://github.com/DMsuDev/Sortly/commit/c0669f23567a70280a14935fc51b5c3a1d8574b1))

  The hard-coded translucent white was invisible on light themes.

- **animation**: Settle bars within the step they move in ([c776af2](https://github.com/DMsuDev/Sortly/commit/c776af2c4faf49fef874b43352b5da4d7ca329dd))

  The 0.45 step fraction was used as the easing time constant, so a bar
  still had 11 % of its move left when the next step began.

- **input**: Require exact modifiers for keyboard shortcuts ([18f9c03](https://github.com/DMsuDev/Sortly/commit/18f9c038c05491019e827432b9c78ce8945effa4))

  Ctrl+R rebuilt the runs and Ctrl+Space toggled playback. Keys now live in
  one table that input and tooltips share.

- **core**: Handle every command in applyRunCommand ([74569ca](https://github.com/DMsuDev/Sortly/commit/74569caa173f3e5c6668373acec9fc83f58239b5))

  Six commands added with the tool windows and theme import had no case. GCC and Clang treat that as an error under strict warnings, so the web distribution build did not compile.

- **ui**: Center the compact menu icon ([787ff09](https://github.com/DMsuDev/Sortly/commit/787ff090254c16a41c8b7f7ec6f175812ca72692))

  The theme's frame padding left less room than the icon needs, so ImGui pushed it to the right. The icon is now drawn centered over an empty button.

### 🚜 Refactor

- **ui**: Render brand logo texture with smooth hover scale in TopBarPanel ([5a2fe0b](https://github.com/DMsuDev/Sortly/commit/5a2fe0be97d663582c8c17ed2aba65b526c050ef))

  Replace the placeholder glyph badge with the embedded brand logo, adding frame-rate independent exponential hover scaling and alpha highlighting, while organizing TopBarPanel layout constants and helpers.

- **theme**: Apply theme values through a single snapshot ([23937bd](https://github.com/DMsuDev/Sortly/commit/23937bdeafcb50ed0b3e869a17a05baa392e7642))

  Restoring the native style, registering handlers and exporting now share
  capture() and apply().

- **animation**: Ask the playback which bars are settled ([2c4c6c0](https://github.com/DMsuDev/Sortly/commit/2c4c6c0b1608933af3f7cf72ae54fbe8a1abc4b4))

  RunVisuals rebuilt the same per-slot table that sortrace's Playback already
  keeps behind isSettled().

- **app**: Run every action through one command queue ([9dc11f5](https://github.com/DMsuDev/Sortly/commit/9dc11f5e9abc1aabc5121079de263c34ec6f3e13))

  Buttons and keys post an AppCommand and GuiApplication runs it at the start
  of the next frame. Panels now get a const RunController, so they cannot
  change the runs behind its back.

- **layout**: Place panels from a declared list ([fe82cdb](https://github.com/DMsuDev/Sortly/commit/fe82cdbc88d2dd7ed729b302f20148e3f6c97dc1))

  Each panel is added with its region and sizes; panels no longer say where they go. The summary moves under the cards below 1100 px, the minimum window width drops to 900, and the header trims the caption and the view labels before they overlap. A resize from a corner no longer presses the window button under it.

- **model**: Move formatCount out of the UI kit ([da2acfa](https://github.com/DMsuDev/Sortly/commit/da2acfa3fa0992ce92e5b6c6d10314b02292f2ba))

  Metric formatting is logic and needed only this function from the drawing helpers. It now sits in Model/Format.hpp, so the core can be built without ImGui.

- **ui**: Share one ImGui backend between desktop and web ([071448c](https://github.com/DMsuDev/Sortly/commit/071448c9fa41b43a8e018a55b682253f152045ec))

  Both apps had a near copy of the same class. It now lives in Sortly::Ui, and the GLSL version, the windows that can leave the main one and the window icon are passed in as options.

- **ui**: Remove the redundant settings window ([7b12343](https://github.com/DMsuDev/Sortly/commit/7b12343f51cdd1e3405332cc58b43b2fb0d02e25))

  Its speed, smooth motion and theme controls are already in the side panel and the View and Themes menus. The menu option and the Ctrl+, shortcut go with it.

### 🛠️ Build System

- **deps**: Vendor stb_image v2.34 for in-memory image decoding ([c1230d6](https://github.com/DMsuDev/Sortly/commit/c1230d66e8784a853c2b595869796b02ccf1f40c))

  Add single-header stb_image library and isolate its implementation in a dedicated static target (`Sortly::StbImage`) so strict compiler warnings on core targets do not affect third-party code.

- **cmake**: Add binary and text asset embedding helpers ([c2a6811](https://github.com/DMsuDev/Sortly/commit/c2a68110f4bb42cf2243bf81fd66ea03948f2432))

- **pre-commit**: Reorganize hook config and fix yamlfmt corruption ([bc55339](https://github.com/DMsuDev/Sortly/commit/bc55339e4d93614b1e321d834cec1433cd0a1509))

- **imgui**: Switch to the docking variant of 1.91.9b ([25423ec](https://github.com/DMsuDev/Sortly/commit/25423ec7b7725ea4a41158fdb0b28a3b4cb1fc9c))

  Only the docking variant can move windows outside the main one, which the console and settings windows need.

  The library files come unmodified from the official v1.91.9b-docking tag.

- Move the interface into Sortly::Ui ([4881ba0](https://github.com/DMsuDev/Sortly/commit/4881ba096cfdc9c52a630ecce7cdfd306b62819b))

- Flag unhandled enum values on MSVC ([0e86141](https://github.com/DMsuDev/Sortly/commit/0e86141fc9a9c776d0c6039e9a049c87728d763b))

  /W4 leaves C4062 off, so a missing switch case passed on Windows and broke only the GCC and Clang builds.

### 🔧 Maintenance

- **gitignore**: Ignore local AI tool files ([7ff62da](https://github.com/DMsuDev/Sortly/commit/7ff62da1884e7247422cc29885d00dcf1b82a311))

- Split the tests by library ([ff0fa45](https://github.com/DMsuDev/Sortly/commit/ff0fa45a7e10d075a864c9585db10f4403a91e9b))

  SortlyCoreTests links only Sortly::Core, so a logic test that reaches ImGui no longer compiles. Interface tests live in SortlyUiTests.

- Build and test with the ci presets ([34f2159](https://github.com/DMsuDev/Sortly/commit/34f2159aaf87ba7dcd834c8d1e30b03837c429d6))

  CI compiled without warnings as errors, so strict failures reached main unnoticed. Linux now builds with Clang 19 and clang-tidy and with GCC, Windows uses windows-vs-ci, and the web job builds the distribution preset that gets published.

- Publish the web only after the tests pass ([b3197ae](https://github.com/DMsuDev/Sortly/commit/b3197aee0e1d50fae0793af853e44c13103120ec))

  deploy-web.yml published every push to main on its own, whatever the tests said. Publishing is now the last job of the build workflow and needs every build and test job to succeed.

## [0.6.0] - 2026-12-11

### 🚀 Features

- **gui**: Add global playback shortcuts and migrate to Vigil 0.9.0 ([e0da3be](https://github.com/DMsuDev/Sortly/commit/e0da3becf9cd17ded248e68c7905ad41ddaeb739))

  - Update `LogSystem::Init` to use the unified `Main` logger configuration and register `LogSystem::Shutdown()` via scope guard on exit.
  - Adjust default console log level based on debug/release build configuration.
  - Add global keyboard shortcuts for play/pause (`Space`), step navigation (`Left`/`Right`), and reset (`R`).
  - Clean up `GuiApplication` headers and normalize public method naming to `run()`.

- **theme**: Embed built-in themes at compile time and add new palettes ([36b1f1d](https://github.com/DMsuDev/Sortly/commit/36b1f1dba058ad5704fc174f976f9548234de02b))

  Generate a C++ header with all built-in theme JSONs during CMake configuration so themes work out of the box without filesystem lookups.

  - Add Nord Dark, Nord Light, and Sage Light themes, and refine Light theme contrast

- **web**: Implement Emscripten WebAssembly frontend and local dev server ([a66a045](https://github.com/DMsuDev/Sortly/commit/a66a0452367197a5b7fc8abadd596bc89fe77e89))

  Add the apps/web target using GLFW, OpenGL ES 3 / WebGL2, and Dear ImGui, along with a custom loading screen and local server helper.

  - Implement WebWindow and WebImGuiBackend with DPR scaling and canvas resize sync
  - Add HTML shell with animated node canvas and progress bar during WASM initialization
  - Add scripts/serve_web.bat to serve builds locally via emrun

### 🐛 Bug Fixes

- **ci**: Match executable casing in release workflow ([a2ace2d](https://github.com/DMsuDev/Sortly/commit/a2ace2d8a0424f7bb9d36a096a12821c1db4e07d))

  - Update binary filename in publish-release.yml to match the Sortly output target

- **desktop**: Prevent Windows exclusive fullscreen flicker and improve window logs ([b96f757](https://github.com/DMsuDev/Sortly/commit/b96f757d1249d50d36701b9f2ae4acbc6989a3ac))

  - Add 1px height offset on Windows borderless fullscreen to avoid DWM exclusive mode switch
  - Sync only runtime fonts during post-build and create an empty user themes directory
  - Refine window resize and state change log levels

- **cmake**: Disable missing-field-initializers warning on GCC ([0332f12](https://github.com/DMsuDev/Sortly/commit/0332f12f7468234d18502ec572b6718124383ed1))

### 🚜 Refactor

- **build**: Extract SortlyCore into libs/core ([45af3fb](https://github.com/DMsuDev/Sortly/commit/45af3fbef34374b3d4da0037ce219168db133e0d))

  - Move platform-agnostic code from apps/gui to libs/core and update include paths to Sortly/*
  - Move desktop entry point and platform backend to apps/desktop

- **ui**: Split UiKit into modular headers under Sortly/Kit ([1bacb67](https://github.com/DMsuDev/Sortly/commit/1bacb6787ad7b68b63b88f8bdf850939c8a3a299))

  - Separate UiKit into Buttons, Cards, Overlay, Scoped, and Text modules with an umbrella Kit.hpp
  - Update widgets and panels to include only the specific kit headers they use

- **core**: Decouple main loop into per-frame ticks for event-driven platforms ([4ca1c30](https://github.com/DMsuDev/Sortly/commit/4ca1c304829d9760183cc44f612822e94d861e28))

  Split the blocking application loop into init(), tickFrame(), and teardown() so browser platforms can drive rendering via requestAnimationFrame.

  - Add Platform::canToggleFullscreen() to hide fullscreen controls on Web
  - Skip custom resize border insets when using native frames or maximized windows

- **web**: Bundle coi-serviceworker locally and simplify deploy ([1c899f7](https://github.com/DMsuDev/Sortly/commit/1c899f7adda76bdfab1c1192abba02deb5b1a204))

  Ship coi-serviceworker.min.js inside apps/web/public/ so static builds are self-contained without external fetches at CI runtime.

  - Load coi-serviceworker.min.js directly in apps/web/shell.html
  - Remove curl fetch and sed HTML injection from deploy-web.yml

### ⚡ Performance

- **ui**: Optimize cornerGlow lookup and adopt string_view in Kit ([19160b0](https://github.com/DMsuDev/Sortly/commit/19160b0d091af25dfdd357445615cc0ef889fd5f))

  - Precompute trigonometric and fade tables for cornerGlow to avoid per-frame math
  - Use std::string_view across Text, Cards, Overlay, and Buttons APIs and add hand cursor feedback to pillButton

### 🛠️ Build System

- **cmake**: Isolate third-party dependency scopes and modernize target aliases ([3f8d014](https://github.com/DMsuDev/Sortly/commit/3f8d014865bad5626aaab0696f789d24c4c4514d))

  - Wrap dependency configurations in `block(SCOPE_FOR VARIABLES POLICIES)` with `CMP0077` enabled instead of polluting the CMake cache with `CACHE ... FORCE`.
  - Add `SYSTEM` and `EXCLUDE_FROM_ALL` to third-party subdirectories and `FetchContent` declarations to prevent unnecessary target builds and suppress external compiler warnings.
  - Replace redundant `Sortly::Vigil` and `Sortly::Foundry` wrapper aliases with upstream `vigil::vigil` and `Foundry::Foundry` targets, and define `glfw::glfw` and `nlohmann_json::nlohmann_json` aliases directly.

- **gui**: Unify cross-platform entry point and deduplicate target policies ([e597904](https://github.com/DMsuDev/Sortly/commit/e597904d1e0d20645e17c2bbcebbe5b8c50a897f))

  - Replace platform-specific `WinMain` boilerplate with a unified `main()` entry point using `/ENTRY:mainCRTStartup` on Windows GUI builds.
  - Consolidate compiler, platform, warning, and dead-code stripping helpers into a single target loop.
  - Rename the output executable from `sortly` to `Sortly` and use `copy_directory_if_different` for runtime assets.

- **gui**: Split application logic from platform backend library ([e51ec90](https://github.com/DMsuDev/Sortly/commit/e51ec90c7c9ac8b78966a1860c2889107cddf93d))

  - Separate `SortlyGuiLib` into `Sortly::App` (platform-agnostic application logic, models, and ImGui panels) and `Sortly::Platform` (desktop/web windowing and OS integration) to prepare for future WebAssembly builds and keep unit tests decoupled from native windowing dependencies.
  - Isolate `glfw::glfw` and `ntdll` linkage to the desktop platform target.

- **cmake**: Add Emscripten support and multi-platform presets ([b2f05b3](https://github.com/DMsuDev/Sortly/commit/b2f05b372e53c3655317809d5c633f99c4dc90b3))

  Reorganize CMake presets into composable configuration and platform profiles for Windows, Linux, macOS, and WebAssembly.

  - Add SORTLY_ENABLE_EMSCRIPTEN option with toolchain and flag guards
  - Configure Emscripten pthread/exception runtime flags and built-in GLFW/WebGL2 ports
  - Silence missing designated field initializer warnings on Clang

### 🔧 Maintenance

- **vigil**: Update subproject commit to c2672db ([cee2f2f](https://github.com/DMsuDev/Sortly/commit/cee2f2f56efe0a9c94dbf47533b5d8caf3b7bc7c))

- **cmake**: Remove `FindGLFW` module and disable C++20 modules option ([a23a2a2](https://github.com/DMsuDev/Sortly/commit/a23a2a21f5afdf2472e28d776b2a927543bebfd2))

- **core**: Add initial unit test suite for settings, comparison, and bar motion ([c389c7a](https://github.com/DMsuDev/Sortly/commit/c389c7a9364c43906e6b60cb7cec9f584139a87e))

  - Register the `tests/` subdirectory in the root `CMakeLists.txt` when `SORTLY_ENABLE_UNIT_TESTS` is enabled and link `SortlyTests` against `Sortly::GuiCore`.
  - Add unit tests covering `RunSettings` view and selection constraints, `RunComparison` metric winner and tie detection, and `BarMotion` swap interpolation and reset behavior.

- **third_party**: Bump foundry to v0.7.2 and vigil to v0.11.0 ([cdc2645](https://github.com/DMsuDev/Sortly/commit/cdc26459aeeeebed7ce2d1d3a4cb868e0e92f6ec))

- **licenses**: Fix double .txt extension in JetBrainsMono license filename ([e3d882f](https://github.com/DMsuDev/Sortly/commit/e3d882f33bd9dd47c7bec319a00fadc02320ee97))

- **assets**: Update JetBrainsMono license file formatting ([06442f0](https://github.com/DMsuDev/Sortly/commit/06442f04ad7f92f91bed6f48700facebe342dbdc))

- **lint**: Update pre-commit paths and markdownlint rules ([f349ceb](https://github.com/DMsuDev/Sortly/commit/f349ceb9ce600141bbed8e6793858e428372e4e5))

  Align codespell file patterns with the current directory structure and allow <sub> and <i> HTML elements in Markdown.

  - Update codespell paths to cover apps/, libs/, tests/, and scripts/
  - Ignore emrun and emsdk terms in codespell checks
  - Allow sub and i tags under MD033 for README captions

- **workflows**: Add GitHub Pages deployment and migrate CI to CMake presets ([d37be2f](https://github.com/DMsuDev/Sortly/commit/d37be2f0eabe534c4b816afc1d845262338ffd8e))

  Refactor build and release pipelines to use CMake presets and add automated WebAssembly deployment to GitHub Pages.

  - Add deploy-web.yml to build the Emscripten bundle with COOP/COEP service worker and deploy to GitHub Pages
  - Update sortly-build.yml and publish-release.yml to build desktop and WebAssembly targets via CMake presets
  - Optimize apt-get installations with --no-install-recommends across workflows

- **release**: Pin ubuntu-24.04 runner and add portable x86-64 flags ([bf8b61b](https://github.com/DMsuDev/Sortly/commit/bf8b61b93fca9e5b532712db259c0d125679acc5))

  Pin Linux runners to ubuntu-24.04 to control the baseline glibc version and pass -march=x86-64 -mtune=generic to ensure released Linux binaries remain portable across older x86-64 CPUs.

## [0.5.0] - 2026-12-03

### 🚀 Features

- **submodules**: Add `sortrace` submodule ([cd4a3a2](https://github.com/DMsuDev/Sortly/commit/cd4a3a2803a458096f505a1a174d4629fff62a6c))

- **logging**: Add vigil log sink for session management ([2cc53ed](https://github.com/DMsuDev/Sortly/commit/2cc53ed63dcf5566d628d3d5a61f36e2d3a61864))

- **cmake**: Add version and debug definitions for SortlyGuiLib ([904b11c](https://github.com/DMsuDev/Sortly/commit/904b11c1103a48ac2bbb2025fe524a7c85b9b31d))

- **cmake**: Add sortly_configure_platform function for OS-specific target definitions ([1f0f3ab](https://github.com/DMsuDev/Sortly/commit/1f0f3abd7de0aac1bc20fbf73bb5b9665e24d13f))

- **cmake**: Update SortlyGuiLib dependencies and add platform configuration for Windows ([ab70999](https://github.com/DMsuDev/Sortly/commit/ab70999f5a5ce8ca9e8ab76f6fa26093ce548d9e))

- **system**: Implement global scale management and system information retrieval ([d65f01b](https://github.com/DMsuDev/Sortly/commit/d65f01b1d143e74c2a90470a04467fe023c0591f))

- **Window**: Enhance window management with improved scaling and geometry handling ([b73c5ae](https://github.com/DMsuDev/Sortly/commit/b73c5aeb41ef475977af56ebdbd23fd69ef08670))

- **fonts**: Implement FontManager and FontRegistry for font handling and registration ([33251ae](https://github.com/DMsuDev/Sortly/commit/33251ae98271435160323b1716b91c0166435512))

- **theme**: Enhance ThemeManager with JSON theme handling and style management ([e6f2047](https://github.com/DMsuDev/Sortly/commit/e6f2047a34514a8be498860d8fb48a4fef53e113))

- **theme**: Implement theme handler registration and update theme JSON files ([8545d5c](https://github.com/DMsuDev/Sortly/commit/8545d5ce4a99087da22a1d0988831ca0201d6aa6))

  - Updated `UiTheme.hpp` to remove global scale variable and related functions.
  - Move UiTheme.hpp/cpp into the theme module.

- **palette**: Introduce centralized color palette ([51ef881](https://github.com/DMsuDev/Sortly/commit/51ef881a89d8eb99ea769c15b63f83072a180067))

  - Move the color definitions from UiTheme.hpp into a separate Palette API, centralizing color defaults and access.
  - Update theme handling and UI components to use the new palette API for color retrieval and modification.

- **cmake**: Add CMake presets for Visual Studio and Ninja builds ([0f79f1b](https://github.com/DMsuDev/Sortly/commit/0f79f1b40b60a32f2545c807e29542fe79f94ed2))

- **metrics**: Implement metrics and run comparison logic ([09e7f44](https://github.com/DMsuDev/Sortly/commit/09e7f44095dcb5da43d89099c78acc8bdb81661d))

  - Move `ui::formatMetric` definition into `Metric.hpp` and removed `RunMetrics.hpp`

### 🐛 Bug Fixes

- **gui**: Pin dataset size to the requested count ([80cafd0](https://github.com/DMsuDev/Sortly/commit/80cafd037701725640f2bffed97e7d24bcca3b6a))

- **gui**: Resolve pill button width mismatch and guard empty text views ([e051d30](https://github.com/DMsuDev/Sortly/commit/e051d30bc75f0442080830ecb054bfa8d0b7928a))

  Ensure pillButtonWidth measures the actual rendered icon glyph instead of relying on a hardcoded box size, preventing text clipping or misalignment. Additionally, guard text-drawing helpers against empty std::string_view instances whose null data pointers can trigger undefined behavior in ImGui.

  - Pass icon glyph to `pillButtonWidth()` and update its caller in `TopBarPanel`
  - Early-return on empty `std::string_view` in `rightAlignedText()` and `rightAlignedOnLine()`
  - Switch `statCard()` value parameter to `std::string_view` to avoid per-frame allocations

### 🚜 Refactor

- Remove sorting library and link to sortrace instead ([11b6976](https://github.com/DMsuDev/Sortly/commit/11b69760cc431d319f5a910e1225190bf931db43))

- **backend**: Adopt sortrace as the sorting backend ([1a6c3d4](https://github.com/DMsuDev/Sortly/commit/1a6c3d4fd070ff24d3e90433096b1847ffcb3cf6))

- **cmake**: Remove version header generation and associated library ([5e79ae9](https://github.com/DMsuDev/Sortly/commit/5e79ae9a9dedff1bdf471cb66811e1ed42ae39f2))

- **gui**: Simplify ImGuiLayer initialization and rescaling ([5043045](https://github.com/DMsuDev/Sortly/commit/50430453c28d79a4cf209a5d87fad58ea8f8f628))

- **theme**: Remove redundant theme handlers header ([9d323ae](https://github.com/DMsuDev/Sortly/commit/9d323aec8705ec9f0e61d5f983ac2ddf4a26e61b))

- **gui**: Update include directives and replace vigil headers with logging system ([4368a63](https://github.com/DMsuDev/Sortly/commit/4368a63a08b0a61f66d33090f51778b0b9a8777d))

- **gui**: Move `BarMotion` header into `Animation` folder ([1b7ca32](https://github.com/DMsuDev/Sortly/commit/1b7ca32e62cc8aa472c016a2375f78d2cd3f92d1))

- **gui**: Separate run state from visualization logic ([96839e6](https://github.com/DMsuDev/Sortly/commit/96839e6172af58c134322bef9575bdcb0d2fec99))

  - Extract run data and execution status into a dedicated `Run` model.
  - Introduce `RunError` to replace string-based error handling with typed error states.
  - Move bar motion, settled positions, and completion sweep into `RunVisuals`.
  - Manage visual state independently for each session.
  - Update `GuiApplication`, `UiContext`, and visualization widgets to use the new structure.
  - Simplify `RunController` by keeping playback and computation responsibilities separate from rendering animations.

- **app**: Simplify application lifecycle management ([76a22c5](https://github.com/DMsuDev/Sortly/commit/76a22c5d8ab4c1316237471a7f37e8b2f599b99a))

  - Remove the generic `Application` base class and integrate its lifecycle management into `GuiApplication`.
  - Move logging initialization and crash handler setup into `GuiApplication::Run()`.
  - Replace inherited lifecycle callbacks with dedicated `init()`, `loop()`, and `teardown()` methods.
  - Preserve exception handling and scope-based resource cleanup.

- **gui**: Split system platform backend and modernize scaling utilities ([100f433](https://github.com/DMsuDev/Sortly/commit/100f433f7c2bde9de8ab708648502543f7be15e7))

  - Separate platform-specific queries into `DesktopSystem.cpp` and shared state into `SystemCommon.cpp`
  - Remove global `using namespace` from `System.hpp` and clamp scale values to prevent invalid states
  - Add C++23 constrained `scaled`/`scaledPx` helpers and `_px` literal in `Scaling.hpp`

- **gui**: Decouple theme from sortrace and modernize array plot widget ([405d7e9](https://github.com/DMsuDev/Sortly/commit/405d7e9cb64adc1bc3e5dd0ddb4376119ea27472))

  Separate domain-specific operation coloring from the generic theme layer so UiTheme can be reused independently of the sorting engine. At the same time, simplify the ArrayPlot public API to resolve playback state internally instead of requiring callers to unpack highlight fields manually.

  - Move `operationColor()` from `UiTheme` into `ArrayPlot`
  - Rename `drawArrayPlot` to `arrayPlot` using `SortValue`, `ArrayPlotState`, and `ArrayPlotStyle`
  - Update `RunCard` to pass `ArrayPlotState` directly and use RAII style guards

- **gui**: Centralize hardcoded button colors in palette ([96921cc](https://github.com/DMsuDev/Sortly/commit/96921cc1350e856c03e5251271dd2c57c8effd02))

  - Add `ButtonPrimary*` and `Close*` semantic tokens to `Palette`
  - Replace hardcoded `ImVec4` colors in `UiKit` and `TopBarPanel` with palette lookups

- **gui**: Adopt C++23 std::to_underlying and std::format, fix missing header ([7b63868](https://github.com/DMsuDev/Sortly/commit/7b63868f19ec475aa8edcdb3ec6602b716377dc9))

  - Use `std::to_underlying` for enum indexing in `Metric.cpp`
  - Replace string concatenation with `std::format` in `VisualizationPanel`
  - Explicitly include and qualify `foundry::types::SemanticVersion` in `Window.cpp`

- **gui**: Introduce platform abstraction layer and consolidate desktop backend ([be7b950](https://github.com/DMsuDev/Sortly/commit/be7b950f0e261b165d76cf19e9af807d777a56e1))

  - Add `Platform.hpp` interface and unify GLFW/ImGui/OS queries into `platform/desktop/DesktopBackend.cpp`
  - Move internal `Window` and `ImGuiLayer` headers/sources into `src/platform/desktop/`
  - Decouple `GuiApplication` and `TopBarPanel` from direct `Window` and `ImGuiLayer` dependencies

- **gui**: Rename ImGuiLayer to ImGuiBackend ([dfa5db5](https://github.com/DMsuDev/Sortly/commit/dfa5db55cc5a5ad23cb51d07030f0fa5b0cf72dc))

### ⚡ Performance

- **gui**: Eliminate per-frame allocations and clean up minor issues ([2d86e43](https://github.com/DMsuDev/Sortly/commit/2d86e431e9b53967f68d811f10eba8617e607591))

  - Format algorithm checkbox labels into a stack buffer in `ControlsPanel`
  - Defer `std::random_device` seed generation to `RunSettings` constructor
  - Safely unwrap `findWinner()` optional in `SummaryPanel`
  - Add missing `<string>` include in `Metric.hpp`, deduplicate icon codepoint, and remove unused constant

### 🛠️ Build System

- Remove `sorting` library and related files ([438d050](https://github.com/DMsuDev/Sortly/commit/438d05005492008d9dbf3e85a415e96358433ca6))

- **cmake**: Integrate sortrace submodule and configure build options ([22c4467](https://github.com/DMsuDev/Sortly/commit/22c4467cb986b94558b32974fcf75f70678be368))

- **cmake**: Add clang-tidy configuration and CMake integration ([2aecce1](https://github.com/DMsuDev/Sortly/commit/2aecce11ab8d88a5a49b4b8e8d3200aac6098587))

  - .clang-tidy with curated checks (bugprone, modernize, readability, etc.)
  - WarningsAsErrors for critical diagnostics only
  - SORTLY_ENABLE_CLANG_TIDY CMake option (default OFF)
  - MSVC: pass --extra-arg=/EHsc for try/throw support

### 🔧 Maintenance

- **main**: Update Windows preprocessor directive to use OS_WINDOWS ([16598e2](https://github.com/DMsuDev/Sortly/commit/16598e29d1cc3095488a7be5925256cd4ac9819d))

- **Application**: Update version logging to use System::getSortlyVersion ([2a49feb](https://github.com/DMsuDev/Sortly/commit/2a49feb58cff70d7adfdd20b8df821423adc6d99))

- Update CHANGELOG ([1bbdb21](https://github.com/DMsuDev/Sortly/commit/1bbdb21a8e8b35e8ddbd1585f6d73b80d0f8e9fe))

### ◀️ Reverts

- **branding**: Revert logo to a single image and remove theme variant ([7f3e81e](https://github.com/DMsuDev/Sortly/commit/7f3e81ecdcb446be4938501e412a33601597524f))

## [0.4.0] - 2026-10-30

### 💥 Breaking Changes

- **sorting**: Make the pivot an element tracked by SortPlayback ([d21e3f8](https://github.com/DMsuDev/Sortly/commit/d21e3f8f168c4fd6bfed432ffb43aa3890eee5a2))

  SortPlayback follows the pivot through swaps and restores it on undo
  (LIFO history) instead of building a timeline in load().

> ⚠️ SortRecorder::pivot() takes (index, value),
clearPivot() is now releasePivot(), Step::clearPivot() is

### 🚀 Features

- **gui**: Adapt window and UI to monitor constraints ([7b40c7f](https://github.com/DMsuDev/Sortly/commit/7b40c7f2e1fa9604a23b44ea974e39f2c3334b88))

  - Fit window geometry and UI scale to each monitor.
  - Preserve fullscreen restoration and support native Wayland decorations.

- **gui**: Add borderless fullscreen and extract enter/leave helpers ([d31c908](https://github.com/DMsuDev/Sortly/commit/d31c90850ae911d8b809dd80065e46303a1f4fef))

- **playback**: Implement settled slots tracking and related tests ([c82952a](https://github.com/DMsuDev/Sortly/commit/c82952a4438712fb53de24e65ce970df3b8cdb09))

- **icons**: Add sun and moon icon definition and update codepoints ([ef39f86](https://github.com/DMsuDev/Sortly/commit/ef39f86b3adcb1cbf2a648532925bc64f38f801b))

- **theme**: Implement theme management with loading, applying, and updating functionalities ([5bb7ef4](https://github.com/DMsuDev/Sortly/commit/5bb7ef42b7d33ce896520e1ffb0422401224f753))

- **theme**: Integrate theme management and update UI components ([28cb0a7](https://github.com/DMsuDev/Sortly/commit/28cb0a796d153a90caa16d58bfb00779b918a358))

- **gui**: Use logo as theme switch ([4f85fe3](https://github.com/DMsuDev/Sortly/commit/4f85fe3ffddeccdabe3444e65fd804dca9f8f4cb))

  - Move theme switching to the Sortly logo badge.
  - Add hover and active feedback to the interactive badge.
  - Remove the redundant theme button from window controls.

- **ui**: Refactor `rightAlignedText` and new `rightAlignedOnLine` ([7c763ee](https://github.com/DMsuDev/Sortly/commit/7c763ee6b503e2b46908842cff556f7b95e1899c))

  - Update rightAlignedText to use std::string_view for improved performance

- **ui**: Add minPlaybackWidth and cardSideChrome functions for improved layout calculations ([15e679f](https://github.com/DMsuDev/Sortly/commit/15e679f1ea9d5ed05a466779e867baabe676ae0f))

### 🐛 Bug Fixes

- **algorithms**: Count every comparison in Bubble and Cocktail sort ([c47fd16](https://github.com/DMsuDev/Sortly/commit/c47fd1688fc940ac5d1d1e0f13249683ad6fe144))

  Both replaced the compare with a swap, so they undercounted comparisons
  and looked faster than they are. Port them to GeneratorSort: yield a
  compare before every decision and stop early when a pass makes no swap.

### 🚜 Refactor

- **sorting**: Add the Core authoring toolkit and a checked registry ([e6e8b98](https://github.com/DMsuDev/Sortly/commit/e6e8b9867ebb573b5ddf3f206a76fe84382da698))

  - Move Step, StepGenerator and GeneratorSort to src/Algorithms/Core,
    one header each.
  - Validate every yielded index and throw std::out_of_range, reported by
    SortSession as ComputeError::AlgorithmThrew.
  - Add AlgorithmMeta and GeneratorSortOf so an algorithm declares its
    name, complexity and description once (kMeta).
  - Build the registry from kMeta, add SortAlgorithmType::Count and a
    static_assert that the registry matches the enum, in order.
  - Expose complexity and description in AlgorithmInfo.
  - Add the Sorting.hpp umbrella header.

- **gui**: Use settled slots to identify placed bars ([cce0dbb](https://github.com/DMsuDev/Sortly/commit/cce0dbb1f87159f6e183eecf8d8d5406951df5de))

  - Replace the precomputed sorted target with playback state.
  - Account for bar motion before marking slots as placed.

- **gui**: Rename `buttonSize` to `calculateButtonSize` for clarity ([6434799](https://github.com/DMsuDev/Sortly/commit/643479982d48ba8a13ba24bed49704a67d03e7ad))

- **ui**: Replace procedural glyph drawing with Lucide icons ([d2be5d8](https://github.com/DMsuDev/Sortly/commit/d2be5d8bdbee5eb27873086e1822988400c13dd6))

  - Rename glyphButton to pillButton and glyphButtonWidth to calculatePillWidth.
  - Remove GlyphDrawFn and procedural drawing helpers (drawBrackets, drawGlyph, Glyph enum).
  - Update window controls and top bar panel to render icons via Lucide font strings.

- **gui**: Remove duplicated local UI helpers ([2cd9881](https://github.com/DMsuDev/Sortly/commit/2cd9881b7b9b15d6b8d873552ac543acb48e58d5))

- **ui**: Rename `calculatePillWidth` to `pillButtonWidth` for clarity ([9d28c8c](https://github.com/DMsuDev/Sortly/commit/9d28c8c24b892b0646c602bf57b9ef90baf657b5))

### 🔧 Maintenance

- **security**: Ignore third_party and build directories in CodeQL analysis ([02922f4](https://github.com/DMsuDev/Sortly/commit/02922f427cce5162d80bce5d1829cbb0775e4504))

- **gitignore**: Add pattern to ignore diff files ([1928521](https://github.com/DMsuDev/Sortly/commit/192852101f819b5b2f0e7f5e19cf6e70715d1cb7))

- **icons**: Add new icon definitions for UI enhancements ([5842f75](https://github.com/DMsuDev/Sortly/commit/5842f759bbad5869365c0f11f7301a965453397d))

- **gitattributes**: Update assets folder and theme configuration for line endings ([6031df0](https://github.com/DMsuDev/Sortly/commit/6031df02b44020f79b7c03549c6a26e7954098dd))

- **cmake**: Link nlohmann_json library to SortlyGuiLib ([cc83d96](https://github.com/DMsuDev/Sortly/commit/cc83d9628e17f97007100d41d0fcd2d549d4af51))

## [0.3.0] - 2026-10-29

### 🚀 Features

- **gui**: Add cornerGlow widget helper ([0ab28f3](https://github.com/DMsuDev/Sortly/commit/0ab28f34b7c2ecb8c14ebd666f16c82c559d1ac8))

- **gui**: Add BarMotion to animate bars between slots ([344d531](https://github.com/DMsuDev/Sortly/commit/344d531eba29834a8366aaae56387f06d02dec7e))

  Each bar keeps its identity: a Swap exchanges the slots of two bars and each one slides toward its new slot. Overwrites only change heights.

- **gui**: Paint plot bars by state ([95cb494](https://github.com/DMsuDev/Sortly/commit/95cb494468c1c14b47b9f2cc8f6ae7bc2cf61ee1))

  - Classify every bar as idle, placed, pivot or active and draw one batch per state
  - Remove the outline around active bars
  - Reuse the batch buffers between frames

- **gui**: Animate bars and track in-place values per run ([955f7c4](https://github.com/DMsuDev/Sortly/commit/955f7c4f46253c4b5227fdd4fa80b1c4e8c7d83f))

  - Each Run owns its BarMotion and a sorted copy of the dataset
  - Add the smoothMotion setting and RunController::setSmooth
  - Skip setDelayMs work when the delay did not change

- **gui**: Start in single view with 64 elements ([7ceb363](https://github.com/DMsuDev/Sortly/commit/7ceb363dbc50a7dcf3f6b03c2ee63fff9c0e06a5))

- **gui**: Add styled tooltips and popups ([1ab3fbc](https://github.com/DMsuDev/Sortly/commit/1ab3fbc335c9ffec2bfe33de92bea5a7ff666fb7))

  Replace ImGui::SetTooltip with ui::setTooltip and add a slim themed scrollbar.

- **gui**: Paint bars green with a sweep when a run finishes ([aa08a68](https://github.com/DMsuDev/Sortly/commit/aa08a6834b88a0f65a880dc6572ab066f14017cd))

  Add Run::sweepProgress(), a Sorted bar state and faint Y guides; remove the axes option.

- **gui**: Make RunCard responsive with side, inline and popup stats ([ba21f8d](https://github.com/DMsuDev/Sortly/commit/ba21f8d9d555865d9d65ad48ad2830541c63f263))

  Add maxUsefulCardHeight() and drop the 1-1-1 layout for three algorithms.

### 🐛 Bug Fixes

- **gui**: Keep bars idle until the run starts ([3045175](https://github.com/DMsuDev/Sortly/commit/30451755c1ee7d4ddd5d712b849bc5fbc7c8583a))

  - Split drawRunCard into header, body, stats column and footer
  - Add the corner glow and drive the statistics from kMetrics

- **gui**: Maintain pivot color during comparisons in ArrayPlot ([985f5ef](https://github.com/DMsuDev/Sortly/commit/985f5ef6fef73186124f13e360f1d2de07100060))

- **tests**: Include private headers for white-box tests in CMakeLists.txt ([4f855a9](https://github.com/DMsuDev/Sortly/commit/4f855a9eb952584a05d8048448f7b1934c6abdf5))

### 🚜 Refactor

- **build**: Simplify library source file management in CMakeLists.txt ([cf0ebeb](https://github.com/DMsuDev/Sortly/commit/cf0ebeb2332480c4133c73e4d1ec98de7c408a41))

### 🛠️ Build System

- **cmake**: Set WIN32_EXECUTABLE property for SortlyGui target ([4e27119](https://github.com/DMsuDev/Sortly/commit/4e27119cae13fc13f3a253d32657220d3cc65265))

## [0.2.0] - 2026-10-24

### 💥 Breaking Changes

- **sorting**: Read pivot value from the buffer and add clearPivot ([df68ead](https://github.com/DMsuDev/Sortly/commit/df68eada712078de6f67790c6aae131d1c2891ac))

### 🚀 Features

- **fonts**: Add new font files and update icon font path ([1bf8446](https://github.com/DMsuDev/Sortly/commit/1bf8446d0a88a56cde2c062211cfeb522cb8f4ef))

- **sorting**: Add SortPlayback::getPivotIndex ([35bcecb](https://github.com/DMsuDev/Sortly/commit/35bcecba3614b61f197f3ffc7ba1cd0e85fb4d16))

- **gui**: Keep the pivot bar marked while its partition runs ([bd9642d](https://github.com/DMsuDev/Sortly/commit/bd9642dd12213a85c2b0f00d4f92119a17665d97))

- **gui**: Replace the OS frame with a custom title bar ([f97d688](https://github.com/DMsuDev/Sortly/commit/f97d68876fdd67f360915117191e6b2252448a7f))

  Adds move, edge resize, minimize/maximize/fullscreen (F11). The view selector moves from the side panel to the top bar.

### 🐛 Bug Fixes

- **seedProvider**: Correct return type for random seed generation ([44f9d01](https://github.com/DMsuDev/Sortly/commit/44f9d015863c523c5fc8c950115dd9706cdea50e))

- **workflow**: Update branch name from `master` to `main` in CI build ([1063efa](https://github.com/DMsuDev/Sortly/commit/1063efadbc21afc215a17ae254c4eb59562484e0))

- **algorithms**: Clear the QuickSort pivot mark after each partition ([d8a5f11](https://github.com/DMsuDev/Sortly/commit/d8a5f11690f8d1591b35f0e2c4524cdcc6845b39))

- **release**: Ship assets with the binary and validate the tag against VERSION ([c530be9](https://github.com/DMsuDev/Sortly/commit/c530be9a27ae041f31022a9197a27d4453fabd81))

  The package copied Sortly instead of sortly and left out assets/, and passed an old SORTLY_BUILD_SHARED flag.

### 🚜 Refactor

- **release**: Disable unit tests in build ([c5ddb7c](https://github.com/DMsuDev/Sortly/commit/c5ddb7c66a0b350ca7502d13499ffdaa1a8b5eec))

- **gui**: Use foundry paths and bundled Inter fonts ([6c493a3](https://github.com/DMsuDev/Sortly/commit/6c493a31557fd9241f11101659ae480650d97d0a))

- **gui**: Split ImGui setup out of GlfwWindow into ImGuiLayer ([b21c366](https://github.com/DMsuDev/Sortly/commit/b21c366e4d2634a1a273a14fe9f736916d9696a1))

- **gui**: Rename `GlfwWindow` to `Window` ([f6e8ced](https://github.com/DMsuDev/Sortly/commit/f6e8ced0f6421d8f76bf99d0fc395af380c680b9))

- **gui**: Tidy Application interface and entry points ([c0d7f60](https://github.com/DMsuDev/Sortly/commit/c0d7f60e333a9b7dcbe3aa5a9145f36be0d775be))

- **cmake**: Disable strict warnings and update asset copying for SortlyGui ([babe963](https://github.com/DMsuDev/Sortly/commit/babe963ce7eaa25bfe7012e7eaea0add424ecf2a))

- **algorithms**: Improve median-of-three pivot selection in QuickSort ([bd45a91](https://github.com/DMsuDev/Sortly/commit/bd45a91ccbba78b0c306ebdb3a32029826a710a3))

- **gui**: Add ScopedFont/ScopedColor and shared UiKit widgets ([b2ab064](https://github.com/DMsuDev/Sortly/commit/b2ab0643c2736aed5ae27ec72d33b44004277666))

  Also adds glyphButton, verticalDivider and compactButtonHeight, and fixes formatCount's int-based loop.

### 🔧 Maintenance

- **build**: Fix stale path filters and keep every main run ([0c11a75](https://github.com/DMsuDev/Sortly/commit/0c11a75544944f181688e2268e1be4ff1fc647ed))

- **codeql**: Analyze apps and libs, run on push, PR and monthly ([24713e6](https://github.com/DMsuDev/Sortly/commit/24713e6335a58db05b6dfa75043a2e57da3012e5))

- **dependabot**: Track git submodules and use the chore(deps) prefix ([b4e95f9](https://github.com/DMsuDev/Sortly/commit/b4e95f9539da6631e04c67e70a04efd74c8b230e))

## [0.1.0] - 2026-10-16

### 💥 Breaking Changes

- **sorting**: Flatten module layout and fix playback/session bugs ([f6277bc](https://github.com/DMsuDev/Sortly/commit/f6277bc888ec6321bfc1996b7ad328e8d2fd4911))

  Collapse the 7 near-empty folders into Algorithms, Data and Operations, and make the concrete algorithms private (src/), reachable only through SortAlgorithmFactory. SortSession.hpp moves to the module root.

  Fix several bugs found along the way:
  - SortPlayback aliased the session's DataSet through a raw pointer, so playback sorted the dataset itself and later recomputations ran on already-sorted data. It now owns its buffer, which also lets SortSession use the defaulted move.
  - stop() left the buffer half-sorted, and a manual stepForward() left the state Stopped, which made stepBackward() fail.
  - BubbleSort underflowed size_t on empty input; both algorithms now emit exactly one terminal Sorted operation.
  - std::clamp could be called with an inverted range (UB).

  Report failures through return values instead of only logs: add SortSession::ComputeError, validate operation indices once in SortPlayback::load(), and demote expected conditions from ERROR/WARN to DEBUG.

> ⚠️ BubbleSort/CocktailSort headers are no longer public; SortAlgorithmType moved into SortAlgorithmFactory.hpp; getData() returns std::span; SortPlayback::bind()/loadOperations()/restoreInitialState() are replaced by load()/clear(); SortSession::getMutableDataSet() is removed; public headers moved out of detail/, Metrics/, Playback/ and Session/.

### 🏗️ Project Setup

- **project**: Scaffold initial project chore ([07a133e](https://github.com/DMsuDev/Sortly/commit/07a133e32006e785491b5585cb42ddda8108f239))

### 🚀 Features

- **gui**: Add sorting visualizer UI built on ImGui and ImPlot ([ca03abd](https://github.com/DMsuDev/Sortly/commit/ca03abdeb39bc787aee5716607cf12d8c59a0bc8))

  Replace the placeholder window with the real app interface. You can now pick an algorithm and a dataset size, generate a run, and watch the values being sorted bar by bar, with live statistics and play, pause and step controls.

  The app is now split into a reusable part and a thin launcher, and it ships with its icon font. The executable is now called Sortly instead of sortly.

- **sorting**: Add Selection, Insertion, Quick, Merge, Heap and Shell sort ([3f27893](https://github.com/DMsuDev/Sortly/commit/3f27893b1a315a77e5b7f0f41f4a5621c75b5f22))

  - Introduce coroutine-based StepGenerator and GeneratorSort base class, allowing algorithms to yield steps sequentially using C++20 co_yield.
  - Add 6 new sorting algorithms: Selection, Insertion, Quick, Merge, Heap, and Shell sort.
  - Extend SortAlgorithmType and factory mappings, and initialize Vigil globally for test execution while cleaning up redundant tests.

- **gui**: Add multi-algorithm comparison views, playback controls, and summary panel ([70b68a1](https://github.com/DMsuDev/Sortly/commit/70b68a15e4273baf419950f1c3b0abcb417592ba))

  - Add multi-slot comparison support (Single, Compare 2, 3, and 4 views) and update RunController to manage and synchronize multiple algorithm sessions.
  - Implement RunCard, SummaryPanel, and PlaybackControls for real-time comparative metrics, side-by-side array plots, and global animation playback/speed control.
  - Extend UI theme, icons, and layout handling in GuiApplication to support flexible multi-panel docking (Left, Fill, Right).

### 🐛 Bug Fixes

- **gui**: Harden cross-platform behavior and improve run feedback ([ff8f798](https://github.com/DMsuDev/Sortly/commit/ff8f798564abbfe645da3caee19c9a8deab009e2))

  - Scale the UI with the display and locate fonts and icons across platforms
  - Add macOS OpenGL compatibility and keep the initial window within the screen
  - Cap frame delta time to prevent playback jumps after a stalled frame
  - Report session and computation errors directly in the GUI
  - Write diagnostics to a log file when no console is available
  - Defer run replacement between frames and let RunController own its session
  - Reuse the same dataset between runs, with an option to reshuffle it
  - Move panel layout into GuiApplication and compact the statistics cards
  - Apply compiler warnings to the GUI library and remove an unused dependency
  - Restore the executable name to sortly

### 🚜 Refactor

- Remove CLI application and related dependencies. ([ff76a51](https://github.com/DMsuDev/Sortly/commit/ff76a51b744dda21378d26d5ad0df03a8db56601))

- Remove app library and related files ([0e2a28f](https://github.com/DMsuDev/Sortly/commit/0e2a28f719f417cc49d79778f72db42923689f61))

- **changelog**: Update commit parser for project setup to include chore ([f72c5f2](https://github.com/DMsuDev/Sortly/commit/f72c5f2fb41e3b30321ad8ee312c40dd105ae8ef))

### 🛠️ Build System

- **third_party**: Add submodules for Foundry, GLFW, and Vigil ([a21024b](https://github.com/DMsuDev/Sortly/commit/a21024b81a65c8e926e98ccad8f397ee4a77d1a4))

### 🔧 Maintenance

- **workflow**: Include additional paths for build triggers ([a08ee51](https://github.com/DMsuDev/Sortly/commit/a08ee51b748923220e18e57ac8b9433228590252))

- Add initial changelog documenting project changes and versioning ([01a6ae5](https://github.com/DMsuDev/Sortly/commit/01a6ae54cbdebe7b5fa4eedec44d47372d2af614))

<!-- generated by git-cliff -->
