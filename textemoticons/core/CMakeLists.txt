# SPDX-FileCopyrightText: 2023-2026 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause
########### CMake Config Files ###########
set(CMAKECONFIG_INSTALL_DIR "${KDE_INSTALL_CMAKEPACKAGEDIR}/KF6TextEmoticonsCore")

ecm_setup_version(PROJECT VARIABLE_PREFIX TEXTEMOTICONSCORE
    VERSION_HEADER "${CMAKE_CURRENT_BINARY_DIR}/textemoticonscore_version.h"
    PACKAGE_VERSION_FILE "${CMAKE_CURRENT_BINARY_DIR}/KF6TextEmoticonsCoreConfigVersion.cmake"
    SOVERSION 1
)

add_library(KF6TextEmoticonsCore)
add_library(KF6::TextEmoticonsCore ALIAS KF6TextEmoticonsCore)

target_sources(
    KF6TextEmoticonsCore
    PRIVATE
        emoji.qrc
        emoticoncategory.cpp
        emoticoncategory.h
        emoticonunicodeutils.cpp
        emoticonunicodeutils.h
        unicodeemoticon.cpp
        unicodeemoticon.h
        unicodeemoticonmanager.cpp
        unicodeemoticonmanager.h
        unicodeemoticonparser.cpp
        unicodeemoticonparser.h
        emojimodel.cpp
        emojimodel.h
        emojisortfilterproxymodel.cpp
        emojisortfilterproxymodel.h
        emojimodelmanager.cpp
        emojimodelmanager.h
        customemoji.h
        customemoji.cpp
        customemojiiconmanager.h
        customemojiiconmanager.cpp
        runninganimatedimage.h
        runninganimatedimage.cpp
)

# precompiled headers support
if(ENABLE_PCH)
    target_precompile_headers(
        KF6TextEmoticonsCore
        PRIVATE
            <QObject>
            <QDebug>
            <QStringList>
            <QString>
            <QJsonObject>
    )
endif()

target_link_libraries(
    KF6TextEmoticonsCore
    PUBLIC
        Qt::Gui
    PRIVATE
        KF6::ConfigCore
        KF6::I18n
)

ecm_qt_declare_logging_category(KF6TextEmoticonsCore HEADER textemoticonscore_debug.h
    IDENTIFIER TEXTEMOTICONSCORE_LOG
    CATEGORY_NAME org.kde.kf.textemoticonscore
    OLD_CATEGORY_NAMES org.kde.kf6.textemoticonscore
    DESCRIPTION "KF6 (textaddons textemotions core)" EXPORT KTEXTADDONS
)

if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        KF6TextEmoticonsCore
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
ecm_generate_export_header(KF6TextEmoticonsCore
    BASE_NAME TextEmoticonsCore
    VERSION ${TEXTEMOTICONSCORE_VERSION}
    USE_VERSION_HEADER
)

target_include_directories(
    KF6TextEmoticonsCore
    INTERFACE
        "$<INSTALL_INTERFACE:${KDE_INSTALL_INCLUDEDIR_KF}/TextEmoticonsCore;>"
)

set_target_properties(
    KF6TextEmoticonsCore
    PROPERTIES
        VERSION
            ${TEXTEMOTICONSCORE_VERSION}
        SOVERSION
            ${TEXTEMOTICONSCORE_SOVERSION}
        EXPORT_NAME
            TextEmoticonsCore
)

install(TARGETS KF6TextEmoticonsCore EXPORT KF6TextEmoticonsCoreTargets ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()

ecm_generate_headers(TextEmoticonsCore_CamelCase_HEADERS
    HEADER_NAMES
    UnicodeEmoticonManager
    UnicodeEmoticon
    CustomEmoji
    EmoticonCategory
    EmoticonUnicodeUtils
    EmojiModel
    EmojiSortFilterProxyModel
    EmojiModelManager
    UnicodeEmoticonParser
    CustomEmojiIconManager
    RunningAnimatedImage
    REQUIRED_HEADERS TextEmoticonsCore_HEADERS
    PREFIX TextEmoticonsCore
)

install(
    FILES
        ${TextEmoticonsCore_HEADERS}
        ${CMAKE_CURRENT_BINARY_DIR}/textemoticonscore_export.h
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/TextEmoticonsCore/textemoticonscore
    COMPONENT Devel
)
install(
    FILES
        ${TextEmoticonsCore_CamelCase_HEADERS}
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/TextEmoticonsCore/TextEmoticonsCore/
    COMPONENT Devel
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/KF6TextEmoticonsCoreConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/KF6TextEmoticonsCoreConfigVersion.cmake"
    DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
    COMPONENT Devel
)

install(
    EXPORT KF6TextEmoticonsCoreTargets
    DESTINATION "${CMAKECONFIG_INSTALL_DIR}"
    FILE KF6TextEmoticonsCoreTargets.cmake
    NAMESPACE KF6::
)

install(
    FILES
        ${CMAKE_CURRENT_BINARY_DIR}/textemoticonscore_version.h
    DESTINATION ${KDE_INSTALL_INCLUDEDIR_KF}/TextEmoticonsCore
    COMPONENT Devel
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/KFTextEmoticonsCoreConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/KF6TextEmoticonsCoreConfig.cmake"
    INSTALL_DESTINATION ${CMAKECONFIG_INSTALL_DIR}
)
ecm_generate_qdoc(KF6TextEmoticonsCore textemoticonscore.qdocconf
    HEADERS
        ${TextEmoticonsCore_HEADERS}
        textemoticonscore_qdocmoduleheader.h
)

ecm_add_installed_library_check(KF6TextEmoticonsCore
    PACKAGE_NAME "KF6TextEmoticonsCore"
    PACKAGE_VERSION ${TEXTEMOTICONSCORE_VERSION}
    PACKAGE_TARGET_NAMESPACE "KF6::"
)

ecm_installed_library_check_include_strings(KF6TextEmoticonsCore
    HEADERS  ${TextEmoticonsCore_HEADERS}
    PREFIX textemoticonscore
)

ecm_installed_library_check_include_strings(KF6TextEmoticonsCore
    HEADERS
    ${TextEmoticonsCore_CamelCase_HEADERS}
    PREFIX TextEmoticonsCore
)
