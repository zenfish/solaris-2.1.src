;GIL-2
(
(
	:type                   :menu
	:name                   relationship_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           relationship_menu_handler
	:menu-title             "Relationship:"
	:menu-item-labels       ("Unspecified" )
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
	:width                  1025
	:height                 761
	:background-color       ""
	:foreground-color       ""
	:label                  "Link Manager:  Link/Anchor Properties"
	:label-type             :string
	:mapped                 nil
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           props_win_done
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
	:width                  496
	:height                 32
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
	:name                   general_custom_setting
	:owner                  top_ctrls
	:help                   "Select the category of properties that you want to view or modify."
	:x                      16
	:y                      4
	:width                  158
	:height                 23
	:value-x                88
	:value-y                4
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:rows                   1
	:columns                0
	:label                  "Category:"
	:label-type             :string
	:notify-handler         props_category_setting_notify
	:event-handler          nil
	:events                 ()
	:choices                ("General " "Custom" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   node_link_setting
	:owner                  top_ctrls
	:help                   ""
	:x                      240
	:y                      4
	:width                  111
	:height                 23
	:value-x                249
	:value-y                4
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         props_category_setting_notify
	:event-handler          nil
	:events                 ()
	:choices                ("Anchors" "Links" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:user-data              ()
)
(
	:type                   :control-area
	:name                   link_ctrls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      32
	:width                  500
	:height                 315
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
	:name                   link_sheet_node_list
	:owner                  link_ctrls
	:help                   "This is a list of all the nodes that are in your current selection.  Choosing one of the nodes causes its associated inks to be displayed in the list to the right."
	:x                      16
	:y                      8
	:width                  200
	:height                 91
	:foreground-color       ""
	:label                  "Anchors:"
	:label-type             :string
	:layout-type            :vertical
	:rows                   3
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         props_node_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   link_list
	:owner                  link_ctrls
	:help                   "This is a list of the links associated with the node selected in the list on the left.  Select the link whose properties you wish to view or modify."
	:x                      256
	:y                      8
	:width                  200
	:height                 91
	:foreground-color       ""
	:label                  "Links to Anchors:"
	:label-type             :string
	:layout-type            :vertical
	:rows                   3
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         props_link_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   link_sheet_this_node_text
	:owner                  link_ctrls
	:help                   ""
	:x                      12
	:y                      120
	:width                  217
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Label:"
	:label-type             :string
	:value-x                61
	:value-y                120
	:layout-type            :horizontal
	:value-length           21
	:stored-length          512
	:read-only              nil
	:notify-handler         props_this_node_text_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   other_node_text
	:owner                  link_ctrls
	:help                   ""
	:x                      252
	:y                      120
	:width                  217
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Label:"
	:label-type             :string
	:value-x                301
	:value-y                120
	:layout-type            :horizontal
	:value-length           21
	:stored-length          255
	:read-only              nil
	:notify-handler         props_other_node_text_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_sheet_node_doc_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      12
	:y                      140
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "File:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_sheet_doc_name_message
	:owner                  link_ctrls
	:help                   ""
	:x                      56
	:y                      140
	:width                  85
	:height                 13
	:foreground-color       ""
	:label                  "linkmgr.ptype"
	:label-type             :string
	:label-bold             nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   other_node_doc_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      252
	:y                      140
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "File:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   other_node_doc_name_message
	:owner                  link_ctrls
	:help                   ""
	:x                      304
	:y                      140
	:width                  85
	:height                 13
	:foreground-color       ""
	:label                  "linkmgr.ptype"
	:label-type             :string
	:label-bold             nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_sheet_node_glyph_message
	:owner                  link_ctrls
	:help                   ""
	:x                      68
	:y                      164
	:width                  0
	:height                 0
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   other_node_glyph_message
	:owner                  link_ctrls
	:help                   ""
	:x                      312
	:y                      164
	:width                  0
	:height                 0
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   node_owner_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      12
	:y                      170
	:width                  100
	:height                 13
	:foreground-color       ""
	:label                  "Anchor Owner:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   node_owner_message
	:owner                  link_ctrls
	:help                   ""
	:x                      128
	:y                      170
	:width                  34
	:height                 13
	:foreground-color       ""
	:label                  "holtz"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_owner_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      252
	:y                      170
	:width                  82
	:height                 13
	:foreground-color       ""
	:label                  "Link Owner:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_owner_message
	:owner                  link_ctrls
	:help                   ""
	:x                      348
	:y                      170
	:width                  34
	:height                 13
	:foreground-color       ""
	:label                  "holtz"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   node_created_date_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      12
	:y                      190
	:width                  107
	:height                 13
	:foreground-color       ""
	:label                  "Anchor Created:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   node_created_date_message
	:owner                  link_ctrls
	:help                   ""
	:x                      128
	:y                      190
	:width                  84
	:height                 13
	:foreground-color       ""
	:label                  "Sep 15 13:20"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_created_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      252
	:y                      190
	:width                  89
	:height                 13
	:foreground-color       ""
	:label                  "Link Created:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_created_date_message
	:owner                  link_ctrls
	:help                   ""
	:x                      348
	:y                      190
	:width                  84
	:height                 13
	:foreground-color       ""
	:label                  "Sep 15 13:20"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_type_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      252
	:y                      210
	:width                  71
	:height                 13
	:foreground-color       ""
	:label                  "Link Type:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_type_name_message
	:owner                  link_ctrls
	:help                   ""
	:x                      348
	:y                      210
	:width                  74
	:height                 13
	:foreground-color       ""
	:label                  "Navigation"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   relationship_label_message
	:owner                  link_ctrls
	:help                   ""
	:x                      252
	:y                      230
	:width                  125
	:height                 13
	:foreground-color       ""
	:label                  "Link Relationship:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   relationship_text
	:owner                  link_ctrls
	:help                   ""
	:x                      266
	:y                      246
	:width                  160
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:value-x                275
	:value-y                246
	:layout-type            :horizontal
	:value-length           20
	:stored-length          260
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   relationship_button
	:owner                  link_ctrls
	:help                   ""
	:x                      240
	:y                      248
	:constant-width         nil
	:button-type            :abbreviated
	:width                  20
	:height                 15
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:menu                   relationship_menu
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
	:x                      190
	:y                      285
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         props_apply_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_reset_button
	:owner                  link_ctrls
	:help                   ""
	:x                      255
	:y                      285
	:constant-width         nil
	:button-type            :normal
	:width                  51
	:height                 19
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:menu                   nil
	:notify-handler         props_reset_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   node_custom_controls
	:owner                  win
	:help                   ""
	:x                      510
	:y                      32
	:width                  500
	:height                 315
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
	:name                   node_custom_list_message
	:owner                  node_custom_controls
	:help                   ""
	:x                      80
	:y                      8
	:width                  179
	:height                 13
	:foreground-color       ""
	:label                  "Custom Anchor Properties"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   node_custom_list_message1
	:owner                  node_custom_controls
	:help                   ""
	:x                      80
	:y                      28
	:width                  51
	:height                 13
	:foreground-color       ""
	:label                  "Anchor:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   node_custom_label_message
	:owner                  node_custom_controls
	:help                   ""
	:x                      140
	:y                      28
	:width                  138
	:height                 13
	:foreground-color       ""
	:label                  "(node label goes here) "
	:label-type             :string
	:label-bold             nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   node_custom_list
	:owner                  node_custom_controls
	:help                   ""
	:x                      80
	:y                      72
	:width                  300
	:height                 110
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:layout-type            :vertical
	:rows                   5
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         custom_list_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_custom_add_button
	:owner                  node_custom_controls
	:help                   ""
	:x                      140
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  42
	:height                 19
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:menu                   nil
	:notify-handler         custom_add_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_custom_delete_button
	:owner                  node_custom_controls
	:help                   ""
	:x                      188
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  57
	:height                 19
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:menu                   nil
	:notify-handler         custom_delete_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_custom_change_button
	:owner                  node_custom_controls
	:help                   ""
	:x                      251
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  64
	:height                 19
	:foreground-color       ""
	:label                  "Change"
	:label-type             :string
	:menu                   nil
	:notify-handler         custom_change_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   node_custom_name_text
	:owner                  node_custom_controls
	:help                   ""
	:x                      80
	:y                      216
	:width                  330
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Name:"
	:label-type             :string
	:value-x                131
	:value-y                216
	:layout-type            :horizontal
	:value-length           35
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   node_custom_value_text
	:owner                  node_custom_controls
	:help                   ""
	:x                      80
	:y                      236
	:width                  330
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Value:"
	:label-type             :string
	:value-x                131
	:value-y                236
	:layout-type            :horizontal
	:value-length           35
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_custom_apply_button
	:owner                  node_custom_controls
	:help                   ""
	:x                      190
	:y                      285
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         props_apply_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   node_custom_reset_button
	:owner                  node_custom_controls
	:help                   ""
	:x                      255
	:y                      285
	:constant-width         nil
	:button-type            :normal
	:width                  51
	:height                 19
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:menu                   nil
	:notify-handler         props_reset_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   link_custom_controls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      370
	:width                  500
	:height                 315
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
	:name                   link_custom_list_message
	:owner                  link_custom_controls
	:help                   ""
	:x                      80
	:y                      8
	:width                  161
	:height                 13
	:foreground-color       ""
	:label                  "Custom Link Properties"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_custom_list_message1
	:owner                  link_custom_controls
	:help                   ""
	:x                      80
	:y                      28
	:width                  33
	:height                 13
	:foreground-color       ""
	:label                  "Link:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_custom_this_message
	:owner                  link_custom_controls
	:help                   ""
	:x                      124
	:y                      28
	:width                  198
	:height                 13
	:foreground-color       ""
	:label                  "This: the node label of this node"
	:label-type             :string
	:label-bold             nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   link_custom_other_message
	:owner                  link_custom_controls
	:help                   ""
	:x                      124
	:y                      48
	:width                  278
	:height                 13
	:foreground-color       ""
	:label                  "Other: the label for the node at the other end"
	:label-type             :string
	:label-bold             nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   link_custom_list
	:owner                  link_custom_controls
	:help                   ""
	:x                      80
	:y                      72
	:width                  300
	:height                 110
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:layout-type            :vertical
	:rows                   5
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         custom_list_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_custom_add_button
	:owner                  link_custom_controls
	:help                   ""
	:x                      140
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  42
	:height                 19
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:menu                   nil
	:notify-handler         custom_add_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_custom_delete_button
	:owner                  link_custom_controls
	:help                   ""
	:x                      188
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  57
	:height                 19
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:menu                   nil
	:notify-handler         custom_delete_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_custom_change_button
	:owner                  link_custom_controls
	:help                   ""
	:x                      251
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  64
	:height                 19
	:foreground-color       ""
	:label                  "Change"
	:label-type             :string
	:menu                   nil
	:notify-handler         custom_change_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   link_custom_name_text
	:owner                  link_custom_controls
	:help                   ""
	:x                      80
	:y                      216
	:width                  330
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Name:"
	:label-type             :string
	:value-x                131
	:value-y                216
	:layout-type            :horizontal
	:value-length           35
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   link_custom_value_text
	:owner                  link_custom_controls
	:help                   ""
	:x                      80
	:y                      236
	:width                  330
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Value:"
	:label-type             :string
	:value-x                131
	:value-y                236
	:layout-type            :horizontal
	:value-length           35
	:stored-length          1024
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_custom_apply_button
	:owner                  link_custom_controls
	:help                   ""
	:x                      190
	:y                      285
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         props_apply_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_custom_reset_button
	:owner                  link_custom_controls
	:help                   ""
	:x                      255
	:y                      285
	:constant-width         nil
	:button-type            :normal
	:width                  51
	:height                 19
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:menu                   nil
	:notify-handler         props_reset_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
