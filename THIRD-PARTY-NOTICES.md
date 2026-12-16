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

## Microsoft Visual C++ Runtime

The portable package may include the Microsoft Visual C++ runtime DLLs deployed by
`windeployqt` so it can run without a separate runtime installation. Those files are
distributed under the Microsoft Visual Studio license terms.

## Other components

MYTODOList's own source code is licensed under the PolyForm Noncommercial License 1.0.0 (noncommercial use only; see LICENSE). Commercial use requires separate permission from the copyright holder.
