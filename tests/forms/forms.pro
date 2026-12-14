include(../tests.pri)
TARGET = tst_forms

QT += widgets

HEADERS += \
    ../../src/formsaildef.h

SOURCES += \
    ../../src/formsaildef.cpp \
    ../../src/geocpp/matrix.cpp \
    ../../src/geocpp/matrix4x4.cpp \
    ../../src/geocpp/rect.cpp \
    ../../src/geocpp/subspace.cpp \
    ../../src/geocpp/vector.cpp \
    ../../src/sailcpp/panel.cpp \
    ../../src/sailcpp/panelgroup.cpp \
    ../../src/sailcpp/sailcalc.cpp \
    ../../src/sailcpp/saildef.cpp \
    ../../src/sailcpp/sailmould.cpp \
    ../../src/sailcpp/sailworker.cpp \
    tst_forms.cpp

FORMS += \
    ../../src/formsaildefbase.ui
