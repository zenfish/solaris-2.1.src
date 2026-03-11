;GIL-2
(
(
	:type                   :menu
	:name                   bw_file_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Load..." "Save" "Save As.." "Print..." )
	:menu-item-label-types  (:string :string :string :string )
	:menu-item-defaults     (t nil nil nil )
	:menu-item-handlers     (show_file_popup save_menu_proc show_file_popup show_print_popup )
	:menu-item-menus        (nil nil nil nil )
	:menu-item-colors       ("" "" "" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :menu
	:name                   bw_view_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Grid" "Size" )
	:menu-item-label-types  (:string :string )
	:menu-item-defaults     (t nil )
	:menu-item-handlers     (nil nil )
	:menu-item-menus        (bw_grid_menu bw_size_menu )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :menu
	:name                   bw_edit_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Undo" "Redo" "Clear" "Cut" "Copy" "Paste" )
	:menu-item-label-types  (:string :string :string :string :string :string )
	:menu-item-defaults     (t nil nil nil nil nil )
	:menu-item-handlers     (undo redo clear cut copy paste )
	:menu-item-menus        (nil nil nil nil nil nil )
	:menu-item-colors       ("" "" "" "" "" "" )
	:pinnable               t
	:user-data              ()
)
(
	:type                   :menu
	:name                   bw_grid_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Toggle" "Off" )
	:menu-item-label-types  (:string :string )
	:menu-item-defaults     (t nil )
	:menu-item-handlers     (grid_toggle grid_off )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :menu
	:name                   bw_size_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("16 (Cursor)" "32 (File manager icon)" "48" "64 (Tool Icon)" "128" )
	:menu-item-label-types  (:string :string :string :string :string )
	:menu-item-defaults     (nil nil nil t nil )
	:menu-item-handlers     (size_16 size_32 size_48 size_64 size_128 )
	:menu-item-menus        (nil nil nil nil nil )
	:menu-item-colors       ("" "" "" "" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :menu
	:name                   scrolling_list_menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Scrolling List"
	:menu-item-labels       ("Locate Choice" "Edit List" )
	:menu-item-label-types  (:string :string )
	:menu-item-defaults     (t nil )
	:menu-item-handlers     (nil nil )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :menu
	:name                   palette_menu
	:help                   ""
	:columns                3
	:label                  ""
	:label-type             :string
	:menu-type              :exclusive
	:menu-handler           color_selection
	:menu-title             "Palette"
	:menu-item-labels       ("swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" "swatch_black.icon16" )
	:menu-item-label-types  (:glyph :glyph :glyph :glyph :glyph :glyph :glyph :glyph :glyph )
	:menu-item-defaults     (nil nil nil nil nil nil nil nil nil )
	:menu-item-handlers     (select_black select_red select_green select_blue select_orange select_yellow select_violet select_brown select_white )
	:menu-item-menus        (nil nil nil nil nil nil nil nil nil )
	:menu-item-colors       ("black" "red" "green" "blue" "orange" "yellow" "violet" "brown" "white" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :base-window
	:name                   window
	:owner                  nil
	:width                  515
	:height                 679
	:background-color       ""
	:foreground-color       ""
	:label                  "Icon Editor"
	:label-type             :string
	:mapped                 t
	:show-footer            t
	:resizable              nil
	:icon-file              "iconedit.icon"
	:icon-mask-file         "iconedit.mask"
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   main_control
	:owner                  window
	:help                   ""
	:x                      0
	:y                      0
	:width                  515
	:height                 25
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
	:name                   file_bt
	:owner                  main_control
	:help                   ""
	:x                      16
	:y                      3
	:constant-width         nil
	:button-type            :normal
	:width                  54
	:height                 19
	:foreground-color       ""
	:label                  "File"
	:label-type             :string
	:menu                   bw_file_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   view_bt
	:owner                  main_control
	:help                   ""
	:x                      76
	:y                      3
	:constant-width         nil
	:button-type            :normal
	:width                  62
	:height                 19
	:foreground-color       ""
	:label                  "View"
	:label-type             :string
	:menu                   bw_view_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   edit_bt
	:owner                  main_control
	:help                   ""
	:x                      152
	:y                      3
	:constant-width         nil
	:button-type            :normal
	:width                  56
	:height                 19
	:foreground-color       ""
	:label                  "Edit"
	:label-type             :string
	:menu                   bw_edit_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   palette_bt
	:owner                  main_control
	:help                   ""
	:x                      420
	:y                      3
	:constant-width         nil
	:button-type            :normal
	:width                  84
	:height                 19
	:foreground-color       ""
	:label                  "Palette..."
	:label-type             :string
	:menu                   palette_menu
	:notify-handler         nil
	:event-handler          show_palette
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   strip_control
	:owner                  window
	:help                   ""
	:x                      0
	:y                      25
	:width                  375
	:height                 140
	:background-color       ""
	:foreground-color       ""
	:show-border            t
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   brush_setting
	:owner                  strip_control
	:help                   ""
	:x                      16
	:y                      16
	:width                  104
	:height                 52
	:value-x                16
	:value-y                16
	:layout-type            :vertical
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   2
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         brush_sel
	:event-handler          nil
	:events                 ()
	:choices                ("point.icon16" "line.icon16" "box.icon16" "circle.icon16" "ellipse.icon16" "lucida.icon16" "select_box4.icon16" "eraser.icon" )
	:choice-label-types     (:glyph :glyph :glyph :glyph :glyph :glyph :glyph :glyph )
	:choice-colors          ("" "" "" "" "" "" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   fill_setting
	:owner                  strip_control
	:help                   ""
	:x                      152
	:y                      16
	:width                  130
	:height                 52
	:value-x                152
	:value-y                16
	:layout-type            :vertical
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   2
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         fill_sel
	:event-handler          nil
	:events                 ()
	:choices                ("swatch_white.icon16" "swatch_17.icon16" "swatch_20.icon16" "swatch_25.icon16" "swatch_root.icon16" "swatch_50.icon16" "swatch_75.icon16" "swatch_80.icon16" "swatch_83.icon16" "swatch_black.icon16" )
	:choice-label-types     (:glyph :glyph :glyph :glyph :glyph :glyph :glyph :glyph :glyph :glyph )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   color_mono_setting
	:owner                  strip_control
	:help                   ""
	:x                      308
	:y                      16
	:width                  48
	:height                 46
	:value-x                308
	:value-y                16
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   0
	:columns                1
	:label                  ""
	:label-type             :string
	:notify-handler         color_mono_notify_handler
	:event-handler          color_mono_event_handler
	:events                 ()
	:choices                ("Color" "B&W" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:user-data              ()
)
(
	:type                   :button
	:name                   move_left_bt
	:owner                  strip_control
	:help                   ""
	:x                      8
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "left_arrow.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          move_left
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   move_right_bt
	:owner                  strip_control
	:help                   ""
	:x                      52
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "right_arrow.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          move_right
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   move_up_bt
	:owner                  strip_control
	:help                   ""
	:x                      96
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "up_arrow.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          move_up
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   move_down_bt
	:owner                  strip_control
	:help                   ""
	:x                      140
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "down_arrow.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          move_down
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   horzflip_bt
	:owner                  strip_control
	:help                   ""
	:x                      188
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "horzflip_arrow.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          horz_flip
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   vertflip_bt
	:owner                  strip_control
	:help                   ""
	:x                      232
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "vertflip_arrow.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          vert_flip
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   counter_rot_bt
	:owner                  strip_control
	:help                   ""
	:x                      276
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "counter_rot.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          counter_rot
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   clock_rot_bt
	:owner                  strip_control
	:help                   ""
	:x                      320
	:y                      100
	:constant-width         nil
	:button-type            :normal
	:width                  34
	:height                 26
	:foreground-color       ""
	:label                  "clock_rot.icon"
	:label-type             :glyph
	:menu                   nil
	:notify-handler         nil
	:event-handler          clock_rot
	:events                 ()
	:user-data              ()
)
(
	:type                   :canvas-pane
	:name                   preview_canvas
	:owner                  window
	:help                   ""
	:x                      375
	:y                      25
	:width                  140
	:height                 140
	:background-color       ""
	:foreground-color       ""
	:menu                   nil
	:horizontal-scrollbar   nil
	:scrollable-width       140
	:vertical-scrollbar     nil
	:scrollable-height      140
	:repaint-proc           repaint_preview_canvas
	:event-handler          nil
	:events                 ()
	:drawing-model          :xview
	:user-data              ()
)
(
	:type                   :canvas-pane
	:name                   big_bit_canvas
	:owner                  window
	:help                   ""
	:x                      0
	:y                      164
	:width                  515
	:height                 515
	:background-color       ""
	:foreground-color       ""
	:menu                   bw_edit_menu
	:horizontal-scrollbar   nil
	:scrollable-width       515
	:vertical-scrollbar     nil
	:scrollable-height      515
	:repaint-proc           repaint_big_canvas
	:event-handler          big_canvas_event
	:events                 (:mouse :mouse-drag )
	:drawing-model          :xview
	:user-data              ()
)
)
