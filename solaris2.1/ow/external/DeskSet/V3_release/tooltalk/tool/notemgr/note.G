;GIL-2
(
(
	:type                   :menu
	:name                   note_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Note"
	:menu-item-labels       ("Save" "Restore" "Delete" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-defaults     (nil nil nil )
	:menu-item-handlers     (note_note_save note_note_restore note_note_delete )
	:menu-item-menus        (nil nil nil )
	:menu-item-colors       ("" "" "" )
	:pinnable               t
	:user-data              ()
)
(
	:type                   :menu
	:name                   link_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Link"
	:menu-item-labels       ("Follow" "Start" "End" "Properties" "Delete" )
	:menu-item-label-types  (:string :string :string :string :string )
	:menu-item-defaults     (t nil nil nil nil )
	:menu-item-handlers     (note_link_follow note_link_start note_link_end note_link_properties note_link_delete )
	:menu-item-menus        (nil nil nil nil nil )
	:menu-item-colors       ("" "" "" "" "" )
	:pinnable               t
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   win
	:owner                  nil
	:width                  400
	:height                 150
	:background-color       ""
	:foreground-color       ""
	:label                  "Note"
	:label-type             :string
	:mapped                 nil
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           note_win_done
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
	:width                  400
	:height                 40
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   note_button
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      11
	:constant-width         nil
	:button-type            :normal
	:width                  60
	:height                 19
	:foreground-color       ""
	:label                  "Note"
	:label-type             :string
	:menu                   note_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_button
	:owner                  ctrls
	:help                   ""
	:x                      84
	:y                      11
	:constant-width         nil
	:button-type            :normal
	:width                  57
	:height                 19
	:foreground-color       ""
	:label                  "Link"
	:label-type             :string
	:menu                   link_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   notelabel_text
	:owner                  ctrls
	:help                   ""
	:x                      152
	:y                      13
	:width                  228
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Title:"
	:label-type             :string
	:value-x                196
	:value-y                13
	:layout-type            :horizontal
	:value-length           23
	:stored-length          1024
	:read-only              nil
	:notify-handler         note_label_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-pane
	:name                   textpane
	:owner                  win
	:help                   ""
	:x                      0
	:y                      40
	:width                  400
	:height                 110
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:read-only              nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
