;GIL-2
(
(
	:type                   :base-window
	:name                   win
	:owner                  nil
	:width                  281
	:height                 160
	:background-color       ""
	:foreground-color       ""
	:label                  "Note Manager"
	:label-type             :string
	:mapped                 t
	:show-footer            nil
	:resizable              nil
	:icon-file              "notemgr.icon"
	:icon-mask-file         "notemgr.icon.mask"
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
	:width                  281
	:height                 160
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
	:name                   new_note_button
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  77
	:height                 19
	:foreground-color       ""
	:label                  "New Note"
	:label-type             :string
	:menu                   nil
	:notify-handler         notemgr_new_note_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   open_notes_button
	:owner                  ctrls
	:help                   ""
	:x                      180
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  83
	:height                 19
	:foreground-color       ""
	:label                  "Open Note"
	:label-type             :string
	:menu                   nil
	:notify-handler         notemgr_open_notes_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   end_at_new_note_button
	:owner                  ctrls
	:help                   ""
	:x                      12
	:y                      32
	:constant-width         nil
	:button-type            :normal
	:width                  160
	:height                 19
	:foreground-color       ""
	:label                  "End Link at a New Note"
	:label-type             :string
	:menu                   nil
	:notify-handler         notemgr_end_at_new_note_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   delete_notes_button
	:owner                  ctrls
	:help                   ""
	:x                      180
	:y                      32
	:constant-width         nil
	:button-type            :normal
	:width                  89
	:height                 19
	:foreground-color       ""
	:label                  "Delete Note"
	:label-type             :string
	:menu                   nil
	:notify-handler         notemgr_delete_notes_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   note_list
	:owner                  ctrls
	:help                   ""
	:x                      13
	:y                      60
	:width                  235
	:height                 91
	:foreground-color       ""
	:label                  "0 Notes"
	:label-type             :string
	:layout-type            :vertical
	:rows                   3
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         notemgr_note_list_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
