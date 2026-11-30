# SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
# add_definitions(-DTRANSLATION_DOMAIN=\"libtextaddonswidgets\")

########### CMake Config Files ###########
set(CMAKECONFIG_INSTALL_DIR "${KDE_INSTALL_CMAKEPACKAGEDIR}/KF6TextUtils")

ecm_setup_version(PROJECT VARIABLE_PREFIX TEXTUTILS
    VERSION_HEADER "${CMAKE_CURRENT_BINARY_DIR}/textutils_version.h"
    PACKAGE_VERSION_FILE "${CMAKE_CURRENT_BINARY_DIR}/KF6TextUtilsConfigVersion.cmake"
    SOVERSION 1
)

add_subdirectory(cmark-rc)

add_library(KF6TextUtils)
add_library(KF6::TextUtils ALIAS KF6TextUtils)

target_sources(
    KF6TextUtils
    PRIVATE
        converttext/converttext.cpp
        converttext/converttext.h
        syntaxhighlighting/textutilsiconnamecache.cpp
        syntaxhighlighting/textutilsiconnamecache.h
        syntaxhighlighting/textutilssyntaxhighlighter.cpp
        syntaxhighlighting/textutilssyntaxhighlighter.h
        syntaxhighlighting/textutilssyntaxhighlightingmanager.cpp
        syntaxhighlighting/textutilssyntaxhighlightingmanager.h
        syntaxhighlighting/textutilsblockcodemanager.h
        syntaxhighlighting/textutilsblockcodemanager.cpp
        syntaxhighlighting/textutilscopyblockiconcache.h
        syntaxhighlighting/textutilscopyblockiconcache.cpp
        cmark/textutilsblockcmarksupport.h
        cmark/textutilsblockcmarksupport.cpp
        colors/textutilscolorsandmessageviewstyle.h
        colors/textutilscolorsandmessageviewstyle.cpp
        texttohtml/textutilstexttohtml.h
        texttohtml/textutilstexttohtml.cpp
        texttohtml/textutilstexttohtml_p.h
        texttohtml/textutilsemoticonsparser.cpp
        texttohtml/textutilsemoticonsparser_p.h
        colorshell/textutilscolorshell.h
        colorshell/textutilscolorshell.cpp
        textutils_private_export.h
)

target_link_libraries(
    KF6TextUtils
    PUBLIC
        KF6::SyntaxHighlighting
        KF6::ColorScheme
        Qt::Gui
    PRIVATE
        Qt::Core
        KF6::IconThemes
        KF6::I18n
        cmark-rc
)

# precompiled headers support
if(ENABLE_PCH)
    target_precompile_headers(
        KF6TextUtils
        PRIVATE
            <QObject>
            <QStringList>
            <QString>
    )
endif()

ecm_qt_declare_logging_category(KF6TextUtils HEADER textutils_debug.h
    IDENTIFIER TEXTUTILS_LOG
    CATEGORY_NAME org.kde.kf.textutils
    OLD_CATEGORY_NAMES org.kde.kf6.textutils
    DESCRIPTION "KF6 (textutils)" EXPORT KTEXTADDONS
)

ecm_qt_declare_logging_category(KF6TextUtils HEADER textutils_syntaxhighlighting_debug.h
    IDENTIFIER TEXTUTILS_SYNTAXHIGHLIGHTING_LOG
    CATEGORY_NAME org.kde.kf.textutils.syntaxhighlighting
    DESCRIPTION "KF6 (textutils syntaxhighlighting)" EXPORT KTEXTADDONS
)

ecm_qt_declare_logging_category(KF6TextUtils HEADER textutils_cmark_debug.h
    IDENTIFIER TEXTUTILS_CMARK_LOG
    CATEGORY_NAME org.kde.kf.textutils.cmark
    DESCRIPTION "KF6 (textutils cmark)" EXPORT KTEXTADDONS
)

if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        KF6TextUtils
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
ecm_generate_export_header(KF6TextUtils
    BASE_NAME TextUtils
    VERSION ${TEXTUTILS_VERSION}
    USE_VERSION_HEADER
)

target_include_directories(KF6TextUtils INTERFACE "$<INSTALL_INTERFACE:${KDE_INSTALL_INCLUDEDIR_KF}/TextUtils;>")

set_target_properties(
    KF6TextUtils
    PROPERTIES
        VERSION
            ${TEXTUTILS_VERSION}
        SOVERSION
            ${TEXTUTILS_SOVERSION}
        EXPORT_NAME
            TextUtils
)

