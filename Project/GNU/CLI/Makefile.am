AUTOMAKE_OPTIONS = foreign subdir-objects

bin_PROGRAMS = movmetaedit
movmetaedit_SOURCES = \
    ../../../Source/movedit_structure.cpp \
    ../../../Source/movedit_atomread.cpp \
    ../../../Source/movedit_main.cpp

TESTS = ../../../Tests/CLI/test_movmetaedit.py
TESTS_ENVIRONMENT = MOVMETAEDIT=$(abs_builddir)/movmetaedit$(EXEEXT); export MOVMETAEDIT;

AM_CPPFLAGS = -std=c++0x -I../../../Source -I../../../../ZenLib/Source
