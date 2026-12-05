#!/bin/sh
# /usr/bin/glacier-ref in the .deb and .rpm: starts the copy in /opt with its
# bundled Qt. Plugin paths from the environment (for example a desktop's own
# Qt) must not load into the bundled Qt; qt.conf next to the binary points Qt
# at the bundled plugins.
unset QT_PLUGIN_PATH QML2_IMPORT_PATH QML_IMPORT_PATH
exec /opt/glacier-ref/bin/glacier-ref "$@"