install(TARGETS KF6TextUtils EXPORT KF6TextUtilsTargets ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

ecm_generate_headers(TextUtils_CamelCase_HEADERS
    HEADER_NAMES
    ConvertText
    REQUIRED_HEADERS TextUtils_HEADERS
    PREFIX TextUtils
    RELATIVE converttext
)

ecm_generate_headers(TextUtils_Colors_CamelCase_HEADERS
    HEADER_NAMES
    TextUtilsColorsAndMessageViewStyle
    REQUIRED_HEADERS TextUtils_Colors_HEADERS
    PREFIX TextUtils
    RELATIVE colors
)

ecm_generate_headers(TextUtils_Syntaxhighlighting_CamelCase_HEADERS
    HEADER_NAMES
    TextUtilsSyntaxHighlighter
    TextUtilsSyntaxHighlightingManager
    TextUtilsBlockCodeManager
    TextUtilsIconNameCache
    TextUtilsCopyBlockIconCache
    REQUIRED_HEADERS TextUtils_Syntaxhighlighting_HEADERS
    PREFIX TextUtils
    RELATIVE syntaxhighlighting
)

ecm_generate_headers(TextUtils_TextToHtml_CamelCase_HEADERS
    HEADER_NAMES
    TextUtilsTextToHtml
    REQUIRED_HEADERS TextUtils_TextToHtml_HEADERS
    PREFIX TextUtils
    RELATIVE texttohtml
)

ecm_generate_headers(TextUtils_CMark_CamelCase_HEADERS
    HEADER_NAMES
    TextUtilsBlockCMarkSupport
    REQUIRED_HEADERS TextUtils_CMark_HEADERS
    PREFIX TextUtils
    RELATIVE cmark
)

ecm_generate_headers(TextUtils_Colorshell_CamelCase_HEADERS
    HEADER_NAMES
    TextUtilsColorShell
    REQUIRED_HEADERS TextUtils_Colorshell_HEADERS
    PREFIX TextUtils
    RELATIVE colorshell
)

set(TEXTUTILS_FILES
    ${TextUtils_HEADERS}
    ${TextUtils_Syntaxhighlighting_HEADERS}
    ${TextUtils_CMark_HEADERS}
    ${TextUtils_Colors_HEADERS}
    ${TextUtils_TextToHtml_HEADERS}
    ${TextUtils_Colorshell_HEADERS}
)

install(
    FILES
        ${TEXTUTILS_FILES}
        ${CMAKE_CURRENT_BINARY_DIR}/textutils_export.h
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/TextUtils/textutils
    COMPONENT Devel
)
install(
    FILES
        ${TextUtils_CamelCase_HEADERS}
        ${TextUtils_Syntaxhighlighting_CamelCase_HEADERS}
        ${TextUtils_CMark_CamelCase_HEADERS}
        ${TextUtils_Colors_CamelCase_HEADERS}
        ${TextUtils_TextToHtml_CamelCase_HEADERS}
        ${TextUtils_Colorshell_CamelCase_HEADERS}
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/TextUtils/TextUtils/
    COMPONENT Devel
)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/KFTextUtilsConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/KF6TextUtilsConfig.cmake"
    INSTALL_DESTINATION ${CMAKECONFIG_INSTALL_DIR}
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/KF6TextUtilsConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/KF6TextUtilsConfigVersion.cmake"
    DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
    COMPONENT Devel
)

install(
    EXPORT KF6TextUtilsTargets
    DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
    FILE KF6TextUtilsTargets.cmake
    NAMESPACE KF6::
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/textutils_version.h
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/TextUtils
    COMPONENT Devel
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
ecm_generate_qdoc(KF6TextUtils textutils.qdocconf
    HEADERS
        ${TEXTUTILS_FILES}
        textutils_qdocmoduleheader.h
)

ecm_add_installed_library_check(KF6TextUtils
    PACKAGE_NAME "KF6TextUtils"
    PACKAGE_VERSION ${TEXTUTILS_VERSION}
    PACKAGE_TARGET_NAMESPACE "KF6::"
)

ecm_installed_library_check_include_strings(KF6TextUtils
    HEADERS
    ${TEXTUTILS_FILES}
    PREFIX textutils
)

ecm_installed_library_check_include_strings(KF6TextUtils
    HEADERS
    ${TextUtils_CamelCase_HEADERS}
    ${TextUtils_Syntaxhighlighting_CamelCase_HEADERS}
    ${TextUtils_CMark_CamelCase_HEADERS}
    ${TextUtils_Colors_CamelCase_HEADERS}
    ${TextUtils_TextToHtml_CamelCase_HEADERS}
    ${TextUtils_Colorshell_CamelCase_HEADERS}
    PREFIX TextUtils
)
