#-------------------------------------------------
#
# Regression tests of the graphical interface:
# qmake && make && make check
#
#-------------------------------------------------

# Same sources as the application, except main()
include(../movmetaedit-gui.pro)

# Paths of the included file are relative to its directory
INCLUDEPATH = $$replace(INCLUDEPATH, ^\\.\\., ../..)
SOURCES     = $$replace(SOURCES, ^\\.\\., ../..)
HEADERS     = $$replace(HEADERS, ^\\.\\., ../..)
FORMS       = $$replace(FORMS, ^\\.\\., ../..)
RESOURCES   = $$replace(RESOURCES, ^\\.\\., ../..)
RC_FILE     =
ICON        =

SOURCES -= ../../../Source/GUI/Qt/main.cpp
SOURCES += test_gui.cpp

QT      += testlib
CONFIG  += testcase
CONFIG  -= app_bundle
TARGET   = movmetaedit-gui-test

# No access to the network during the tests
DEFINES += MOVMETAEDIT_NO_VERSION_CHECK
