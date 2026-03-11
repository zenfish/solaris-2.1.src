;GIL-2
(
(
	:type                   :popup-window
	:name                   win
	:owner                  nil
	:width                  536
	:height                 166
	:background-color       ""
	:foreground-color       ""
	:label                  "Link/Anchor Chooser"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              nil
	:pinned                 nil
	:done-handler           nodelink_chooser_win_done
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   ctrls
	:owner                  win
	:help                   "This is the part of the Link Chooser panel which displays lists of nodes and links for you to choose from, and buttons for either following the chosen link or canceling this link-follow operation."
	:x                      0
	:y                      0
	:width                  536
	:height                 166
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
	:multiple-selections    t
	:selection-required     nil
	:menu                   nil
	:notify-handler         nodelink_chooser_node_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   link_list
	:owner                  ctrls
	:help                   ""
	:x                      256
	:y                      16
	:width                  250
	:height                 109
	:foreground-color       ""
	:label                  "Links"
	:label-type             :string
	:layout-type            :vertical
	:rows                   4
	:read-only              t
	:multiple-selections    t
	:selection-required     nil
	:menu                   nil
	:notify-handler         nodelink_chooser_link_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :button
	:name                   node_button
	:owner                  ctrls
	:help                   ""
	:x                      38
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  109
	:height                 19
	:foreground-color       ""
	:label                  "Delete Anchors"
	:label-type             :string
	:menu                   nil
	:notify-handler         nodelink_chooser_node_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   link_button
	:owner                  ctrls
	:help                   "Click here to follow the selected link."
	:x                      277
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  92
	:height                 19
	:foreground-color       ""
	:label                  "Delete Links"
	:label-type             :string
	:menu                   nil
	:notify-handler         nodelink_chooser_link_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   cancel_button
	:owner                  ctrls
	:help                   "Click here to cancel this operation."
	:x                      440
	:y                      136
	:constant-width         nil
	:button-type            :normal
	:width                  59
	:height                 19
	:foreground-color       ""
	:label                  "Cancel"
	:label-type             :string
	:menu                   nil
	:notify-handler         nodelink_chooser_cancel_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
