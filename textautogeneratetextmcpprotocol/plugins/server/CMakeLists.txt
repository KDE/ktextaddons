# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

add_library(mcpprotocolserverplugin)

ecm_qt_declare_logging_category(mcpprotocolserverplugin
    HEADER autogeneratetext_mcpprotocolserverplugin_lib_debug.h
    IDENTIFIER AUTOGENERATETEXT_MCPPROTOCOLSERVER_PLUGIN_LIB_LOG
    CATEGORY_NAME org.kde.kf.autogeneratetext.mcpprotocolserverplugin_lib
    DESCRIPTION "autogenerate text mcpprotocol server plugin lib"
    EXPORT KTEXTADDONS
)

target_sources(
    mcpprotocolserverplugin
    PRIVATE
        sse/mcpserversse.h
        sse/mcpserversse.cpp
        sse/mcpserversseplugininterface.h
        sse/mcpserversseplugininterface.cpp
        stdio/mcpserverstdioplugininterface.cpp
        stdio/mcpserverstdioplugininterface.h
        stdio/mcpserverstdio.h
        stdio/mcpserverstdio.cpp
        streamablehttp/mcpserverstreamhttpplugininterface.h
        streamablehttp/mcpserverstreamhttpplugininterface.cpp
        streamablehttp/mcpserverstreamablehttp.h
        streamablehttp/mcpserverstreamablehttp.cpp
)

if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        mcpprotocolserverplugin
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()
generate_export_header(mcpprotocolserverplugin BASE_NAME mcpprotocolserverplugin)

target_link_libraries(
    mcpprotocolserverplugin
    PUBLIC
        KF6::TextAutoGenerateTextMcpProtocolCore
    PRIVATE
        Qt::Network
        KF6::I18n
)

if(ENABLE_PCH)
    target_precompile_headers(
        mcpprotocolserverplugin
        PRIVATE
            <QObject>
            <QLoggingCategory>
    )
endif()

set_target_properties(
    mcpprotocolserverplugin
    PROPERTIES
        VERSION
            0
        SOVERSION
            0
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()

install(
    TARGETS
        mcpprotocolserverplugin
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
    LIBRARY
        NAMELINK_SKIP
)

######
kcoreaddons_add_plugin(autogeneratetext_mcpprotocolserverplugin INSTALL_NAMESPACE kf6/textautogeneratetext/mcpprotocol)

ecm_qt_declare_logging_category(autogeneratetext_mcpprotocolserverplugin
    HEADER autogeneratetext_mcpprotocolserverplugin_debug.h
    IDENTIFIER AUTOGENERATETEXT_MCPPROTOCOLSERVER_PLUGIN_LOG
    CATEGORY_NAME org.kde.kf.autogeneratetext.mcpprotocolserverplugin
    DESCRIPTION "autogenerate text mcpprotocol server plugin"
    EXPORT KTEXTADDONS
)

target_sources(
    autogeneratetext_mcpprotocolserverplugin
    PRIVATE
        mcpserverplugin.h
        mcpserverplugin.cpp
)

target_link_libraries(
    autogeneratetext_mcpprotocolserverplugin
    PRIVATE
        KF6::TextAutoGenerateTextMcpProtocolCore
        KF6::CoreAddons
        mcpprotocolserverplugin
)
