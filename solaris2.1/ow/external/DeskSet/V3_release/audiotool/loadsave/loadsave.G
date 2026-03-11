;GIL-3
(
(
	:type                   :menu
	:name                   file_list_menu
	:help                   ""
	:columns                3
	:menu-type              :command
	:menu-handler           file_list_menu_notify
	:menu-title             "Audio Files"
	:menu-item-labels       ("Afile1" "Afile2" "Afile3" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-states       (:active :active :active )
	:menu-item-defaults     (nil nil nil )
	:initial-selections     (nil nil nil )
	:menu-item-handlers     (file_list_menu_select nil nil )
	:menu-item-menus        (nil nil nil )
	:menu-item-colors       ("" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (file_list_menu)
		:when                   (Notify )
		:to                     (file_list_menu)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_list_menu_notify)
		)
		(
		:from                   (file_list_menu "Afile1")
		:when                   (Notify )
		:to                     (file_list_menu "Afile1")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_list_menu_select)
		)
	)
)
(
	:type                   :popup-window
	:name                   Popup
	:owner                  nil
	:width                  418
	:height                 91
	:background-color       ""
	:foreground-color       ""
	:label                  "File Operations"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   Controls
	:owner                  Popup
	:help                   ""
	:x                      0
	:y                      0
	:width                  418
	:height                 91
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   file_list_menu
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   Dir_field
	:owner                  Controls
	:help                   "Name of directory to load/save audio file to/from.
"
	:x                      20
	:y                      10
	:width                  394
	:height                 15
	:value-x                94
	:value-y                10
	:value-length           40
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Directory:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         dir_field_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup Dir_field)
		:when                   (Notify )
		:to                     (Popup Dir_field)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (dir_field_notify)
		)
	)
)
(
	:type                   :text-field
	:name                   File_field
	:owner                  Controls
	:help                   "Name of audiot file to load/save.
"
	:x                      15
	:y                      33
	:width                  399
	:height                 15
	:value-x                94
	:value-y                33
	:value-length           40
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "File Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         file_field_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup File_field)
		:when                   (Notify )
		:to                     (Popup File_field)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_field_notify)
		)
	)
)
(
	:type                   :group
	:name                   FileNameFields
	:group-type             :column
	:members                (Dir_field File_field )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       8
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      15
	:vertical-offset        10
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Save_button
	:owner                  Controls
	:help                   "Save the currently edited audio file to the named file.
"
	:x                      112
	:y                      68
	:width                  46
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Save"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         save_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup Save_button)
		:when                   (Notify )
		:to                     (Popup Save_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (save_button_notify)
		)
	)
)
(
	:type                   :button
	:name                   Load_button
	:owner                  Controls
	:help                   "Load the named audio file, replacing the currently edited audio data.
"
	:x                      188
	:y                      68
	:width                  46
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Load"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         load_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup Load_button)
		:when                   (Notify )
		:to                     (Popup Load_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (load_button_notify)
		)
	)
)
(
	:type                   :button
	:name                   Import_button
	:owner                  Controls
	:help                   "Insert the named audio file at the current pointer position. If audio data is selected it will be replaced by the inserted data.
"
	:x                      264
	:y                      68
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Insert"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         import_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup Import_button)
		:when                   (Notify )
		:to                     (Popup Import_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (import_button_notify)
		)
	)
)
(
	:type                   :group
	:name                   FileButtons
	:group-type             :row
	:members                (Save_button Load_button Import_button )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     30
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :south
	:reference-point        :north
	:horizontal-offset      0
	:vertical-offset        20
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AllFileItems
	:group-type             :column
	:members                (FileNameFields FileButtons )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       20
	:anchor-object          Controls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      15
	:vertical-offset        10
	:user-data              ()
	:actions                ()
)
)
