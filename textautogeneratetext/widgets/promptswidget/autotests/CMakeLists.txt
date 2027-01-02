# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

macro(add_textautogenerate_widgets_prompts_unittest _source)
    get_filename_component(_name ${_source} NAME_WE)
    ecm_add_test(${_source} ${_name}.h TEST_NAME ${_name}
        NAME_PREFIX "textautogenerate-widget-prompts-"
        LINK_LIBRARIES Qt::Test KF6::TextAutoGenerateText KF6::IconWidgets
    )
endmacro()

add_textautogenerate_widgets_prompts_unittest(textautogeneratepromptwidgettest.cpp)
add_textautogenerate_widgets_prompts_unittest(textautogenerateskillwidgettest.cpp)
add_textautogenerate_widgets_prompts_unittest(textautogenerateselectskillwidgettest.cpp)
add_textautogenerate_widgets_prompts_unittest(textautogenerateagentwidgettest.cpp)
add_textautogenerate_widgets_prompts_unittest(textautogenerateselectagentwidgettest.cpp)
add_textautogenerate_widgets_prompts_unittest(textautogeneratesearchpromptwidgettest.cpp)
