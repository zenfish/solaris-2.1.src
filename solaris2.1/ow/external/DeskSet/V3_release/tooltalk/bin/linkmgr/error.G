;GIL-2
(
(
	:type                   :popup-window
	:name                   win
	:owner                  nil
	:width                  478
	:height                 220
	:background-color       ""
	:foreground-color       ""
	:label                  "Link Manager:  Follow Link"
	:label-type             :string
	:mapped                 nil
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   ctrls
	:owner                  win
	:help                   ""
	:x                      0
	:y                      0
	:width                  478
	:height                 220
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   err_cant_find_msg
	:owner                  ctrls
	:help                   ""
	:x                      180
	:y                      12
	:width                  126
	:height                 13
	:foreground-color       ""
	:label                  "CANNOT FIND FILE"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   err_in_msg
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      40
	:width                  146
	:height                 13
	:foreground-color       ""
	:label                  "Looking in Directory: "
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   err_dir_msg
	:owner                  ctrls
	:help                   ""
	:x                      166
	:y                      40
	:width                  113
	:height                 13
	:foreground-color       ""
	:label                  "/home/files/foo"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   err_look_msg
	:owner                  ctrls
	:help                   ""
	:x                      103
	:y                      60
	:width                  53
	:height                 13
	:foreground-color       ""
	:label                  "For File:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   err_doc_msg
	:owner                  ctrls
	:help                   ""
	:x                      166
	:y                      60
	:width                  136
	:height                 13
	:foreground-color       ""
	:label                  "document-name.ext"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   err_setting
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      96
	:width                  187
	:height                 23
	:value-x                80
	:value-y                96
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "File Was:"
	:label-type             :string
	:notify-handler         err_seting_handler
	:event-handler          nil
	:events                 ()
	:choices                ("Moved" "Deleted" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   new_dir_text
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      128
	:width                  443
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "New Directory:"
	:label-type             :string
	:value-x                119
	:value-y                128
	:layout-type            :horizontal
	:value-length           42
	:stored-length          4096
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   new_file_text
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      152
	:width                  448
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "New File Name:"
	:label-type             :string
	:value-x                124
	:value-y                152
	:layout-type            :horizontal
	:value-length           42
	:stored-length          2048
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   err_fix_follow_button
	:owner                  ctrls
	:help                   ""
	:x                      104
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  116
	:height                 19
	:foreground-color       ""
	:label                  "Fix and Follow..."
	:label-type             :string
	:menu                   nil
	:notify-handler         err_fix_follow_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   err_fix_cancel_button
	:owner                  ctrls
	:help                   ""
	:x                      232
	:y                      190
	:constant-width         nil
	:button-type            :normal
	:width                  152
	:height                 19
	:foreground-color       ""
	:label                  "Fix and Cancel Follow"
	:label-type             :string
	:menu                   nil
	:notify-handler         err_fix_cancel_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
