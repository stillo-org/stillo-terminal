<img src="docs/readme/icon.svg" width="96" height="96" alt="">

# Stillo Terminal

A VTE terminal with tabs, splits and saved layouts, an overview of every tab and pane, a command palette (Ctrl+Shift+P), colour themes and session restore. Press **Ctrl+,** for preferences. On Stillo this opens Settings → Terminal. On other desktops Terminal provides the same controls in its own window, including right-click paste, clipboard history and shortcuts.

![Stillo Terminal](docs/readme/st-terminal.webp)

## Install

Download the [latest release](https://github.com/stillo-org/stillo-terminal/releases/latest) for Linux x86-64. Choose the AppImage for bundled libraries or the smaller executable to use installed libraries.

Add Stillo's signed package repository once ([steps on stillo.org](https://stillo.org/packages.html)), then install the package. On Arch Linux or Manjaro:

    sudo pacman -S stillo-terminal

On Ubuntu 24.04, Ubuntu 26.04 or Debian 13 (64-bit PCs):

    sudo apt install stillo-terminal

[Stillo Linux](https://github.com/stillo-org/stillo-linux) comes with it.

## Build from source

Install Meson, Ninja, pkg-config and development packages for GTK 3, GLib, VTE 2.91, Wayland and fontconfig.

    meson setup build && meson compile -C build && meson test -C build
    makepkg -fi

The shared Settings sources are included. The executable embeds its own schema and icons. See [portable builds](packaging/portable/README.md) for the Linux binary and AppImage.

## License

Apache-2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE).

Part of [Stillo](https://github.com/stillo-org/stillo-desktop). The sources sit at `src/terminal`, the same path as in the full Stillo tree, so `stillo-linux/tools/assemble-tree` can lay every repository back into one tree.
