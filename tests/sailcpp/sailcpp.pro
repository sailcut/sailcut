include(../tests.pri)
TARGET = tst_sailcpp

# Needed to load sail definitions.
QT += widgets xml

SOURCES += \
    ../../src/document.cpp \
    ../../src/fileio.cpp \
    ../../src/geocpp/matrix.cpp \
    ../../src/geocpp/matrix4x4.cpp \
    ../../src/geocpp/rect.cpp \
    ../../src/geocpp/subspace.cpp \
    ../../src/geocpp/vector.cpp \
    ../../src/prefs.cpp \
    ../../src/sailcpp/boatdef.cpp \
    ../../src/sailcpp/hulldef.cpp \
    ../../src/sailcpp/hullworker.cpp \
    ../../src/sailcpp/panel.cpp \
    ../../src/sailcpp/panelgroup.cpp \
    ../../src/sailcpp/rigdef.cpp \
    ../../src/sailcpp/rigworker.cpp \
    ../../src/sailcpp/sailcalc.cpp \
    ../../src/sailcpp/saildef.cpp \
    ../../src/sailcpp/sailmould.cpp \
    ../../src/sailcpp/sailworker.cpp \
    ../../src/saildoc.cpp \
    ../../src/sailexport.cpp \
    ../../src/sailwriter-3mf.cpp \
    ../../src/sailwriter-carlson.cpp \
    ../../src/sailwriter-dxf.cpp \
    ../../src/sailwriter-hand.cpp \
    ../../src/sailwriter-txt.cpp \
    tst_sailcpp.cpp
