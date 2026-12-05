# Third-party notices

Glacier Ref's own source code is licensed under the MIT license (see
`LICENSE`). The components below keep their own licenses; the MIT label does
not relicense them.

## Source code included in this repository

### miniz 3.1.2

- Location: `third_party/miniz/`
- Upstream: https://github.com/richgel999/miniz
- License: MIT

```
Copyright 2013-2014 RAD Game Tools and Valve Software
Copyright 2010-2014 Rich Geldreich and Tenacious Software LLC

All Rights Reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

### Qlementine 1.5.2

- Location: `third_party/qlementine/`
- Upstream: https://github.com/oclero/qlementine
- License: MIT

```
MIT License

Copyright (c) 2022 Olivier Cléro

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### qlementine-icons 1.16.1

- Location: `third_party/qlementine-icons/`
- Upstream: https://github.com/oclero/qlementine-icons
- License: MIT

```
MIT License

Copyright (c) 2023 Olivier Cléro

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### Inter 4.001 (font, bundled with Qlementine)

- Location: `third_party/qlementine/resources/fonts/inter/`
- Upstream: https://github.com/rsms/inter
- Copyright (c) 2016 The Inter Project Authors
- License: SIL Open Font License 1.1, full text in `Inter-OFL.txt` next to
  this file in every package (source:
  `third_party/qlementine/resources/fonts/inter/OFL.txt`). The fonts are
  embedded unmodified; they may be used, bundled and redistributed with
  software, but not sold by themselves.

### Roboto Mono 3.000 (font, bundled with Qlementine)

- Location: `third_party/qlementine/resources/fonts/roboto-mono/`
- Upstream: https://github.com/googlefonts/RobotoMono
- Copyright 2015 The Roboto Mono Project Authors
- License: Apache License 2.0, full text in `RobotoMono-Apache-2.0.txt`
  next to this file in every package (source:
  `third_party/qlementine/resources/fonts/roboto-mono/LICENSE-2.0.txt`).
  Embedded unmodified.

## Libraries linked at build time and shipped in binary packages

### Qt 6

Glacier Ref links Qt dynamically (Core, Gui, Widgets, Svg, Concurrent) and uses
Qt runtime plugins, including Qt Image Formats. The open-source edition of Qt
is available under the GNU Lesser General Public License v3 (LGPLv3); see
https://www.qt.io/licensing/open-source-lgpl-obligations.

The Windows ZIP, the macOS DMG, the AppImage and the .deb/.rpm (under
`/opt/glacier-ref`) bundle these Qt libraries and plugins unmodified; the
Flatpak takes Qt from the KDE runtime and the Arch package from Arch's
`qt6-*` packages. Qt's source code: https://download.qt.io/official_releases/qt/
(the version is printed by **Help ▸ Copy Diagnostics**).

Binary packages (milestone M5) will list the exact Qt modules, plugins, and
their bundled third-party components (for example libwebp, libtiff, libjpeg,
libpng, zlib, FreeType, HarfBuzz) based on the staged release files, together
with their license texts and source links.
