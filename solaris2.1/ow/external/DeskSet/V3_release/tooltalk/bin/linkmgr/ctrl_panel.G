;GIL-2
(
(
	:type                   :menu
	:name                   tools_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Tools"
	:menu-item-labels       ("Previewer..." "User Preferences..." )
	:menu-item-label-types  (:string :string )
	:menu-item-defaults     (t nil )
	:menu-item-handlers     (ctrl_panel_tools_preview ctrl_panel_tools_preferences )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :menu
	:name                   filter_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :exclusive
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Show Symbols" "Hide Symbols" "Hide Third-Party Symbols" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-defaults     (nil nil nil )
	:menu-item-handlers     (filter_show_all_handler filter_hide_all_handler filter_hide_third_party_handler )
	:menu-item-menus        (nil nil nil )
	:menu-item-colors       ("" "" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :base-window
	:name                   win
	:owner                  nil
	:width                  390
	:height                 32
	:background-color       ""
	:foreground-color       ""
	:label                  "Link Manager"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              nil
	:icon-file              "linkmgr.icon"
	:icon-mask-file         "linkmgr.icon.mask"
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   ctrls
	:owner                  win
	:help                   "This is the part of the Link Manager window which contains the controls for issuing the Link Manager's commands and adjusting its settings."
	:x                      0
	:y                      0
	:width                  390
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
	:type                   :button
	:name                   tools_button
	:owner                  ctrls
	:help                   "This menu lists the available Link Utilities -- tools for centralized processing and management of links and nodes."
	:x                      16
	:y                      6
	:constant-width         nil
	:button-type            :normal
	:width                  64
	:height                 19
	:foreground-color       ""
	:label                  "Tools"
	:label-type             :string
	:menu                   tools_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 (:mouse :mouse-drag )
	:user-data              ()
)
(
	:type                   :button
	:name                   filter_button
	:owner                  ctrls
	:help                   ""
	:x                      94
	:y                      8
	:constant-width         nil
	:button-type            :abbreviated
	:width                  119
	:height                 15
	:foreground-color       ""
	:label                  "Anchor Filter:"
	:label-type             :string
	:menu                   filter_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   filter_msg
	:owner                  ctrls
	:help                   ""
	:x                      218
	:y                      8
	:width                  116
	:height                 13
	:foreground-color       ""
	:label                  "default filter name"
	:label-type             :string
	:label-bold             nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
