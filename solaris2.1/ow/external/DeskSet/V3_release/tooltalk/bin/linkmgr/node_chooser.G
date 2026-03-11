;GIL-2
(
(
	:type                   :popup-window
	:name                   win
	:owner                  nil
	:width                  261
	:height                 163
	:background-color       ""
	:foreground-color       ""
	:label                  "Anchor Chooser"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              nil
	:pinned                 nil
	:done-handler           node_chooser_win_done
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   ctrls
	:owner                  win
	:help                   "This is the part of the Anchor Chooser pop-up which displays lists of anchors for you to choose from, and buttons for either starting/ending the session link or canceling this link-start/end operation."
	:x                      0
	:y                      0
	:width                  261
	:height                 163
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   node_list
	:owner                  ctrls
	:help                   "This is a list of all the nodes that are in your current selection.  Choosing one of the nodes causes its associated inks to be displayed in the list to the right."
	:x                      16
	:y                      16
	:width                  200
	:height                 109
	:foreground-color       ""
	:label                  "Anchors"
	:label-type             :string
	:layout-type            :vertical
	:rows                   4
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         node_chooser_node_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :button
	:name                   node_button
	:owner                  ctrls
	:help                   "Click here to follow the selected link."
	:x                      36
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  76
	:height                 19
	:foreground-color       ""
	:label                  "Start Link"
	:label-type             :string
	:menu                   nil
	:notify-handler         node_chooser_node_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   cancel_button
	:owner                  ctrls
	:help                   ""
	:x                      152
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  59
	:height                 19
	:foreground-color       ""
	:label                  "Cancel"
	:label-type             :string
	:menu                   nil
	:notify-handler         node_chooser_cancel_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
