# Third-Party Notices

## Qt 6

The Windows portable binary package distributed in this repository's Releases contains
unmodified Qt 6 shared libraries and plugins (e.g. Qt6Core, Qt6Gui, Qt6Quick, Qt6QuickControls2,
Qt6Sql, Qt6Widgets, Qt6Network, QML modules and platform/style plugins).

- Qt is copyright (c) The Qt Company Ltd. and other contributors.
- Qt is available under commercial and open-source licenses. The open-source license
  applicable to the LGPL/GPL modules used here is the GNU Lesser General Public License
  (LGPL) v3 / GNU General Public License (GPL) v3.
- Qt licensing information: https://www.qt.io/licensing/
- LGPL v3 text: https://www.gnu.org/licenses/lgpl-3.0.html
- Qt source code: https://download.qt.io/ or https://code.qt.io/

Qt is dynamically linked as separate DLLs. You may replace the Qt DLLs/plugins in the
portable folder with compatible builds of your own. This project does not modify Qt.
The package contains `licenses/Qt-LICENSE.txt` (copied from the installed Qt license
information) for reference.

## Noto Sans SC (bundled font)

Starting with v0.2.0 the application embeds an unmodified copy of the **Noto Sans SC**
variable font as a Qt resource (`:/assets/fonts/NotoSansSC-VF.ttf`). It is used for the
desktop ("Apple-inspired") mode typography so that the interface renders identically on
machines without the font installed. The source file in this repository is
`assets/fonts/NotoSansSC-VF.ttf` (16.95 MiB,
SHA-256 `763146584cf0710223441356b4395e279021b0806c196614377a7a0174ae074a`).

- Copyright 2014-2021 Adobe (http://www.adobe.com/), with Reserved Font Name 'Source'.
- Licensed under the **SIL Open Font License, Version 1.1** (OFL-1.1).
- Full license text: `assets/fonts/OFL.txt` in the source tree and
  `licenses/NotoSansSC-OFL.txt` in the portable package.
- License reference: https://scripts.sil.org/OFL
- Font project: Noto Sans SC (Google / Adobe; the same design lineage as Source Han Sans).
  The bundled file was taken from the Noto Sans SC variable font installed on the
  development Windows machine (`C:\Windows\Fonts\NotoSansSC-VF.ttf`); its hash is listed
  above. `assets/fonts/README.md` records the same source and hash.

The font is distributed only as part of this application and is not sold by itself;
it is not modified and the reserved font name is not used for any modified version.

## Microsoft Visual C++ Runtime

The portable package may include the Microsoft Visual C++ runtime DLLs deployed by
`windeployqt` so it can run without a separate runtime installation. Those files are
distributed under the Microsoft Visual Studio license terms.

## Other components

MYTODOList's own source code is licensed under the PolyForm Noncommercial License 1.0.0 (noncommercial use only; see LICENSE). Commercial use requires separate permission from the copyright holder.
