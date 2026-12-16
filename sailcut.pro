include(sailcut.pri)

TEMPLATE = subdirs

SUBDIRS = src tests

# Package generation
mac {
    package.depends = first
    package.output = sailcut-$$SAILCUT_VERSION-mac.dmg
    # Check the signature here, as macdeployqt succeeds even if signing fails.
    package.commands =  \
        codesign --verify --deep --strict --verbose=2 \"$$BUILD_APP_PATH/Sailcut CAD.app\" || exit 1; \
        rm -f $$package.output; \
        ln -s /Applications $$BUILD_APP_PATH/Applications; \
        hdiutil create $$package.output -srcdir $$BUILD_APP_PATH -format UDBZ -volname \"Sailcut CAD $$SAILCUT_VERSION\"; \
        rm -f $$BUILD_APP_PATH/Applications
    QMAKE_EXTRA_TARGETS = package
} else:win32 {
    package.depends = first
    package.output = sailcut-$$SAILCUT_VERSION-win64.exe
    package.commands = makensis sailcut.nsi
    QMAKE_EXTRA_TARGETS = package

    NSI_HEADER = "!define PRODUCT_VERSION \"$$SAILCUT_VERSION\""
    NSI_HEADER += "!define PRODUCT_FILE_ICON \"$$system_path($$SAILCUT_SOURCE_TREE/icons/sailcut-file.ico)\""
    NSI_HEADER += "!define PRODUCT_LICENSE \"$$system_path($$SAILCUT_SOURCE_TREE/LICENSE)\""
    NSI_HEADER += "!define PRODUCT_OUTPUT \"$$system_path($$package.output)\""
    NSI_BODY = $$cat($$SAILCUT_SOURCE_TREE/sailcut.nsi.in, blob)
    write_file($$SAILCUT_BUILD_TREE/sailcut.nsi, NSI_HEADER)
    write_file($$SAILCUT_BUILD_TREE/sailcut.nsi, NSI_BODY, append)
    QMAKE_CLEAN += sailcut.nsi
}
