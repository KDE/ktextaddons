# SPDX-License-Identifier: BSD-3-Clause
# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

macro(add_textautogenerate_widgets_tags_unittest _source)
    get_filename_component(_name ${_source} NAME_WE)
    ecm_add_test(${_source} ${_name}.h TEST_NAME ${_name}
        NAME_PREFIX "textautogenerate-widget-tags-"
        LINK_LIBRARIES Qt::Test KF6::TextAutoGenerateText KF6::WidgetsAddons
    )
endmacro()

add_textautogenerate_widgets_tags_unittest(textautogeneratetagwidgettest.cpp)
add_textautogenerate_widgets_tags_unittest(textautogeneratetagdialogtest.cpp)
add_textautogenerate_widgets_tags_unittest(textautogeneratemanagetagswidgettest.cpp)
add_textautogenerate_widgets_tags_unittest(textautogeneratemanagetagsdialogtest.cpp)
add_textautogenerate_widgets_tags_unittest(textautogeneratetagsmenutest.cpp)
add_textautogenerate_widgets_tags_unittest(textautogenerateselecttagscomboboxtest.cpp)
