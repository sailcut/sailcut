include(../tests.pri)
TARGET = tst_geocpp

SOURCES += \
    ../../src/geocpp/matrix.cpp \
    ../../src/geocpp/matrix4x4.cpp \
    ../../src/geocpp/rect.cpp \
    ../../src/geocpp/subspace.cpp \
    ../../src/geocpp/vector.cpp \
    tst_geocpp.cpp
