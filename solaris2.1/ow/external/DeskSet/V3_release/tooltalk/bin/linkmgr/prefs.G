;GIL-2
(
(
	:type                   :menu
	:name                   link_rname_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           rname_menu_handler
	:menu-title             ""
	:menu-item-labels       ("unspecified" )
	:menu-item-label-types  (:string )
	:menu-item-defaults     (nil )
	:menu-item-handlers     (nil )
	:menu-item-menus        (nil )
	:menu-item-colors       ("" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   win
	:owner                  nil
	:width                  358
	:height                 900
	:background-color       ""
	:foreground-color       ""
	:label                  "Link Manager:  User Preferences"
	:label-type             :string
	:mapped                 nil
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           prefs_win_done
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   top_ctrls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      0
	:width                  350
	:height                 30
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   cat_setting
	:owner                  top_ctrls
	:help                   ""
	:x                      8
	:y                      4
	:width                  267
	:height                 23
	:value-x                79
	:value-y                4
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:rows                   1
	:columns                0
	:label                  "Category:"
	:label-type             :string
	:notify-handler         prefs_link_cat_setting_notify
	:event-handler          nil
	:events                 ()
	:choices                ("Link Creation Template" "Anchor Creation Template" "Edit Relationship Menu" )
	:choice-label-types     (:string :string :string )
	:choice-colors          ("" "" "" )
	:user-data              ()
)
(
	:type                   :control-area
	:name                   link_ctrls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      30
	:width                  350
	:height                 270
	:background-color       ""
	:foreground-color       ""
	:show-border            t
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_rname_button
	:owner                  link_ctrls
	:help                   ""
	:x                      8
	:y                      16
	:constant-width         t
	:button-type            :abbreviated
	:width                  85
	:height                 15
	:foreground-color       ""
	:label                  "Relationship:"
	:label-type             :string
	:menu                   link_rname_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   link_rname_text
	:owner                  link_ctrls
	:help                   ""
	:x                      124
	:y                      16
	:width                  200
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:value-x                124
	:value-y                16
	:layout-type            :horizontal
	:value-length           25
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   message1
	:owner                  link_ctrls
	:help                   ""
	:x                      8
	:y                      46
	:width                  164
	:height                 13
	:foreground-color       ""
	:label                  "Custom Link Properties:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   link_list
	:owner                  link_ctrls
	:help                   ""
	:x                      8
	:y                      66
	:width                  300
	:height                 92
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:rows                   4
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         prefs_custom_list_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_list_add_button
	:owner                  link_ctrls
	:help                   ""
	:x                      30
	:y                      164
	:constant-width         nil
	:button-type            :normal
	:width                  42
	:height                 19
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_custom_add_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_list_delete_button
	:owner                  link_ctrls
	:help                   ""
	:x                      78
	:y                      164
	:constant-width         nil
	:button-type            :normal
	:width                  57
	:height                 19
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_custom_delete_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_list_change_button
	:owner                  link_ctrls
	:help                   ""
	:x                      141
	:y                      164
	:constant-width         nil
	:button-type            :normal
	:width                  64
	:height                 19
	:foreground-color       ""
	:label                  "Change"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_custom_change_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_add_example_button
	:owner                  link_ctrls
	:help                   ""
	:x                      238
	:y                      164
	:constant-width         nil
	:button-type            :normal
	:width                  104
	:height                 19
	:foreground-color       ""
	:label                  "Add Examples"
	:label-type             :string
	:menu                   nil
	:notify-handler         add_examples_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   link_name_text
	:owner                  link_ctrls
	:help                   ""
	:x                      8
	:y                      190
	:width                  290
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Name:"
	:label-type             :string
	:value-x                59
	:value-y                190
	:layout-type            :horizontal
	:value-length           30
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   link_value_text
	:owner                  link_ctrls
	:help                   ""
	:x                      8
	:y                      210
	:width                  290
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Value:"
	:label-type             :string
	:value-x                59
	:value-y                210
	:layout-type            :horizontal
	:value-length           30
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_apply_button
	:owner                  link_ctrls
	:help                   ""
	:x                      104
	:y                      240
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_apply_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_reset_button
	:owner                  link_ctrls
	:help                   ""
	:x                      169
	:y                      240
	:constant-width         nil
	:button-type            :normal
	:width                  51
	:height                 19
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_reset_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   node_ctrls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      310
	:width                  350
	:height                 270
	:background-color       ""
	:foreground-color       ""
	:show-border            t
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   message2
	:owner                  node_ctrls
	:help                   ""
	:x                      8
	:y                      16
	:width                  182
	:height                 13
	:foreground-color       ""
	:label                  "Custom Anchor Properties:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   node_list
	:owner                  node_ctrls
	:help                   ""
	:x                      8
	:y                      36
	:width                  300
	:height                 92
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:rows                   4
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         prefs_custom_list_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_list_add_button
	:owner                  node_ctrls
	:help                   ""
	:x                      30
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  42
	:height                 19
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_custom_add_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_list_delete_button
	:owner                  node_ctrls
	:help                   ""
	:x                      78
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  57
	:height                 19
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_custom_delete_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_list_change_button
	:owner                  node_ctrls
	:help                   ""
	:x                      141
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  64
	:height                 19
	:foreground-color       ""
	:label                  "Change"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_custom_change_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_add_example_button
	:owner                  node_ctrls
	:help                   ""
	:x                      238
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  104
	:height                 19
	:foreground-color       ""
	:label                  "Add Examples"
	:label-type             :string
	:menu                   nil
	:notify-handler         add_examples_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   node_name_text
	:owner                  node_ctrls
	:help                   ""
	:x                      8
	:y                      160
	:width                  290
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Name:"
	:label-type             :string
	:value-x                59
	:value-y                160
	:layout-type            :horizontal
	:value-length           30
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   node_value_text
	:owner                  node_ctrls
	:help                   ""
	:x                      8
	:y                      180
	:width                  290
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Value:"
	:label-type             :string
	:value-x                59
	:value-y                180
	:layout-type            :horizontal
	:value-length           30
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_apply_button
	:owner                  node_ctrls
	:help                   ""
	:x                      104
	:y                      240
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_apply_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_reset_button
	:owner                  node_ctrls
	:help                   ""
	:x                      169
	:y                      240
	:constant-width         nil
	:button-type            :normal
	:width                  51
	:height                 19
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:menu                   nil
	:notify-handler         prefs_reset_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   menu_ctrls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      590
	:width                  350
	:height                 270
	:background-color       ""
	:foreground-color       ""
	:show-border            t
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   menu_rname_list
	:owner                  menu_ctrls
	:help                   ""
	:x                      8
	:y                      16
	:width                  230
	:height                 145
	:foreground-color       ""
	:label                  "Relationship Labels:"
	:label-type             :string
	:layout-type            :vertical
	:rows                   6
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         menu_rname_list_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   menu_rname_text
	:owner                  menu_ctrls
	:help                   ""
	:x                      8
	:y                      176
	:width                  249
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Label:"
	:label-type             :string
	:value-x                58
	:value-y                176
	:layout-type            :horizontal
	:value-length           25
	:stored-length          1024
	:read-only              nil
	:notify-handler         menu_rname_text_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   menu_add_button
	:owner                  menu_ctrls
	:help                   ""
	:x                      48
	:y                      204
	:constant-width         nil
	:button-type            :normal
	:width                  42
	:height                 19
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:menu                   nil
	:notify-handler         menu_add_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   menu_delete_button
	:owner                  menu_ctrls
	:help                   ""
	:x                      96
	:y                      204
	:constant-width         nil
	:button-type            :normal
	:width                  57
	:height                 19
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:menu                   nil
	:notify-handler         menu_delete_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   menu_defaults_button
	:owner                  menu_ctrls
	:help                   ""
	:x                      238
	:y                      204
	:constant-width         nil
	:button-type            :normal
	:width                  104
	:height                 19
	:foreground-color       ""
	:label                  "Add Examples"
	:label-type             :string
	:menu                   nil
	:notify-handler         menu_defaults_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
