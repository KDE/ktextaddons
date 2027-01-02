# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

add_library(mcpprotocolclientplugin)

ecm_qt_declare_logging_category(mcpprotocolclientplugin
    HEADER autogeneratetext_mcpprotocolclientplugin_lib_debug.h
    IDENTIFIER AUTOGENERATETEXT_MCPPROTOCOLCLIENT_PLUGIN_LIB_LOG
    CATEGORY_NAME org.kde.kf.autogeneratetext.mcpprotocolclientplugin_lib
    DESCRIPTION "autogenerate text mcpprotocol client plugin lib"
    EXPORT KTEXTADDONS
)

target_sources(
    mcpprotocolclientplugin
    PRIVATE
        mcpclientutils.h
        mcpclientutils.cpp
        sse/mcpclientsse.h
        sse/mcpclientsse.cpp
        sse/mcpclientsseplugininterface.h
        sse/mcpclientsseplugininterface.cpp
        stdio/mcpclientstdioplugininterface.cpp
        stdio/mcpclientstdioplugininterface.h
        stdio/mcpclientstdio.h
        stdio/mcpclientstdio.cpp
        streamablehttp/mcpclientstreamablehttpplugininterface.h
        streamablehttp/mcpclientstreamablehttpplugininterface.cpp
        streamablehttp/mcpclientstreamablehttp.h
        streamablehttp/mcpclientstreamablehttp.cpp
)

if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        mcpprotocolclientplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
generate_export_header(mcpprotocolclientplugin BASE_NAME mcpprotocolclientplugin)

target_link_libraries(
    mcpprotocolclientplugin
    PUBLIC
        KF6::TextAutoGenerateTextMcpProtocolCore
    PRIVATE
        Qt::Network
        KF6::I18n
        KF6::CoreAddons
)

if(ENABLE_PCH)
    target_precompile_headers(
        mcpprotocolclientplugin
        PRIVATE
            <QObject>
            <QUrl>
            <QLoggingCategory>
            <QMap>
    )
endif()

set_target_properties(
    mcpprotocolclientplugin
    PROPERTIES
        VERSION
            0
        SOVERSION
            0
)

install(
    TARGETS
        mcpprotocolclientplugin
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
    LIBRARY
        NAMELINK_SKIP
)

######
kcoreaddons_add_plugin(autogeneratetext_mcpprotocolclientplugin INSTALL_NAMESPACE kf6/textautogeneratetext/mcpprotocol)
ecm_qt_declare_logging_category(autogeneratetext_mcpprotocolclientplugin
    HEADER autogeneratetext_mcpprotocolclientplugin_debug.h
    IDENTIFIER AUTOGENERATETEXT_MCPPROTOCOLCLIENT_PLUGIN_LOG
    CATEGORY_NAME org.kde.kf.autogeneratetext.mcpprotocolclientplugin
    DESCRIPTION "autogenerate text mcpprotocol client plugin"
    EXPORT KTEXTADDONS
)

target_sources(
    autogeneratetext_mcpprotocolclientplugin
    PRIVATE
        mcpclientplugin.h
        mcpclientplugin.cpp
)

target_link_libraries(
    autogeneratetext_mcpprotocolclientplugin
    PRIVATE
        KF6::TextAutoGenerateTextMcpProtocolCore
        KF6::CoreAddons
        mcpprotocolclientplugin
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()
