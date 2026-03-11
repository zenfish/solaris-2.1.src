;GIL-2
(
(
	:type                   :base-window
	:name                   base_window
	:owner                  nil
	:width                  470
	:height                 438
	:background-color       ""
	:foreground-color       ""
	:label                  "ToolTalk Message Monitor"
	:label-type             :string
	:mapped                 t
	:show-footer            t
	:resizable              t
	:icon-file              "ttmon.icon"
	:icon-mask-file         "ttmon_mask.icon"
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   panel
	:owner                  base_window
	:help                   ""
	:x                      0
	:y                      0
	:width                  470
	:height                 44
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
	:name                   start_stop
	:owner                  panel
	:help                   ""
	:x                      24
	:y                      12
	:constant-width         nil
	:button-type            :normal
	:width                  47
	:height                 19
	:foreground-color       ""
	:label                  "Start"
	:label-type             :string
	:menu                   nil
	:notify-handler         start_stop_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   props_button
	:owner                  panel
	:help                   ""
	:x                      128
	:y                      12
	:constant-width         nil
	:button-type            :normal
	:width                  72
	:height                 19
	:foreground-color       ""
	:label                  "Pattern..."
	:label-type             :string
	:menu                   nil
	:notify-handler         props_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   message_button
	:owner                  panel
	:help                   ""
	:x                      224
	:y                      12
	:constant-width         nil
	:button-type            :normal
	:width                  78
	:height                 19
	:foreground-color       ""
	:label                  "Message..."
	:label-type             :string
	:menu                   nil
	:notify-handler         message_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   display_button
	:owner                  panel
	:help                   ""
	:x                      328
	:y                      12
	:constant-width         nil
	:button-type            :normal
	:width                  72
	:height                 19
	:foreground-color       ""
	:label                  "Display..."
	:label-type             :string
	:menu                   nil
	:notify-handler         display_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-pane
	:name                   textsw
	:owner                  base_window
	:help                   ""
	:x                      0
	:y                      43
	:width                  470
	:height                 395
	:background-color       ""
	:foreground-color       ""
	:show-border            t
	:read-only              nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   pattern_props
	:owner                  base_window
	:width                  466
	:height                 456
	:background-color       ""
	:foreground-color       ""
	:label                  "Pattern Attributes"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   pattern_props_panel
	:owner                  pattern_props
	:help                   ""
	:x                      0
	:y                      0
	:width                  466
	:height                 456
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   scope_choice
	:owner                  pattern_props_panel
	:help                   ""
	:x                      104
	:y                      8
	:width                  296
	:height                 23
	:value-x                155
	:value-y                8
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Scope:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("File" "Session" "Both" "File In Session" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   address_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      32
	:width                  34
	:height                 23
	:value-x                8
	:value-y                32
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   address_choice
	:owner                  pattern_props_panel
	:help                   ""
	:x                      87
	:y                      37
	:width                  316
	:height                 23
	:value-x                153
	:value-y                37
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Address:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Handler" "Object" "Otype" "Procedure" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   class_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      64
	:width                  34
	:height                 23
	:value-x                8
	:value-y                64
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   class_choice
	:owner                  pattern_props_panel
	:help                   ""
	:x                      104
	:y                      68
	:width                  167
	:height                 23
	:value-x                153
	:value-y                68
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Class:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Notice" "Request" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   disposition_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      96
	:width                  34
	:height                 23
	:value-x                8
	:value-y                96
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   disposition_choice
	:owner                  pattern_props_panel
	:help                   ""
	:x                      62
	:y                      100
	:width                  285
	:height                 23
	:value-x                153
	:value-y                100
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Disposition:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Queue" "Start" "Queue+Start" )
	:choice-label-types     (:string :string :string )
	:choice-colors          ("" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   file_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      128
	:width                  34
	:height                 23
	:value-x                8
	:value-y                128
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   file_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      117
	:y                      136
	:width                  316
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "File:"
	:label-type             :string
	:value-x                153
	:value-y                136
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   object_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      160
	:width                  34
	:height                 23
	:value-x                8
	:value-y                160
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   object_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      97
	:y                      168
	:width                  336
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Object:"
	:label-type             :string
	:value-x                153
	:value-y                168
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   operation_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      192
	:width                  34
	:height                 23
	:value-x                8
	:value-y                192
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   operation_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      73
	:y                      200
	:width                  360
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Operation:"
	:label-type             :string
	:value-x                153
	:value-y                200
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   otype_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      224
	:width                  34
	:height                 23
	:value-x                8
	:value-y                224
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   otype_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      101
	:y                      232
	:width                  332
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Otype:"
	:label-type             :string
	:value-x                153
	:value-y                232
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   sender_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      264
	:width                  34
	:height                 23
	:value-x                8
	:value-y                264
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   sender_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      95
	:y                      264
	:width                  338
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Sender:"
	:label-type             :string
	:value-x                153
	:value-y                264
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   sender_ptype_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      296
	:width                  34
	:height                 23
	:value-x                8
	:value-y                296
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   sender_ptype_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      53
	:y                      296
	:width                  380
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Sender Ptype:"
	:label-type             :string
	:value-x                153
	:value-y                296
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   session_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      328
	:width                  34
	:height                 23
	:value-x                8
	:value-y                328
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   session_field
	:owner                  pattern_props_panel
	:help                   ""
	:x                      88
	:y                      328
	:width                  345
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Session:"
	:label-type             :string
	:value-x                153
	:value-y                328
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   state_box
	:owner                  pattern_props_panel
	:help                   ""
	:x                      8
	:y                      360
	:width                  34
	:height                 23
	:value-x                8
	:value-y                360
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   state_choice
	:owner                  pattern_props_panel
	:help                   ""
	:x                      108
	:y                      360
	:width                  317
	:height                 46
	:value-x                153
	:value-y                360
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   2
	:columns                0
	:label                  "State:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Created" "Failed" "Handled" "Rejected" "Sent" "Started" "Queued" )
	:choice-label-types     (:string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" )
	:user-data              ()
)
(
	:type                   :button
	:name                   pattern_apply
	:owner                  pattern_props_panel
	:help                   ""
	:x                      204
	:y                      421
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         pattern_apply_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   display_props
	:owner                  base_window
	:width                  274
	:height                 267
	:background-color       ""
	:foreground-color       ""
	:label                  "Display Settings"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   display_props_panel
	:owner                  display_props
	:help                   ""
	:x                      0
	:y                      0
	:width                  274
	:height                 267
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_address_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      25
	:width                  82
	:height                 23
	:value-x                8
	:value-y                25
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Address" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_otype_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      25
	:width                  71
	:height                 23
	:value-x                152
	:value-y                25
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Otype" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_class_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      50
	:width                  66
	:height                 23
	:value-x                8
	:value-y                50
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Class" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_scope_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      50
	:width                  69
	:height                 23
	:value-x                152
	:value-y                50
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Scope" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_disposition_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      75
	:width                  102
	:height                 23
	:value-x                8
	:value-y                75
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Disposition" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_sender_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      75
	:width                  76
	:height                 23
	:value-x                152
	:value-y                75
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Sender" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_file_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      100
	:width                  56
	:height                 23
	:value-x                8
	:value-y                100
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("File" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_sender_ptype_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      100
	:width                  115
	:height                 23
	:value-x                152
	:value-y                100
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Sender Ptype" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_gid_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      125
	:width                  55
	:height                 23
	:value-x                8
	:value-y                125
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Gid" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_session_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      125
	:width                  79
	:height                 23
	:value-x                152
	:value-y                125
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Session" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_handler_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      150
	:width                  82
	:height                 23
	:value-x                8
	:value-y                150
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Handler" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_state_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      150
	:width                  65
	:height                 23
	:value-x                152
	:value-y                150
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("State" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_handler_ptype_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      175
	:width                  121
	:height                 23
	:value-x                8
	:value-y                175
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Handler Ptype" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_status_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      175
	:width                  72
	:height                 23
	:value-x                152
	:value-y                175
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Status" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_object_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      200
	:width                  74
	:height                 23
	:value-x                8
	:value-y                200
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Object" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_status_string_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      200
	:width                  112
	:height                 23
	:value-x                152
	:value-y                200
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Status String" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_operation_box
	:owner                  display_props_panel
	:help                   ""
	:x                      8
	:y                      225
	:width                  95
	:height                 23
	:value-x                8
	:value-y                225
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Operation" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   display_uid_box
	:owner                  display_props_panel
	:help                   ""
	:x                      152
	:y                      225
	:width                  55
	:height                 23
	:value-x                152
	:value-y                225
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Uid" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   message_props
	:owner                  base_window
	:width                  431
	:height                 405
	:background-color       ""
	:foreground-color       ""
	:label                  "Message Attributes"
	:label-type             :string
	:mapped                 nil
	:show-footer            nil
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   message_props_panel
	:owner                  message_props
	:help                   ""
	:x                      0
	:y                      0
	:width                  431
	:height                 405
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_address_choice
	:owner                  message_props_panel
	:help                   ""
	:x                      73
	:y                      16
	:width                  316
	:height                 23
	:value-x                139
	:value-y                16
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Address:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Handler" "Object" "Otype" "Procedure" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_class_choice
	:owner                  message_props_panel
	:help                   ""
	:x                      90
	:y                      48
	:width                  167
	:height                 23
	:value-x                139
	:value-y                48
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Class:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Notice" "Request" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_scope_choice
	:owner                  message_props_panel
	:help                   ""
	:x                      88
	:y                      80
	:width                  296
	:height                 23
	:value-x                139
	:value-y                80
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Scope:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("File" "Session" "Both" "File In Session" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_disposition_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      112
	:width                  34
	:height                 23
	:value-x                8
	:value-y                112
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_disposition_choice
	:owner                  message_props_panel
	:help                   ""
	:x                      48
	:y                      112
	:width                  285
	:height                 23
	:value-x                139
	:value-y                112
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:rows                   1
	:columns                0
	:label                  "Disposition:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Queue" "Start" "Queue+Start" )
	:choice-label-types     (:string :string :string )
	:choice-colors          ("" "" "" )
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_file_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      144
	:width                  34
	:height                 23
	:value-x                8
	:value-y                144
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_file_field
	:owner                  message_props_panel
	:help                   ""
	:x                      103
	:y                      146
	:width                  316
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "File:"
	:label-type             :string
	:value-x                139
	:value-y                146
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_handler_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      174
	:width                  34
	:height                 23
	:value-x                8
	:value-y                174
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_handler_field
	:owner                  message_props_panel
	:help                   ""
	:x                      74
	:y                      176
	:width                  345
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Handler:"
	:label-type             :string
	:value-x                139
	:value-y                176
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_handler_ptype_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      204
	:width                  34
	:height                 23
	:value-x                8
	:value-y                204
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_handler_ptype_field
	:owner                  message_props_panel
	:help                   ""
	:x                      32
	:y                      206
	:width                  387
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Handler Ptype:"
	:label-type             :string
	:value-x                139
	:value-y                206
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_object_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      234
	:width                  34
	:height                 23
	:value-x                8
	:value-y                234
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_object_field
	:owner                  message_props_panel
	:help                   ""
	:x                      83
	:y                      236
	:width                  336
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Object:"
	:label-type             :string
	:value-x                139
	:value-y                236
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_operation_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      264
	:width                  34
	:height                 23
	:value-x                8
	:value-y                264
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_operation_field
	:owner                  message_props_panel
	:help                   ""
	:x                      59
	:y                      266
	:width                  360
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Operation:"
	:label-type             :string
	:value-x                139
	:value-y                266
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_otype_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      294
	:width                  34
	:height                 23
	:value-x                8
	:value-y                294
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_otype_field
	:owner                  message_props_panel
	:help                   ""
	:x                      87
	:y                      294
	:width                  332
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Otype:"
	:label-type             :string
	:value-x                139
	:value-y                294
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :setting
	:name                   message_session_box
	:owner                  message_props_panel
	:help                   ""
	:x                      8
	:y                      320
	:width                  34
	:height                 23
	:value-x                8
	:value-y                320
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:rows                   1
	:columns                0
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   message_session_field
	:owner                  message_props_panel
	:help                   ""
	:x                      74
	:y                      320
	:width                  345
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Session:"
	:label-type             :string
	:value-x                139
	:value-y                320
	:layout-type            :horizontal
	:value-length           35
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   message_send_button
	:owner                  message_props_panel
	:help                   ""
	:x                      188
	:y                      364
	:constant-width         nil
	:button-type            :normal
	:width                  48
	:height                 19
	:foreground-color       ""
	:label                  "Send"
	:label-type             :string
	:menu                   nil
	:notify-handler         message_send_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
