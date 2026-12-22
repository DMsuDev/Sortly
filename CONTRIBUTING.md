# Contributing to Sortly

Issues and pull requests are welcome. If you plan a big change, please open an issue first.

## Set up

Clone with the submodules and build a `dev` preset, as described in [docs/INSTALL.md](docs/INSTALL.md). Then install the [pre-commit](https://pre-commit.com) hooks:

```bash
pre-commit install
```

## Where the code lives

Logic lives in `libs/core`, which has no ImGui, and the interface in `libs/ui`. [docs/CUSTOMIZATION.md](docs/CUSTOMIZATION.md#extending-the-app) lists which file to edit for common changes. Sorting algorithms belong to the [sortrace](https://github.com/DMsuDev/sortrace) repository.

## Before you open a pull request

- Build with a `ci` preset, where warnings are errors, and run the tests:

  ```bash
  # Windows. On Linux use linux-ci, on macOS macos-ci
  cmake --preset windows-vs-ci
  cmake --build --preset windows-vs-ci-debug
  ctest --preset windows-vs-ci-debug
  ```

- Add or update tests for what you change. They are in `tests/core/` and `tests/ui/`.
- Write commit messages as [Conventional Commits](https://www.conventionalcommits.org/) (`feat`, `fix`, `refactor`, ...).
