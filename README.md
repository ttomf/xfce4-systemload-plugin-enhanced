# Xfce4 System Load Plugin Enhanced
This is an enhanced version of the Xfce4 system load plugin for Xfce4 panel, created from scratch.

## Installation
Clone this repository:
```bash
git clone https://github.com/ttomf/xfce4-systemload-plugin-enhanced.git
```
Install the following dependencies:

### Ubuntu
```bash
sudo apt install build-essential pkg-config libgtk-3-dev libxfce4panel-2.0-dev libnvidia-ml-dev
```

### Arch Linux
```bash
sudo pacman -S base-devel pkgconf gtk3 xfce4-panel cuda
```
*(Note: `cuda` is needed for `nvml.h`. If you don't have an NVIDIA GPU or don't want GPU monitoring, you might need to modify the Makefile.)*

### Fedora
```bash
sudo dnf install gcc make pkgconfig gtk3-devel xfce4-panel-devel nvidia-ml-devel
```
*(Note: `nvidia-ml-devel` is available in RPM Fusion.)*

The plugin also attempts to open the `resources` application (a system monitor) when clicked. You may want to install it as well:
- **Ubuntu/Arch/Fedora:** Look for the `resources` package or install it via Flatpak (`build.phi.Resources`).

## Build
To build the plugin, run:
```bash
make build
```

## Installation
To install the plugin for the current user:
```bash
make install
```
After installation, you may need to restart the Xfce panel or log out and log back in for the plugin to appear in the "Add New Items" dialog. You can restart the panel with:
```bash
xfce4-panel -r
```
