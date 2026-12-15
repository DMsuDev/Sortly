#!/usr/bin/env python3
"""Generate every Sortly icon from the SVG sources in assets/branding.

Requirements:  pip install resvg-py pillow
Usage:         python scripts/generate_icons.py
"""

from __future__ import annotations

import io
import os
import shutil
import sys
import time
from pathlib import Path

try:
    import resvg_py
    from PIL import Image
except ImportError as error:
    sys.exit(f"Missing dependency '{error.name}'. Run: pip install resvg-py pillow")

# ------------------------------------------------------------------------------
#  Paths
# ------------------------------------------------------------------------------
ROOT = Path(__file__).resolve().parents[1]
BRANDING = ROOT / "assets" / "branding"
DESKTOP = ROOT / "apps" / "desktop" / "resources"
WEB = ROOT / "apps" / "web" / "public"
CORE = ROOT / "libs" / "core" / "resources"

ICON_SVG = BRANDING / "sortly-icon.svg"         # square base: operating system
SMALL_SVG = BRANDING / "sortly-icon-small.svg"  # optional: used up to SMALL_MAX
SQUARE_SVG = BRANDING / "sortly-icon-square.svg"  # optional: full-bleed for iOS / PWA
LOGO_SVG = BRANDING / "sortly-logo.svg"         # no base: in-app top bar

#  Main icon source (used for most icon generations)
MAIN_ICON  = SMALL_SVG if SMALL_SVG.is_file() else ICON_SVG

# ------------------------------------------------------------------------------
#  Sizes
# ------------------------------------------------------------------------------
SMALL_MAX = 32
ICO_SIZES = [16, 24, 32, 48, 64, 128, 256]
ICNS_SIZES = [32, 64, 128, 256, 512, 1024]
LINUX_SIZES = [16, 24, 32, 48, 64, 128, 256, 512]
FAVICON_SIZES = [16, 32, 48]
APPLE_TOUCH_SIZE = 180
APPLE_BG_COLOR = (12, 15, 21, 255)  # #0C0F15
WINDOW_SIZES = [64, 128, 256]
LOGO_SIZE = 128

# ------------------------------------------------------------------------------
#  Console output
# ------------------------------------------------------------------------------
USE_COLOR = sys.stdout.isatty() and "NO_COLOR" not in os.environ
written: list[Path] = []
section_dir = ROOT


def paint(text: str, code: str) -> str:
    return f"\033[{code}m{text}\033[0m" if USE_COLOR else text


def section(title: str, folder: Path) -> None:
    """Print a section header; later files are listed relative to its folder."""
    global section_dir
    section_dir = folder
    location = folder.relative_to(ROOT).as_posix()
    print(f"\n  {paint(title, '1;36')}  {paint(location + '/', '2')}")


def report(path: Path, detail: str) -> None:
    """Print one generated file with its details and size on disk."""
    written.append(path)
    name = path.relative_to(section_dir).as_posix()
    size = path.stat().st_size / 1024
    print(f"    {paint('+', '32')} {name:<34} {detail:<12} {size:>8.1f} KB")


def fail(message: str) -> None:
    sys.exit(f"\n  {paint('ERROR', '1;31')}  {message}")


# ------------------------------------------------------------------------------
#  Rendering
# ------------------------------------------------------------------------------
def small_source() -> Path:
    return SMALL_SVG if SMALL_SVG.is_file() else ICON_SVG


def render(size: int, source: Path | None = None) -> Image.Image:
    """Rasterize an SVG (the app icon by default) to size x size pixels."""
    if source is None:
        source = small_source() if size <= SMALL_MAX else MAIN_ICON
    png = resvg_py.svg_to_bytes(
        svg_string=source.read_text(encoding="utf-8"), width=size, height=size
    )
    image = Image.open(io.BytesIO(bytes(png))).convert("RGBA")
    if image.size != (size, size):
        fail(f"{source.name} must have a square viewBox")
    return image


def save_png(size: int, path: Path, source: Path | None = None) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    render(size, source).save(path, optimize=True)
    report(path, f"{size}x{size}")


def save_opaque_png(size: int, path: Path, bg: tuple[int, int, int, int]) -> None:
    """Save an RGB PNG flattened over a solid background (required for iOS touch icons)."""
    path.parent.mkdir(parents=True, exist_ok=True)
    fg = render(size, MAIN_ICON)
    canvas = Image.new("RGBA", (size, size), bg)
    canvas.alpha_composite(fg)
    canvas.convert("RGB").save(path, optimize=True)
    report(path, f"{size}x{size} RGB")


def save_multi(sizes: list[int], path: Path, fmt: str) -> None:
    """Save an ICO or ICNS file with a dedicated render for each size."""
    path.parent.mkdir(parents=True, exist_ok=True)
    images = [render(s) for s in sorted(sizes, reverse=True)]
    options = {"sizes": [(s, s) for s in sizes]} if fmt == "ICO" else {}
    images[0].save(path, format=fmt, append_images=images[1:], **options)
    report(path, f"{min(sizes)}-{max(sizes)} px")


def copy_svg(source: Path, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, path)
    report(path, "vector")


# ------------------------------------------------------------------------------
#  Entry point
# ------------------------------------------------------------------------------
def main() -> None:
    if USE_COLOR and os.name == "nt":
        os.system("")  # enables ANSI colors on Windows consoles
    started = time.perf_counter()

    print(f"\n  {paint('SORTLY', '1;35')}  Icon generator")

    section("Sources", BRANDING)
    for svg, required in ((ICON_SVG, True), (SMALL_SVG, False), (SQUARE_SVG, False), (LOGO_SVG, True)):
        if svg.is_file():
            print(f"    {paint('ok', '32')}  {svg.name}")
        elif required:
            fail(f"Missing source file: {svg.relative_to(ROOT).as_posix()}")
        else:
            print(f"    {paint('--', '33')}  {svg.name} not found, using {ICON_SVG.name}")

    section("Windows", DESKTOP / "windows")
    save_multi(ICO_SIZES, DESKTOP / "windows" / "sortly.ico", "ICO")

    section("macOS", DESKTOP / "macos")
    save_multi(ICNS_SIZES, DESKTOP / "macos" / "sortly.icns", "ICNS")

    hicolor = DESKTOP / "linux" / "icons" / "hicolor"
    section("Linux", hicolor)
    for size in LINUX_SIZES:
        save_png(size, hicolor / f"{size}x{size}" / "apps" / "sortly.png")
    copy_svg(MAIN_ICON, hicolor / "scalable" / "apps" / "sortly.svg")

    section("Web", WEB)
    copy_svg(small_source(), WEB / "favicon.svg")
    save_multi(FAVICON_SIZES, WEB / "favicon.ico", "ICO")
    if SQUARE_SVG.is_file():
        save_png(APPLE_TOUCH_SIZE, WEB / "apple-touch-icon.png", SQUARE_SVG)
    else:
        save_opaque_png(APPLE_TOUCH_SIZE, WEB / "apple-touch-icon.png", APPLE_BG_COLOR)


    section("Window icons", DESKTOP / "icons")
    for size in WINDOW_SIZES:
        save_png(size, DESKTOP / "icons" / f"sortly-icon-{size}.png")
    section("In-app logo", CORE)
    save_png(LOGO_SIZE, CORE / "logo.png", LOGO_SVG)

    total = sum(path.stat().st_size for path in written) / 1024
    elapsed = time.perf_counter() - started
    print(f"\n  {paint('Done', '1;32')}  {len(written)} files, {total:.1f} KB in {elapsed:.2f} s\n")


if __name__ == "__main__":
    main()
