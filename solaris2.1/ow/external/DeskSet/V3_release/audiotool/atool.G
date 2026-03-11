;GIL-3
(
(
	:type                   :menu
	:name                   File_menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "File"
	:menu-item-labels       ("Load..." "Save" "Save As..." "Include File..." )
	:menu-item-label-types  (:string :string :string :string )
	:menu-item-states       (:active :active :active :active )
	:menu-item-defaults     (t nil nil nil )
	:initial-selections     (nil nil nil nil )
	:menu-item-handlers     (file_load_event file_save_event file_saveas_event file_insert_event )
	:menu-item-menus        (nil nil nil nil )
	:menu-item-colors       ("" "" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (File_menu "Load...")
		:when                   (Notify )
		:to                     (File_menu "Load...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_load_event)
		)
		(
		:from                   (File_menu "Save")
		:when                   (Notify )
		:to                     (File_menu "Save")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_save_event)
		)
		(
		:from                   (File_menu "Save As...")
		:when                   (Notify )
		:to                     (File_menu "Save As...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_saveas_event)
		)
		(
		:from                   (File_menu "Include File...")
		:when                   (Notify )
		:to                     (File_menu "Include File...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (file_insert_event)
		)
	)
)
(
	:type                   :menu
	:name                   Volume_menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Volume"
	:menu-item-labels       ("Play..." "Record..." )
	:menu-item-label-types  (:string :string )
	:menu-item-states       (:active :active )
	:menu-item-defaults     (nil nil )
	:initial-selections     (nil nil )
	:menu-item-handlers     (volume_play_select volume_record_select )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (Volume_menu "Play...")
		:when                   (Notify )
		:to                     (Volume_menu "Play...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (volume_play_select)
		)
		(
		:from                   (Volume_menu "Record...")
		:when                   (Notify )
		:to                     (Volume_menu "Record...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (volume_record_select)
		)
	)
)
(
	:type                   :menu
	:name                   Edit_Delete_menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Delete"
	:menu-item-labels       ("Selection" "Unselected" "All Silence" "Silent Ends" )
	:menu-item-label-types  (:string :string :string :string )
	:menu-item-states       (:active :active :active :active )
	:menu-item-defaults     (nil nil nil nil )
	:initial-selections     (nil nil nil nil )
	:menu-item-handlers     (edit_delete_event edit_delete_unselect_event edit_delete_all_silence_event edit_delete_silent_ends_event )
	:menu-item-menus        (nil nil nil nil )
	:menu-item-colors       ("" "" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (Edit_Delete_menu "Selection")
		:when                   (Notify )
		:to                     (Edit_Delete_menu "Selection")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_event)
		)
		(
		:from                   (Edit_Delete_menu "Unselected")
		:when                   (Notify )
		:to                     (Edit_Delete_menu "Unselected")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_unselect_event)
		)
		(
		:from                   (Edit_Delete_menu "All Silence")
		:when                   (Notify )
		:to                     (Edit_Delete_menu "All Silence")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_all_silence_event)
		)
		(
		:from                   (Edit_Delete_menu "Silent Ends")
		:when                   (Notify )
		:to                     (Edit_Delete_menu "Silent Ends")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_silent_ends_event)
		)
	)
)
(
	:type                   :menu
	:name                   Edit_Undo_Menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Undo"
	:menu-item-labels       ("Last Edit" "All Edits" )
	:menu-item-label-types  (:string :string )
	:menu-item-states       (:active :active )
	:menu-item-defaults     (nil nil )
	:initial-selections     (nil nil )
	:menu-item-handlers     (edit_undo_event edit_undo_all_event )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
	:actions                (
		(
		:from                   (Edit_Undo_Menu "Last Edit")
		:when                   (Notify )
		:to                     (Edit_Undo_Menu "Last Edit")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_undo_event)
		)
		(
		:from                   (Edit_Undo_Menu "All Edits")
		:when                   (Notify )
		:to                     (Edit_Undo_Menu "All Edits")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_undo_all_event)
		)
	)
)
(
	:type                   :menu
	:name                   Edit_Redo_Menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Redo"
	:menu-item-labels       ("Last Undo" "All Undos" )
	:menu-item-label-types  (:string :string )
	:menu-item-states       (:active :active )
	:menu-item-defaults     (nil nil )
	:initial-selections     (nil nil )
	:menu-item-handlers     (edit_redo_event edit_redo_all_event )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
	:actions                (
		(
		:from                   (Edit_Redo_Menu "Last Undo")
		:when                   (Notify )
		:to                     (Edit_Redo_Menu "Last Undo")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_redo_event)
		)
		(
		:from                   (Edit_Redo_Menu "All Undos")
		:when                   (Notify )
		:to                     (Edit_Redo_Menu "All Undos")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_redo_all_event)
		)
	)
)
(
	:type                   :menu
	:name                   Edit_menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Edit"
	:menu-item-labels       ("Again" "Clear" "Undo" "Redo" " " "Cut" "Copy" "Paste" "Delete" "Select All" " " "Properties..." )
	:menu-item-label-types  (:string :string :string :string :string :string :string :string :string :string :string :string )
	:menu-item-states       (:active :active :active :active :inactive :active :active :active :active :active :inactive :active )
	:menu-item-defaults     (nil nil nil nil nil nil nil nil nil t nil nil )
	:initial-selections     (nil nil nil nil nil nil nil nil nil nil nil nil )
	:menu-item-handlers     (edit_again_event edit_clear_event nil nil nil edit_cut_event edit_copy_event edit_paste_event edit_delete_event edit_select_all_event nil edit_menu_props_select )
	:menu-item-menus        (nil nil Edit_Undo_Menu Edit_Redo_Menu nil nil nil nil Edit_Delete_menu nil nil nil )
	:menu-item-colors       ("" "" "" "" "" "" "" "" "" "" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (Edit_menu "Again")
		:when                   (Notify )
		:to                     (Edit_menu "Again")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_again_event)
		)
		(
		:from                   (Edit_menu "Clear")
		:when                   (Notify )
		:to                     (Edit_menu "Clear")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_clear_event)
		)
		(
		:from                   (Edit_menu "Cut")
		:when                   (Notify )
		:to                     (Edit_menu "Cut")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_cut_event)
		)
		(
		:from                   (Edit_menu "Copy")
		:when                   (Notify )
		:to                     (Edit_menu "Copy")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_copy_event)
		)
		(
		:from                   (Edit_menu "Paste")
		:when                   (Notify )
		:to                     (Edit_menu "Paste")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_paste_event)
		)
		(
		:from                   (Edit_menu "Delete")
		:when                   (Notify )
		:to                     (Edit_menu "Delete")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_event)
		)
		(
		:from                   (Edit_menu "Select All")
		:when                   (Notify )
		:to                     (Edit_menu "Select All")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_select_all_event)
		)
		(
		:from                   (Edit_menu "Properties...")
		:when                   (Notify )
		:to                     (Edit_menu "Properties...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_menu_props_select)
		)
	)
)
(
	:type                   :menu
	:name                   Canvas_menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Reset Pointer" "Clear" "Delete Unselected" "Delete All Silence" "Delete Silent Ends" "Select All" )
	:menu-item-label-types  (:string :string :string :string :string :string )
	:menu-item-states       (:active :active :active :active :active :active )
	:menu-item-defaults     (nil nil nil nil nil nil )
	:initial-selections     (nil nil nil nil nil nil )
	:menu-item-handlers     (reset_menu_notify edit_clear_event edit_delete_unselect_event edit_delete_all_silence_event edit_delete_silent_ends_event edit_select_all_event )
	:menu-item-menus        (nil nil nil nil nil nil )
	:menu-item-colors       ("" "" "" "" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (Canvas_menu "Reset Pointer")
		:when                   (Notify )
		:to                     (Canvas_menu "Reset Pointer")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (reset_menu_notify)
		)
		(
		:from                   (Canvas_menu "Clear")
		:when                   (Notify )
		:to                     (Canvas_menu "Clear")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_clear_event)
		)
		(
		:from                   (Canvas_menu "Delete Unselected")
		:when                   (Notify )
		:to                     (Canvas_menu "Delete Unselected")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_unselect_event)
		)
		(
		:from                   (Canvas_menu "Delete All Silence")
		:when                   (Notify )
		:to                     (Canvas_menu "Delete All Silence")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_all_silence_event)
		)
		(
		:from                   (Canvas_menu "Delete Silent Ends")
		:when                   (Notify )
		:to                     (Canvas_menu "Delete Silent Ends")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_delete_silent_ends_event)
		)
		(
		:from                   (Canvas_menu "Select All")
		:when                   (Notify )
		:to                     (Canvas_menu "Select All")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (edit_select_all_event)
		)
	)
)
(
	:type                   :base-window
	:name                   Bframe
	:owner                  nil
	:width                  430
	:height                 160
	:background-color       ""
	:foreground-color       ""
	:label                  "AudioTool"
	:label-type             :string
	:initial-state          :open
	:show-footer            t
	:resizable              t
	:icon-file              "icon/AudioTool.icon"
	:icon-mask-file         "icon/AudioTool_mask.icon"
	:event-handler          bframe_event
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe)
		:when                   (AnyEvent )
		:to                     (Bframe)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (bframe_event)
		)
	)
)
(
	:type                   :control-area
	:name                   Left_border_controls
	:owner                  Bframe
	:help                   ""
	:x                      0
	:y                      0
	:width                  10
	:height                 160
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   Audio_tool_controls
	:owner                  Bframe
	:help                   "AudioTool play control panel
"
	:x                      9
	:y                      0
	:width                  421
	:height                 36
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   Cursor_label
	:owner                  Audio_tool_controls
	:help                   "Cursor Label
"
	:x                      243
	:y                      4
	:width                  43
	:height                 13
	:foreground-color       ""
	:label                  "Cursor:"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   Cursor_val
	:owner                  Audio_tool_controls
	:help                   "Cursor Value
"
	:x                      302
	:y                      4
	:width                  65
	:height                 13
	:foreground-color       ""
	:label                  "00:00:00.0"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   CursorTime
	:x                      243
	:y                      4
	:group-type             :row
	:members                (Cursor_label Cursor_val )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     16
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -62
	:vertical-offset        4
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   Time_label
	:owner                  Audio_tool_controls
	:help                   "Pointer Time Label
"
	:x                      239
	:y                      19
	:width                  47
	:height                 13
	:foreground-color       ""
	:label                  "Pointer:"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   Time_val
	:owner                  Audio_tool_controls
	:help                   "Pointer Time Value
"
	:x                      302
	:y                      19
	:width                  65
	:height                 13
	:foreground-color       ""
	:label                  "00:00:00.0"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   PointerTime
	:x                      239
	:y                      19
	:group-type             :row
	:members                (Time_label Time_val )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     16
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -62
	:vertical-offset        18
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   Times
	:x                      239
	:y                      4
	:group-type             :column
	:members                (CursorTime PointerTime )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :right-edges
	:horizontal-spacing     10
	:vertical-spacing       2
	:anchor-object          nil
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -62
	:vertical-offset        4
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   File_button
	:owner                  Audio_tool_controls
	:help                   "File Button
"
	:x                      7
	:y                      9
	:width                  54
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "File"
	:label-type             :string
	:initial-state          :active
	:menu                   File_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Edit_button
	:owner                  Audio_tool_controls
	:help                   "Edit Button
"
	:x                      71
	:y                      9
	:width                  56
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Edit"
	:label-type             :string
	:initial-state          :active
	:menu                   Edit_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Volume_button
	:owner                  Audio_tool_controls
	:help                   "Props Button
"
	:x                      137
	:y                      9
	:width                  78
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Volume"
	:label-type             :string
	:initial-state          :active
	:menu                   Volume_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   FileControls
	:x                      7
	:y                      9
	:group-type             :row
	:members                (File_button Edit_button Volume_button )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      11
	:vertical-offset        7
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   FileControlsTimes
	:x                      7
	:y                      4
	:group-type             :row
	:members                (FileControls Times )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     24
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :drop-target
	:name                   drop_target
	:owner                  Audio_tool_controls
	:help                   "Drop Target
"
	:x                      387
	:y                      7
	:width                  18
	:height                 16
	:drop-target_width      12
	:default-drop-site      nil
	:draggable              nil
	:droppable              nil
	:label                  ""
	:label-type             :string
	:normal-drop-glyph      ""
	:busy-drop-glyph        ""
	:dnd-cursor             ""
	:dnd-cursor-xhot        0
	:dnd-cursor-yhot        0
	:dnd-accept-cursor      ""
	:dnd-accept-cursor-xhot 0
	:dnd-accept-cursor-yhot 0
	:foreground-color       ""
	:initial-state          :active
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   drop_group
	:x                      387
	:y                      7
	:group-type             :row
	:members                (drop_target )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -14
	:vertical-offset        7
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   TopRow
	:x                      7
	:y                      4
	:group-type             :row
	:members                (FileControlsTimes drop_group )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     20
	:vertical-spacing       10
	:anchor-object          Audio_tool_controls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      7
	:vertical-offset        4
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   Level_control_panel
	:owner                  Bframe
	:help                   "Level meter control panel
"
	:x                      378
	:y                      35
	:width                  52
	:height                 125
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   VuMeter
	:owner                  Level_control_panel
	:help                   ""
	:x                      12
	:y                      6
	:width                  32
	:height                 32
	:foreground-color       ""
	:label                  "icon/meter.icon"
	:label-type             :glyph
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   LevelGroup
	:x                      12
	:y                      6
	:group-type             :column
	:members                (VuMeter )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :canvas-pane
	:name                   Display_canvas
	:owner                  Bframe
	:help                   "AudioTool Display Canvas
"
	:x                      10
	:y                      36
	:width                  370
	:height                 56
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:draggable              nil
	:droppable              nil
	:default-drop-site      nil
	:menu                   Canvas_menu
	:horizontal-scrollbar   nil
	:scrollable-width       370
	:vertical-scrollbar     nil
	:scrollable-height      56
	:repaint-proc           repaint_display
	:event-handler          display_canvas_event
	:events                 (:keyboard :mouse :mouse-enter :mouse-exit :mouse-drag :mouse-move )
	:drawing-model          :xwindows
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe Display_canvas)
		:when                   (Repaint )
		:to                     (Bframe Display_canvas)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (repaint_display)
		)
		(
		:from                   (Bframe Display_canvas)
		:when                   (AnyEvent )
		:to                     (Bframe Display_canvas)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (display_canvas_event)
		))
)
(
	:type                   :control-area
	:name                   Audio_file_controls
	:owner                  Bframe
	:help                   "AudioTool file control panel
"
	:x                      10
	:y                      92
	:width                  368
	:height                 68
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Rev_button
	:owner                  Audio_file_controls
	:help                   "Reverse button
"
	:x                      7
	:y                      4
	:width                  42
	:height                 42
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "icon/rev2.icon"
	:label-type             :glyph
	:initial-state          :active
	:menu                   nil
	:notify-handler         rev_button_notify
	:event-handler          rev_button_event
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe Rev_button)
		:when                   (Notify )
		:to                     (Bframe Rev_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (rev_button_notify)
		)
		(
		:from                   (Bframe Rev_button)
		:when                   (AnyEvent )
		:to                     (Bframe Rev_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (rev_button_event)
		)
	)
)
(
	:type                   :message
	:name                   ReverseLabel
	:owner                  Audio_file_controls
	:help                   ""
	:x                      16
	:y                      53
	:width                  25
	:height                 13
	:foreground-color       ""
	:label                  "Rev"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   Reverse
	:x                      7
	:y                      4
	:group-type             :column
	:members                (Rev_button ReverseLabel )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       7
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Play_button
	:owner                  Audio_file_controls
	:help                   "Play/Stop Button
"
	:x                      54
	:y                      4
	:width                  74
	:height                 74
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "icon/play_wide.icon"
	:label-type             :glyph
	:initial-state          :active
	:menu                   nil
	:notify-handler         play_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe Play_button)
		:when                   (Notify )
		:to                     (Bframe Play_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (play_button_notify)
		)
	)
)
(
	:type                   :message
	:name                   PlayLabel
	:owner                  Audio_file_controls
	:help                   ""
	:x                      77
	:y                      53
	:width                  29
	:height                 13
	:foreground-color       ""
	:label                  "Play"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   Play
	:x                      54
	:y                      4
	:group-type             :column
	:members                (Play_button PlayLabel )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       -25
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Fwd_button
	:owner                  Audio_file_controls
	:help                   "Forward Button
"
	:x                      133
	:y                      4
	:width                  42
	:height                 42
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "icon/ff2.icon"
	:label-type             :glyph
	:initial-state          :active
	:menu                   nil
	:notify-handler         fwd_button_notify
	:event-handler          fwd_button_event
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe Fwd_button)
		:when                   (Notify )
		:to                     (Bframe Fwd_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (fwd_button_notify)
		)
		(
		:from                   (Bframe Fwd_button)
		:when                   (AnyEvent )
		:to                     (Bframe Fwd_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (fwd_button_event)
		)
	)
)
(
	:type                   :message
	:name                   ForwardLabel
	:owner                  Audio_file_controls
	:help                   ""
	:x                      141
	:y                      53
	:width                  26
	:height                 13
	:foreground-color       ""
	:label                  "Fwd"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   Forward
	:x                      133
	:y                      4
	:group-type             :column
	:members                (Fwd_button ForwardLabel )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       7
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   FFRewPlay
	:x                      7
	:y                      4
	:group-type             :row
	:members                (Reverse Play Forward )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     5
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Rec_button
	:owner                  Audio_file_controls
	:help                   "Record/Stop button
"
	:x                      205
	:y                      4
	:width                  42
	:height                 42
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "icon/rec2.icon"
	:label-type             :glyph
	:initial-state          :active
	:menu                   nil
	:notify-handler         Rec_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe Rec_button)
		:when                   (Notify )
		:to                     (Bframe Rec_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (Rec_button_notify)
		)
	)
)
(
	:type                   :message
	:name                   RecLabel
	:owner                  Audio_file_controls
	:help                   ""
	:x                      214
	:y                      53
	:width                  24
	:height                 13
	:foreground-color       ""
	:label                  "Rec"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   Record
	:x                      205
	:y                      4
	:group-type             :column
	:members                (Rec_button RecLabel )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       7
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   TransportControls
	:x                      7
	:y                      4
	:group-type             :row
	:members                (FFRewPlay Record )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     30
	:vertical-spacing       10
	:anchor-object          Audio_file_controls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      7
	:vertical-offset        4
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   done_button
	:owner                  Audio_file_controls
	:help                   "Done Button
"
	:x                      320
	:y                      4
	:width                  42
	:height                 42
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "icon/mail-done.icon"
	:label-type             :glyph
	:initial-state          :invisible
	:menu                   nil
	:notify-handler         done_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Bframe done_button)
		:when                   (Notify )
		:to                     (Bframe done_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (done_button_notify)
		)
	)
)
(
	:type                   :message
	:name                   done_label
	:owner                  Audio_file_controls
	:help                   ""
	:x                      324
	:y                      53
	:width                  35
	:height                 13
	:foreground-color       ""
	:label                  "Done"
	:label-type             :string
	:label-bold             t
	:initial-state          :invisible
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   Include
	:x                      320
	:y                      4
	:group-type             :column
	:members                (done_button done_label )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       7
	:anchor-object          Audio_file_controls
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -6
	:vertical-offset        4
	:user-data              ()
	:actions                ()
)
)
