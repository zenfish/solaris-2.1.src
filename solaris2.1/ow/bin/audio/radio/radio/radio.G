;GIL-3
; @(#)radio.G	1.11	91/07/10 SMI
(
(
	:type                   :menu
	:name                   ActiveMenu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Active Stations"
	:menu-item-labels       ()
	:menu-item-label-types  ()
	:menu-item-states       ()
	:menu-item-defaults     ()
	:initial-selections     ()
	:menu-item-handlers     ()
	:menu-item-menus        ()
	:menu-item-colors       ()
	:pinnable               t
	:user-data              ()
	:actions                ()
)
(
	:type                   :base-window
	:name                   RadioFrame
	:owner                  nil
	:width                  409
	:height                 160
	:background-color       ""
	:foreground-color       ""
	:label                  "Radio Free Ethernet Receiver"
	:label-type             :string
	:initial-state          :open
	:show-footer            t
	:resizable              nil
	:icon-file              "radio_off.icon"
	:icon-mask-file         "radio_off.mask.icon"
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   RadioControls
	:owner                  RadioFrame
	:help                   "The Radio Free Ethernet receiver program scans the network for broadcast audio data and tunes in a particular station.  For an overview of Radio Free Ethernet, please refer to the radio(6) manual page."
	:x                      0
	:y                      0
	:width                  409
	:height                 88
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
	:type                   :message
	:name                   StatusMessage
	:owner                  RadioControls
	:help                   "The current state of the Radio Free Ethernet receiver is displayed in this status field."
	:x                      166
	:y                      8
	:width                  89
	:height                 13
	:foreground-color       ""
	:label                  "No Broadcast"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   VolumeButton
	:owner                  RadioControls
	:help                   "The Volume... button starts up an Audio Control Panel that allows the play volume to be set.  (For more information, see the gaintool(6) manual page)."
	:x                      9
	:y                      14
	:width                  73
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Volume..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         volume_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame VolumeButton)
		:when                   (Notify )
		:to                     (RadioFrame VolumeButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (volume_notify)
		)
	)
)
(
	:type                   :button
	:name                   PropsButton
	:owner                  RadioControls
	:help                   "The Props... button brings up a tool property sheet that allows various program parameters to be set."
	:x                      89
	:y                      14
	:width                  61
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Props..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PropsButton)
		:when                   (Notify )
		:to                     (PropsFrame)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :button
	:name                   PowerButton
	:owner                  RadioControls
	:help                   "The Power button toggles the radio receiver off and on."
	:x                      333
	:y                      14
	:width                  56
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Power"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         power_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PowerButton)
		:when                   (Notify )
		:to                     (RadioFrame PowerButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (power_notify)
		)
	)
)
(
	:type                   :button
	:name                   ScanButton
	:owner                  RadioControls
	:help                   "The Scan button clears the current station and starts the receiver scanning for a new station.  If multiple stations are broadcasting, this button may be pressed repeatedly to browse through them."
	:x                      183
	:y                      40
	:width                  46
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Scan"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         scan_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame ScanButton)
		:when                   (Notify )
		:to                     (RadioFrame ScanButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (scan_notify)
		)
	)
)
(
	:type                   :button
	:name                   StationButton
	:owner                  RadioControls
	:help                   "The Station item brings up a menu containing a list of the currently active radio stations.  Selecting a station from this menu will tune in that station.  Station names are enclosed in square brackets if the station is determined to be on-the-air but has not broadcast any data for some time.  This can occur when the transmitter squelches silent audio input."
	:x                      25
	:y                      46
	:width                  79
	:height                 15
	:constant-width         nil
	:button-type            :abbreviated
	:foreground-color       ""
	:label                  "Station:"
	:label-type             :string
	:initial-state          :inactive
	:menu                   ActiveMenu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   StationButtonText
	:owner                  RadioControls
	:help                   "The Station item brings up a menu containing a list of the currently active radio stations.  Selecting a station from this menu will tune in that station.  Station names are enclosed in square brackets if the station is determined to be on-the-air but has not broadcast any data for some time.  This can occur when the transmitter squelches silent audio input."
	:x                      112
	:y                      46
	:width                  48
	:height                 15
	:value-x                112
	:value-y                46
	:value-length           6
	:stored-length          6
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          ""
	:initial-state          :active
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   StationGroup
	:x                      25
	:y                      46
	:group-type             nil
	:members                (StationButton StationButtonText )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :west
	:reference-point        :west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   DJText
	:owner                  RadioControls
	:help                   "The DJ field displays the name of the disc jockey for the radio station currently being received.  If the field is blank, it is because a station identification packet has not yet been processed for the current station."
	:x                      25
	:y                      68
	:width                  267
	:height                 15
	:value-x                52
	:value-y                68
	:value-length           30
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "DJ:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          ""
	:initial-state          :invisible
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   PresetControls
	:owner                  RadioFrame
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      0
	:y                      88
	:width                  409
	:height                 72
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
	:type                   :button
	:name                   PresetButton1
	:owner                  PresetControls
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      8
	:y                      10
	:width                  44
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  " "
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         preset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PresetButton1)
		:when                   (Notify )
		:to                     (RadioFrame PresetButton1)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (preset_notify)
		)
	)
)
(
	:type                   :button
	:name                   PresetButton2
	:owner                  PresetControls
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      75
	:y                      10
	:width                  44
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  " "
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         preset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PresetButton2)
		:when                   (Notify )
		:to                     (RadioFrame PresetButton2)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (preset_notify)
		)
	)
)
(
	:type                   :button
	:name                   PresetButton3
	:owner                  PresetControls
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      142
	:y                      10
	:width                  44
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  " "
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         preset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PresetButton3)
		:when                   (Notify )
		:to                     (RadioFrame PresetButton3)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (preset_notify)
		)
	)
)
(
	:type                   :button
	:name                   PresetButton4
	:owner                  PresetControls
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      209
	:y                      10
	:width                  44
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  " "
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         preset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PresetButton4)
		:when                   (Notify )
		:to                     (RadioFrame PresetButton4)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (preset_notify)
		)
	)
)
(
	:type                   :button
	:name                   PresetButton5
	:owner                  PresetControls
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      276
	:y                      10
	:width                  44
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  " "
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         preset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PresetButton5)
		:when                   (Notify )
		:to                     (RadioFrame PresetButton5)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (preset_notify)
		)
	)
)
(
	:type                   :button
	:name                   PresetButton6
	:owner                  PresetControls
	:help                   "There are six radio preset buttons that may be programmed (using the Set and Clear buttons) to identify particular radio station names.  When a preset button is pressed, the program attempts to tune in the named station."
	:x                      343
	:y                      10
	:width                  44
	:height                 19
	:constant-width         t
	:button-type            :normal
	:foreground-color       ""
	:label                  " "
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         preset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame PresetButton6)
		:when                   (Notify )
		:to                     (RadioFrame PresetButton6)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (preset_notify)
		)
	)
)
(
	:type                   :group
	:name                   PresetButtonGroup
	:x                      8
	:y                      10
	:group-type             nil
	:members                (PresetButton1 PresetButton2 PresetButton3 PresetButton4 PresetButton5 PresetButton6 )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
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
	:type                   :button
	:name                   SetPresetButton
	:owner                  PresetControls
	:help                   "The Set button sets the preset whose name is entered in the Preset Station field.  If the Preset Station is blank, it sets the preset whose name matches the radio station that is currently playing, if any.  It also causes the current program parameters and presets to be written out to the initialization file ($HOME/.radiorc)."
	:x                      176
	:y                      42
	:width                  37
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Set"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         set_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame SetPresetButton)
		:when                   (Notify )
		:to                     (RadioFrame SetPresetButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (set_notify)
		)
	)
)
(
	:type                   :button
	:name                   ClearPresetButton
	:owner                  PresetControls
	:help                   "The Clear button clears the preset whose name is entered in the Preset Station field.  If the Preset Station is blank, it clears the preset whose name matches the radio station that is currently playing, if any.  It also causes the current program parameters and presets to be written out to the initialization file ($HOME/.radiorc)."
	:x                      220
	:y                      42
	:width                  50
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Clear"
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         clear_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (RadioFrame ClearPresetButton)
		:when                   (Notify )
		:to                     (RadioFrame ClearPresetButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (clear_notify)
		)
	)
)
(
	:type                   :text-field
	:name                   PresetItem
	:owner                  PresetControls
	:help                   "The Preset Station field is used to type in a four-character station name that may be used to Set or Clear one of the six station preset buttons."
	:x                      12
	:y                      44
	:width                  154
	:height                 15
	:value-x                118
	:value-y                44
	:value-length           6
	:stored-length          4
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Preset Station:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   PropsFrame
	:owner                  RadioFrame
	:width                  401
	:height                 148
	:background-color       ""
	:foreground-color       ""
	:label                  "Radio Free Ethernet:  Properties"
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
	:name                   PropsControls
	:owner                  PropsFrame
	:help                   "For information on particular tool properties, position the mouse over the property in question and press the Help key."
	:x                      0
	:y                      0
	:width                  401
	:height                 148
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
	:type                   :setting
	:name                   AutoScanItem
	:owner                  PropsControls
	:help                   "When the Auto Scan feature is enabled, the radio tuner will scan for a new radio station when the current station goes off the air or is quiet for the specified amount of time."
	:x                      86
	:y                      16
	:width                  116
	:height                 23
	:value-x                164
	:value-y                16
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Auto Scan:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                (" " )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (PropsFrame AutoScanItem " ")
		:when                   (Notify )
		:to                     (PropsFrame AutoScanItem " ")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (autoscan_notify)
		)
	)
)
(
	:type                   :text-field
	:name                   ScanDelayItem
	:owner                  PropsControls
	:help                   "When the Auto Scan feature is enabled, the radio tuner will scan for a new radio station when the current station goes off the air or is quiet for the specified amount of time."
	:x                      206
	:y                      20
	:width                  115
	:height                 15
	:value-x                250
	:value-y                20
	:value-length           3
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :numeric
	:label                  "after:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:max-value              600
	:min-value              0
	:initial-value          60
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   SecondsMessage
	:owner                  PropsControls
	:help                   "When the Auto Scan feature is enabled, the radio tuner will scan for a new radio station when the current station goes off the air or is quiet for the specified amount of time."
	:x                      326
	:y                      21
	:width                  56
	:height                 13
	:foreground-color       ""
	:label                  "seconds"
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
	:name                   ScanDelayGroup
	:x                      206
	:y                      20
	:group-type             nil
	:members                (ScanDelayItem SecondsMessage )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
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
	:type                   :group
	:name                   AutoScanGroup
	:x                      86
	:y                      16
	:group-type             nil
	:members                (AutoScanItem ScanDelayGroup )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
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
	:name                   AutoReleaseItem
	:owner                  PropsControls
	:help                   "When the Auto Device Release feature is enabled, the radio tuner will relinquish the audio output device whenever another process tries to use it.  This allows other applications, such as AudioTool, the opportunity to interrupt the playing of a radio station in order to play what is presumed to be more important audio data."
	:x                      14
	:y                      49
	:width                  188
	:height                 23
	:value-x                164
	:value-y                49
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Auto Device Release:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                (" " )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   OutputItem
	:owner                  PropsControls
	:help                   "The Audio Output field is used to specify the audio device on which the current radio station transmission is played."
	:x                      62
	:y                      82
	:width                  278
	:height                 15
	:value-x                164
	:value-y                82
	:value-length           22
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Audio Output:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   ApplyButton
	:owner                  PropsControls
	:help                   "The Apply button causes the current property sheet settings to take effect for the program.  It also  causes the current program parameters and presets to be written out to the initialization file ($HOME/.radiorc)."
	:x                      142
	:y                      120
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         apply_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (PropsFrame ApplyButton)
		:when                   (Notify )
		:to                     (PropsFrame ApplyButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (apply_notify)
		)
	)
)
(
	:type                   :button
	:name                   ResetButton
	:owner                  PropsControls
	:help                   "The Reset button resets the property sheet settings to the current program configuration."
	:x                      207
	:y                      120
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         reset_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (PropsFrame ResetButton)
		:when                   (Notify )
		:to                     (PropsFrame ResetButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (reset_notify)
		)
	)
)
)
