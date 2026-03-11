;GIL-3
(
(
	:type                   :popup-window
	:name                   Popup
	:owner                  nil
	:width                  301
	:height                 257
	:background-color       ""
	:foreground-color       ""
	:label                  "AudioTool: Properties"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   Tool_config_control
	:owner                  Popup
	:help                   "AudioTool properties control panel
"
	:x                      0
	:y                      0
	:width                  301
	:height                 257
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
	:type                   :setting
	:name                   Autoplay_set
	:owner                  Tool_config_control
	:help                   "If this item is set to Yes, audiotool will begin playing a file as soon as it's loaded (from the load/save panel or from a drag 'n drop).
"
	:x                      39
	:y                      8
	:width                  166
	:height                 23
	:value-x                171
	:value-y                8
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Auto Play on Load:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AutoSelect_set
	:owner                  Tool_config_control
	:help                   "If this option is set to Yes, audiotool will begin playing the selected audio data after a selection is made.
"
	:x                      8
	:y                      41
	:width                  197
	:height                 23
	:value-x                171
	:value-y                41
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Auto Play on Selection:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   Confirm_clear_set
	:owner                  Tool_config_control
	:help                   "If this item is set to Yes, you will be prompted before audio data is cleared (via the Edit menu).
"
	:x                      17
	:y                      74
	:width                  188
	:height                 23
	:value-x                171
	:value-y                74
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Confirm before clear:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ToggleGroup
	:x                      8
	:y                      8
	:group-type             :column
	:members                (Autoplay_set AutoSelect_set Confirm_clear_set )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :labels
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
	:type                   :setting
	:name                   SilenceDetect_check
	:owner                  Tool_config_control
	:help                   "Enable/Disable silence detection graphing
"
	:x                      41
	:y                      117
	:width                  164
	:height                 23
	:value-x                171
	:value-y                117
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Silence Detection:"
	:label-type             :string
	:notify-handler         silence_detect_check_notify
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (Popup SilenceDetect_check)
		:when                   (Notify )
		:to                     (Popup SilenceDetect_check)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (silence_detect_check_notify)
		)
	)
)
(
	:type                   :slider
	:name                   SilenceDetect_slider
	:owner                  Tool_config_control
	:help                   "Silence Detection Threshold
"
	:x                      36
	:y                      150
	:width                  248
	:height                 26
	:value-x                171
	:value-y                150
	:slider-width           100
	:ticks                  17
	:foreground-color       ""
	:label                  "Silence Threshold:"
	:label-type             :string
	:layout-type            :horizontal
	:orientation            :horizontal
	:show-endboxes          nil
	:show-range             nil
	:show-value             nil
	:min-value              -8
	:max-value              8
	:min-value-string       ""
	:max-value-string       ""
	:min-tick-string        ""
	:max-tick-string        ""
	:initial-value          0
	:initial-state          :active
	:notify-handler         SilenceDetect_slider_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup SilenceDetect_slider)
		:when                   (Notify )
		:to                     (Popup SilenceDetect_slider)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (SilenceDetect_slider_notify)
		)
	)
)
(
	:type                   :group
	:name                   ThresholdGroup
	:x                      36
	:y                      117
	:group-type             :column
	:members                (SilenceDetect_check SilenceDetect_slider )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :labels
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
	:type                   :text-field
	:name                   tempdir
	:owner                  Tool_config_control
	:help                   "Directory to store temp file for record
"
	:x                      28
	:y                      196
	:width                  263
	:height                 15
	:value-x                171
	:value-y                196
	:value-length           15
	:stored-length          255
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Temp file directory:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          "/tmp"
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   SettingsGroup
	:x                      8
	:y                      8
	:group-type             :column
	:members                (ToggleGroup ThresholdGroup tempdir )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       20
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
	:name                   Apply_button
	:owner                  Tool_config_control
	:help                   "Apply changes and save to $HOME/.audiorc
"
	:x                      87
	:y                      231
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         apply_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup Apply_button)
		:when                   (Notify )
		:to                     (Popup Apply_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (apply_button_notify)
		)
	)
)
(
	:type                   :button
	:name                   Reset_button
	:owner                  Tool_config_control
	:help                   "Reset panel items to their previous settings (i.e. the values that were set at the last \"Apply\").
"
	:x                      160
	:y                      231
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         Reset_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (Popup Reset_button)
		:when                   (Notify )
		:to                     (Popup Reset_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (Reset_button_notify)
		)
	)
)
(
	:type                   :group
	:name                   ApplyGroup
	:x                      87
	:y                      231
	:group-type             :row
	:members                (Apply_button Reset_button )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     20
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
	:type                   :group
	:name                   PropsGroup
	:x                      8
	:y                      8
	:group-type             :column
	:members                (SettingsGroup ApplyGroup )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       20
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
)
