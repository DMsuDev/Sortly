# Customize and extend Sortly

## Your own theme

A theme is a JSON file with a `name`. With `base` it starts from another theme, so it only needs the colors it changes:

```json
{
  "name": "Plum",
  "base": "Dark",
  "colors": { "sortly": { "accent": "#C792EAFF" } }
}
```

Load it with **Themes > Import theme...**. [`assets/themes/dark.json`](../assets/themes/dark.json) lists every color. `heat-low`, `heat-mid` and `heat-high` are the colors of the heatmap, from the smallest value to the largest.

The desktop app keeps a copy, so the theme is there the next time:

| System  | Folder                                                         |
| ------- | -------------------------------------------------------------- |
| Windows | `%APPDATA%\Sortly\themes`                                      |
| Linux   | `$XDG_CONFIG_HOME/sortly/themes`, or `~/.config/sortly/themes` |
| macOS   | `~/Library/Application Support/Sortly/themes`                  |

In the browser an imported theme lasts until you close the page. A theme name can have up to 40 characters, cannot contain path characters and cannot replace a built-in theme.

## Extending the app

Logic lives in `libs/core`, which has no ImGui, and the interface in `libs/ui`.

| To add or change            | Edit                                                                                                                 |
| --------------------------- | -------------------------------------------------------------------------------------------------------------------- |
| A built-in theme            | A JSON file in `assets/themes/`, up to 16,000 bytes                                                                  |
| A palette color             | `Theme/Palette.hpp` and `Palette.cpp` in `libs/ui`, in the same order, keeping `Count` last                          |
| A menu option               | `buildMenus()` in `libs/core/src/Menu/MenuModel.cpp`                                                                 |
| An action and its shortcut  | `AppCommand` in `Commands.hpp`, its case in `Commands.cpp` and `GuiApplication.cpp`, and `libs/ui/src/Shortcuts.cpp` |
| A workspace panel           | An `IPanel` in `libs/ui/src/Panels/` and one `m_Workspace.add()` in `GuiApplication.cpp`                             |
| A separate window           | A function that draws inside `ui::ToolWindow`, plus the command and menu option that open it                         |
| Sizes and the narrow layout | `libs/core/include/Sortly/Layout/Metrics.hpp`                                                                        |
| A sorting algorithm         | The [sortrace](https://github.com/DMsuDev/sortrace) repository, then update the submodule                            |
