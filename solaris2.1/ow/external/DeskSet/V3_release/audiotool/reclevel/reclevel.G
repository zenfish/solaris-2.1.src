;GIL-3
(
(
	:type                   :popup-window
	:name                   ReclevelPanel
	:owner                  nil
	:width                  319
	:height                 94
	:background-color       ""
	:foreground-color       ""
	:label                  "AudioTool: Record Volume"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           ReclevelPanel_done_proc
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ReclevelPanel)
		:when                   (Done )
		:to                     (ReclevelPanel)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ReclevelPanel_done_proc)
		)
	)
)
(
	:type                   :control-area
	:name                   RecordControls
	:owner                  ReclevelPanel
	:help                   "The Record Gain Control panel may be used to set the audio record gain level to a value that ensures a reasonable saturation without audio distortion.

More help is available for the individual controls and meters."
	:x                      0
	:y                      0
	:width                  319
	:height                 64
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :slider
	:name                   Record_slider
	:owner                  RecordControls
	:help                   "The Record Gain slider displays the current input gain setting.  It may be adjusted manually by using the mouse.  Alternatively, the Auto-Adapt feature may be used to set the recording gain level automatically."
	:x                      12
	:y                      8
	:width                  296
	:height                 20
	:value-x                125
	:value-y                8
	:slider-width           125
	:ticks                  0
	:foreground-color       ""
	:label                  "Record Volume:"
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
	:notify-handler         ReclevelPanel_recordgain_proc
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ReclevelPanel Record_slider)
		:when                   (Notify )
		:to                     (ReclevelPanel Record_slider)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ReclevelPanel_recordgain_proc)
		)
	)
)
(
	:type                   :button
	:name                   Start_button
	:owner                  RecordControls
	:help                   "Press the Auto-Adapt button to begin automatic adjustment of the audio recording gain level.  Speak clearly into your microphone using your normal speaking voice (try reading this text message, if that helps).

The recording gain adjustment will continue until a reasonable input level has been maintained for 5 seconds.  Be sure to continue speaking until the adaptation is complete.

The Record Gain slider may be adjusted manually at any time during the auto-adapt operation."
	:x                      67
	:y                      38
	:width                  187
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Auto-adjust Record Volume"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ReclevelPanel_start_proc
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ReclevelPanel Start_button)
		:when                   (Notify )
		:to                     (ReclevelPanel Start_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ReclevelPanel_start_proc)
		)
	)
)
(
	:type                   :group
	:name                   button_slider_group
	:x                      12
	:y                      8
	:group-type             :column
	:members                (Record_slider Start_button )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          RecordControls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      12
	:vertical-offset        8
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   lowsig_controls
	:owner                  ReclevelPanel
	:help                   "The Record Gain Control panel may be used to set the audio record gain level to a value that ensures a reasonable saturation without audio distortion.

More help is available for the individual controls and meters."
	:x                      0
	:y                      64
	:width                  87
	:height                 30
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   No_signal
	:owner                  lowsig_controls
	:help                   ""
	:x                      8
	:y                      8
	:width                  65
	:height                 13
	:foreground-color       ""
	:label                  "No Signal"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   Low_signal
	:owner                  lowsig_controls
	:help                   ""
	:x                      8
	:y                      8
	:width                  74
	:height                 13
	:foreground-color       ""
	:label                  "Low Signal"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   SignalLabel
	:x                      8
	:y                      8
	:group-type             :row-column
	:members                (No_signal Low_signal )
	:rows                   2
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     0
	:vertical-spacing       -13
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   meter_controls
	:owner                  ReclevelPanel
	:help                   "The Record Gain Control panel may be used to set the audio record gain level to a value that ensures a reasonable saturation without audio distortion.

More help is available for the individual controls and meters."
	:x                      87
	:y                      64
	:width                  155
	:height                 30
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :gauge
	:name                   Input_meter
	:owner                  meter_controls
	:help                   "The input level meter monitors the overall audio recording level.  It is active during the auto-adapt operation.

If the input signal is low or undetectable, a warning is displayed.  If the input signal contains peaks that are clipping, a Peak indicator will flash."
	:x                      4
	:y                      10
	:width                  141
	:height                 11
	:value-x                4
	:value-y                10
	:slider-width           125
	:ticks                  0
	:foreground-color       ""
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:orientation            :horizontal
	:show-range             nil
	:min-value              0
	:max-value              100
	:min-tick-string        ""
	:max-tick-string        ""
	:initial-value          0
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   meter_group
	:x                      4
	:y                      10
	:group-type             nil
	:members                (Input_meter )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          meter_controls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      4
	:vertical-offset        10
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   peak_controls
	:owner                  ReclevelPanel
	:help                   "The Record Gain Control panel may be used to set the audio record gain level to a value that ensures a reasonable saturation without audio distortion.

More help is available for the individual controls and meters."
	:x                      242
	:y                      64
	:width                  77
	:height                 30
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   Clipping
	:owner                  peak_controls
	:help                   ""
	:x                      24
	:y                      8
	:width                  32
	:height                 13
	:foreground-color       ""
	:label                  "Peak"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
)
