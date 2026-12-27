<p align="center">
  <img src="docs/images/hero.png" alt="lightsout: one click turns off your monitors">
</p>

<p align="center">
  <a href="../../releases/latest/download/lightsout-setup.exe"><b>Download the installer</b></a>
  &nbsp;·&nbsp;
  <a href="../../releases/latest">All downloads</a>
  &nbsp;·&nbsp;
  <a href="PRIVACY.md">Privacy</a>
</p>

lightsout is a small Windows app that turns off all your monitors when you click its icon, whatever screen timeout is set in Windows. It's handy for OLED screens, which are best left off when you step away.

<p align="center">
  <img src="docs/images/how-it-works.png" alt="Click the icon, the monitors turn off, move the mouse to wake them">
</p>

## Features

- Turns off every connected monitor with one click.
- Leaves your Windows power settings as they are.
- Waits until your hand is off the mouse, so the click doesn't wake the screen again.
- Can sit on the desktop, in the Start menu and near the clock. You choose which.
- Works for your user only and doesn't need administrator rights.

## Install

1. Download [`lightsout-setup.exe`](../../releases/latest/download/lightsout-setup.exe) and run it.
2. The file isn't signed, so Windows may show a warning. Choose **More info**, then **Run anyway**.
3. Choose where you want lightsout to appear.

<p align="center">
  <img src="docs/images/installer.png" width="520" alt="The installer, with a checkbox for each icon">
</p>

You can also use [`lightsout.exe`](../../releases/latest/download/lightsout.exe) on its own, without installing it.

## Add or remove icons

Right-click the icon near the clock and choose **Settings**, or open Windows Settings > Apps > Installed apps > lightsout > **Modify**. Uninstalling lightsout removes all of them.

<p align="center">
  <img src="docs/images/settings.png" width="400" alt="The settings window, with a checkbox for each place">
</p>

## Build

On Linux, with `gcc-mingw-w64-x86-64` and `nsis` installed:

```sh
sh build.sh
```

This creates `lightsout.exe` and `lightsout-setup.exe`.
