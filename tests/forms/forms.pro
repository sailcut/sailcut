include(../tests.pri)
TARGET = tst_forms

# Needed to compare definitions and to read printed data.
QT += printsupport svg widgets xml

HEADERS += \
    ../../src/formhulldef.h \
    ../../src/formrigdef.h \
    ../../src/formsaildef.h \
    ../../src/sailprinter.h

SOURCES += \
    ../../src/fileio.cpp \
    ../../src/formhulldef.cpp \
    ../../src/formrigdef.cpp \
    ../../src/formsaildef.cpp \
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
    ../../src/sailpainter.cpp \
    ../../src/sailprinter.cpp \
    tst_forms.cpp

FORMS += \
    ../../src/formhulldefbase.ui \
    ../../src/formrigdefbase.ui \
    ../../src/formsaildefbase.ui
