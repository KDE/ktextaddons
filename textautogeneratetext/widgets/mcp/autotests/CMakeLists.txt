# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

macro(add_textautogenerate_widgets_mcp_unittest _source)
    get_filename_component(_name ${_source} NAME_WE)
    ecm_add_test(${_source} ${_name}.h TEST_NAME ${_name}
        NAME_PREFIX "textautogenerate-widget-mcp-"
        LINK_LIBRARIES Qt::Test KF6::TextAutoGenerateText KF6::TextAutoGenerateTextMcpProtocolCore
    )
endmacro()

add_textautogenerate_widgets_mcp_unittest(textautogenerateelicitationwidgettest.cpp)
add_textautogenerate_widgets_mcp_unittest(textautogenerateelicitationdialogtest.cpp)
add_textautogenerate_widgets_mcp_unittest(textautogeneratesamplingdialogtest.cpp)
add_textautogenerate_widgets_mcp_unittest(textautogeneratemcpservertoolswidgettest.cpp)
add_textautogenerate_widgets_mcp_unittest(textautogenerateconfiguremcpserversdialogtest.cpp)
