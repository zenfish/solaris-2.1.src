;GIL-2
(
(
	:type                   :menu
	:name                   save_format_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           save_file
	:menu-title             ""
	:menu-item-labels       ("XView Icon" "X Bitmap" "Color X Pixmap" "Mono X Pixmap" )
	:menu-item-label-types  (:string :string :string :string )
	:menu-item-defaults     (nil nil nil nil )
	:menu-item-handlers     (save_icon save_xbm save_c_xpm save_m_xpm )
	:menu-item-menus        (nil nil nil nil )
	:menu-item-colors       ("" "" "" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   popup
	:owner                  nil
	:width                  381
	:height                 110
	:background-color       ""
	:foreground-color       ""
	:label                  "Icon Editor: File"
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
	:name                   controls
	:owner                  popup
	:help                   ""
	:x                      0
	:y                      0
	:width                  381
	:height                 110
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   dir_text
	:owner                  controls
	:help                   ""
	:x                      12
	:y                      4
	:width                  354
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Directory:"
	:label-type             :string
	:value-x                87
	:value-y                4
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         directory_notify_handler
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   file_text
	:owner                  controls
	:help                   ""
	:x                      46
	:y                      36
	:width                  316
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "File:"
	:label-type             :string
	:value-x                83
	:value-y                36
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         file_notify_handler
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   load_bt
	:owner                  controls
	:help                   ""
	:x                      96
	:y                      72
	:constant-width         nil
	:button-type            :normal
	:width                  46
	:height                 19
	:foreground-color       ""
	:label                  "Load"
	:label-type             :string
	:menu                   nil
	:notify-handler         load_file_item
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   save_bt
	:owner                  controls
	:help                   ""
	:x                      228
	:y                      72
	:constant-width         nil
	:button-type            :normal
	:width                  60
	:height                 19
	:foreground-color       ""
	:label                  "Save"
	:label-type             :string
	:menu                   save_format_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
