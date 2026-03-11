;GIL-2
(
(
	:type                   :menu
	:name                   node_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           previewer_node_menu_handler
	:menu-title             "Anchor"
	:menu-item-labels       ("Display" "Properties..." "Delete" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-defaults     (t nil nil )
	:menu-item-handlers     (previewer_node_display previewer_node_properties previewer_node_delete )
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
	:menu-handler           previewer_link_menu_handler
	:menu-title             "Link"
	:menu-item-labels       ("Follow" "Properties..." "Delete" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-defaults     (t nil nil )
	:menu-item-handlers     (previewer_link_follow previewer_link_properties previewer_link_delete )
	:menu-item-menus        (nil nil nil )
	:menu-item-colors       ("" "" "" )
	:pinnable               t
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   win
	:owner                  nil
	:width                  480
	:height                 122
	:background-color       ""
	:foreground-color       ""
	:label                  "Link Manager:  Previewer"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              t
	:pinned                 t
	:done-handler           previewer_win_done
	:event-handler          previewer_event_handler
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
	:width                  480
	:height                 122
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
	:y                      3
	:width                  150
	:height                 91
	:foreground-color       ""
	:label                  "Anchors"
	:label-type             :string
	:layout-type            :vertical
	:rows                   3
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         previewer_node_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   link_list
	:owner                  ctrls
	:help                   "This is a list of the links associated with the node selected in the list on the left.  Select the link whose properties you wish to view or modify."
	:x                      196
	:y                      3
	:width                  250
	:height                 91
	:foreground-color       ""
	:label                  "Links"
	:label-type             :string
	:layout-type            :vertical
	:rows                   3
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         previewer_link_list_notify
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :button
	:name                   node_button
	:owner                  ctrls
	:help                   ""
	:x                      16
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  74
	:height                 19
	:foreground-color       ""
	:label                  "Anchor"
	:label-type             :string
	:menu                   node_menu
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
	:x                      196
	:y                      100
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
)
