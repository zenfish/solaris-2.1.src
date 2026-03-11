;GIL-3
; @(#)playctl.G 1.11 91/07/17 SMI 
(
(
	:type                   :popup-window
	:name                   PlayctlPanel
	:owner                  nil
	:width                  298
	:height                 92
	:background-color       ""
	:foreground-color       ""
	:label                  "AudioTool: Play Volume"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            nil
	:resizable              nil
	:pinned                 t
	:done-handler           PlayctlPanel_done_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (PlayctlPanel)
		:when                   (Done )
		:to                     (PlayctlPanel)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (PlayctlPanel_done_proc)
		)
	)
)
(
	:type                   :control-area
	:name                   PlayControls
	:owner                  PlayctlPanel
	:help                   "Play Volume Control Panel
"
	:x                      0
	:y                      0
	:width                  298
	:height                 92
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            t
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :slider
	:name                   Play_slider
	:owner                  PlayControls
	:help                   "Volume Control Slider.
"
	:x                      39
	:y                      10
	:width                  254
	:height                 20
	:value-x                130
	:value-y                10
	:slider-width           100
	:ticks                  0
	:foreground-color       ""
	:label                  "Play Volume:"
	:label-type             :string
	:layout-type            :horizontal
	:orientation            :horizontal
	:show-endboxes          nil
	:show-range             nil
	:show-value             t
	:min-value              0
	:max-value              100
	:min-value-string       ""
	:max-value-string       ""
	:min-tick-string        ""
	:max-tick-string        ""
	:initial-value          0
	:initial-state          :active
	:notify-handler         PlayctlPanel_playvolume_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (PlayctlPanel Play_slider)
		:when                   (Notify )
		:to                     (PlayctlPanel Play_slider)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (PlayctlPanel_playvolume_proc)
		)
	)
)
(
	:type                   :slider
	:name                   Monitor_slider
	:owner                  PlayControls
	:help                   "Record monitor volume slider.
"
	:x                      15
	:y                      30
	:width                  278
	:height                 20
	:value-x                130
	:value-y                30
	:slider-width           100
	:ticks                  0
	:foreground-color       ""
	:label                  "Monitor Volume:"
	:label-type             :string
	:layout-type            :horizontal
	:orientation            :horizontal
	:show-endboxes          nil
	:show-range             nil
	:show-value             t
	:min-value              0
	:max-value              100
	:min-value-string       ""
	:max-value-string       ""
	:min-tick-string        ""
	:max-tick-string        ""
	:initial-value          0
	:initial-state          :active
	:notify-handler         PlayctlPanel_monitorvolume_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (PlayctlPanel Monitor_slider)
		:when                   (Notify )
		:to                     (PlayctlPanel Monitor_slider)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (PlayctlPanel_monitorvolume_proc)
		)
	)
)
(
	:type                   :group
	:name                   VolumeSliders
	:x                      15
	:y                      10
	:group-type             :column
	:members                (Play_slider Monitor_slider )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       0
	:anchor-object          PlayControls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      15
	:vertical-offset        10
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   Output_switch
	:owner                  PlayControls
	:help                   "Select internal Speaker or jack output.
"
	:x                      15
	:y                      58
	:width                  83
	:height                 23
	:value-x                15
	:value-y                58
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         PlayctlPanel_output_proc
	:event-handler          nil
	:events                 ()
	:choices                ("Spkr" "Jack" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:initial-selections     (nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (PlayctlPanel Output_switch)
		:when                   (Notify )
		:to                     (PlayctlPanel Output_switch)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (PlayctlPanel_output_proc)
		)
	)
)
(
	:type                   :button
	:name                   Pause_button
	:owner                  PlayControls
	:help                   "Pause audio device.
"
	:x                      168
	:y                      58
	:width                  96
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  "Resume Play"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         PlayctlPanel_pause_proc
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (PlayctlPanel Pause_button)
		:when                   (Notify )
		:to                     (PlayctlPanel Pause_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (PlayctlPanel_pause_proc)
		)
	)
)
(
	:type                   :group
	:name                   AudioSwitches
	:x                      15
	:y                      58
	:group-type             :row
	:members                (Output_switch Pause_button )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     70
	:vertical-spacing       10
	:anchor-object          VolumeSliders
	:anchor-point           :south-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        8
	:user-data              ()
	:actions                ()
)
)
