;GIL-3
; @(#)xmit.G	1.10	91/07/11 SMI
(
(
	:type                   :menu
	:name                   StationMenu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Station List"
	:menu-item-labels       (" " "Edit..." )
	:menu-item-label-types  (:string :string )
	:menu-item-states       (:inactive :active )
	:menu-item-defaults     (nil t )
	:initial-selections     (nil nil )
	:menu-item-handlers     (nil nil )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
	:actions                (
		(
		:from                   (StationMenu "Edit...")
		:when                   (Notify )
		:to                     (StationFrame)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :base-window
	:name                   XmitFrame
	:owner                  nil
	:width                  341
	:height                 116
	:background-color       ""
	:foreground-color       ""
	:label                  "Radio Free Ethernet Transmitter"
	:label-type             :string
	:initial-state          :open
	:show-footer            t
	:resizable              nil
	:icon-file              "xmit_off.icon"
	:icon-mask-file         "xmit_off.mask.icon"
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   XmitControlPanel
	:owner                  XmitFrame
	:help                   "The Radio Free Ethernet transmitter program broadcasts audio data over the network.  For an overview of Radio Free Ethernet, please refer to the radio(6) manual page."
	:x                      0
	:y                      0
	:width                  341
	:height                 116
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
	:owner                  XmitControlPanel
	:help                   "The current state of the Radio Free Ethernet transmitter is displayed in this status field."
	:x                      126
	:y                      8
	:width                  89
	:height                 13
	:foreground-color       ""
	:label                  "Broadcasting"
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
	:name                   PowerButton
	:owner                  XmitControlPanel
	:help                   "The Power button toggles the radio transmitter off and on."
	:x                      260
	:y                      16
	:width                  56
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Power"
	:label-type             :string
	:initial-state          :inactive
	:menu                   nil
	:notify-handler         power_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (XmitFrame PowerButton)
		:when                   (Notify )
		:to                     (XmitFrame PowerButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (power_notify)
		)
	)
)
(
	:type                   :button
	:name                   StationButton
	:owner                  XmitControlPanel
	:help                   "The Station item brings up a menu containing a list of the currently configured broadcast stations.  Selecting a station from this list prepares the transmitter to begin broadcasting, using the station name as an identifying string.  The Edit... menu item brings up a panel that may be used to edit the broadcast station list and parameters."
	:x                      16
	:y                      40
	:width                  79
	:height                 15
	:constant-width         nil
	:button-type            :abbreviated
	:foreground-color       ""
	:label                  "Station:"
	:label-type             :string
	:initial-state          :active
	:menu                   StationMenu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   StationButtonText
	:owner                  XmitControlPanel
	:help                   "The Station item brings up a menu containing a list of the currently configured broadcast stations.  Selecting a station from this list prepares the transmitter to begin broadcasting, using the station name as an identifying string.  The Edit... menu item brings up a panel that may be used to edit the broadcast station list and parameters."
	:x                      100
	:y                      40
	:width                  48
	:height                 15
	:value-x                100
	:value-y                40
	:value-length           6
	:stored-length          6
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          "(none)"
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
	:x                      16
	:y                      40
	:group-type             nil
	:members                (StationButton StationButtonText )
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
	:type                   :slider
	:name                   VolumeControl
	:owner                  XmitControlPanel
	:help                   "The Input Volume slider may be used to manualy adjust the audio input gain level.  It is automatically adjusted when Auto Volume Adjust is enabled."
	:x                      16
	:y                      72
	:width                  262
	:height                 20
	:value-x                120
	:value-y                72
	:slider-width           100
	:ticks                  0
	:foreground-color       ""
	:label                  "Input Volume:"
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
	:initial-state          :inactive
	:notify-handler         volume_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (XmitFrame VolumeControl)
		:when                   (Notify )
		:to                     (XmitFrame VolumeControl)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (volume_notify)
		)
	)
)
(
	:type                   :setting
	:name                   AgcControl
	:owner                  XmitControlPanel
	:help                   "Auto Volume Adjust enables an automatic gain control (AGC) algorithm that monitors the audio input volume and adjusts it when the data is too soft or too loud.  The Input Volume slider will move when the recording gain is adjusted."
	:x                      16
	:y                      89
	:width                  180
	:height                 23
	:value-x                162
	:value-y                89
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Auto Volume Adjust:"
	:label-type             :string
	:notify-handler         agc_notify
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :inactive
	:user-data              ()
	:actions                (
		(
		:from                   (XmitFrame AgcControl)
		:when                   (Notify )
		:to                     (XmitFrame AgcControl)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (agc_notify)
		)
	)
)
(
	:type                   :popup-window
	:name                   StationFrame
	:owner                  XmitFrame
	:width                  297
	:height                 364
	:background-color       ""
	:foreground-color       ""
	:label                  "Radio Free Ethernet:  Stations"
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
	:name                   StationControlPanel
	:owner                  StationFrame
	:help                   "For information on particular broadcast parameters, position the mouse over the item in question and press the Help key."
	:x                      0
	:y                      0
	:width                  297
	:height                 364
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
	:type                   :scrolling-list
	:name                   StationList
	:owner                  StationControlPanel
	:help                   "This is a list of the currently configured broadcast stations.  Selecting an entry in this list will update the panel to display the station parameters.  Selected stations may be changed or deleted."
	:x                      40
	:y                      12
	:width                  200
	:height                 74
	:value-x                40
	:value-y                12
	:rows                   3
	:foreground-color       ""
	:label                  ""
	:title                  ""
	:label-type             :string
	:layout-type            :horizontal
	:read-only              t
	:multiple-selections    nil
	:selection-required     nil
	:initial-state          :active
	:droppable              nil
	:default-drop-site      nil
	:menu                   nil
	:notify-handler         list_notify
	:event-handler          nil
	:events                 ()
	:initial-list-values    ()
	:initial-list-glyphs    ()
	:initial-selections     ()
	:user-data              ()
	:actions                (
		(
		:from                   (StationFrame StationList)
		:when                   (Notify )
		:to                     (StationFrame StationList)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (list_notify)
		)
	)
)
(
	:type                   :text-field
	:name                   StationItem
	:owner                  StationControlPanel
	:help                   "The Station item is used to enter a station name (up to four characters).  The station name may be thought of as the radio station call letters, and is used to identify radio broadcast packets."
	:x                      65
	:y                      101
	:width                  107
	:height                 15
	:value-x                124
	:value-y                101
	:value-length           6
	:stored-length          4
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Station:"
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
	:type                   :text-field
	:name                   SignonItem
	:owner                  StationControlPanel
	:help                   "The Sign-On File item specifies the an audio file that will be broadcast when the transmitter is initially powered on.  Once the Sign-On File has been completely broadcast, the transmitter switches to the Audio Input file or device."
	:x                      26
	:y                      137
	:width                  258
	:height                 15
	:value-x                124
	:value-y                137
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Sign-On File:"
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
	:type                   :text-field
	:name                   InputItem
	:owner                  StationControlPanel
	:help                   "The Audio Input item specifies the source of audio data for normal station broadcasting.  An audio file or device name may be specified."
	:x                      33
	:y                      160
	:width                  251
	:height                 15
	:value-x                124
	:value-y                160
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Audio Input:"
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
	:type                   :text-field
	:name                   SignoffItem
	:owner                  StationControlPanel
	:help                   "The Sign-Off File item specifies the an audio file that will be broadcast when the transmitter is powered off."
	:x                      23
	:y                      183
	:width                  261
	:height                 15
	:value-x                124
	:value-y                183
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Sign-Off File:"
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
	:type                   :setting
	:name                   ShutoffControl
	:owner                  StationControlPanel
	:help                   "Auto-Shutoff determines the action to be taken when an audio broadcast has been silent for a full minute.  When enabled, the station will automatically sign off.  This feature allows the transmitter to shut down at the end of a CD or tape input."
	:x                      23
	:y                      214
	:width                  135
	:height                 23
	:value-x                124
	:value-y                214
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Auto-Shutoff:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   BandControl
	:owner                  StationControlPanel
	:help                   "The Broadcast Band item selects the netwrok broadcast characteristics.  FM and AM bands broadcast to the default multicast address (FM is restricted to the local subnet, AM uses a range setting of 8).  The CB band selects UDP Broadcast packets (transmitted to the local subnet only).  The CB band is normally used only when some machines on the network do not support IP Multicast."
	:x                      8
	:y                      246
	:width                  226
	:height                 23
	:value-x                124
	:value-y                246
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Broadcast Band:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("FM" "AM" "CB" "as indicated" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:choice-defaults        (t nil nil nil )
	:initial-selections     (nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (StationFrame BandControl "as indicated")
		:when                   (Notify )
		:to                     (StationFrame AddressItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (StationFrame BandControl "AM")
		:when                   (Notify )
		:to                     (StationFrame AddressItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (StationFrame BandControl "CB")
		:when                   (Notify )
		:to                     (StationFrame AddressItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (StationFrame BandControl "FM")
		:when                   (Notify )
		:to                     (StationFrame AddressItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (StationFrame BandControl "as indicated")
		:when                   (Notify )
		:to                     (StationFrame HopcountItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (StationFrame BandControl "AM")
		:when                   (Notify )
		:to                     (StationFrame HopcountItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (StationFrame BandControl "CB")
		:when                   (Notify )
		:to                     (StationFrame HopcountItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (StationFrame BandControl "FM")
		:when                   (Notify )
		:to                     (StationFrame HopcountItem)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
	)
)
(
	:type                   :text-field
	:name                   AddressItem
	:owner                  StationControlPanel
	:help                   "The Multicast Addr item may be used to specify a particular broadcast address.  If a hostname is supplied, it must refer to an entry in the hosts table that contains a multicast address (you cannot, for instance, broadcast to a particular machine by name).  This item is enabled only when the Broadcast Band is set to `as indicated'."
	:x                      14
	:y                      274
	:width                  246
	:height                 15
	:value-x                124
	:value-y                274
	:value-length           17
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Multicast Addr:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :inactive
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   HopcountItem
	:owner                  StationControlPanel
	:help                   "The Range item is used to specify the number of network gateways over which a broadcast may be relayed.  This item is enabled only when the Broadcast Band is set to `as indicated'.  The value is ignored if the Multicast Addr field is set to BROADCAST, as UDP Broadcast packets are not relayed over gateways."
	:x                      71
	:y                      294
	:width                  124
	:height                 15
	:value-x                124
	:value-y                294
	:value-length           2
	:stored-length          2
	:rows                   3
	:foreground-color       ""
	:text-type              :numeric
	:label                  "Range:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:max-value              99
	:min-value              0
	:initial-value          0
	:initial-state          :inactive
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   AddButton
	:owner                  StationControlPanel
	:help                   "The Add button adds a station to the station list with the current parameter settings.  If the named station is already in the list, its parameters are updated.  A station name of up to four letters must be supplied in the Station: item.

The Add button also causes the current program parameters to be written out to the initialization file ($HOME/.radiorc)."
	:x                      64
	:y                      334
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         add_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (StationFrame AddButton)
		:when                   (Notify )
		:to                     (StationFrame AddButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (add_notify)
		)
	)
)
(
	:type                   :button
	:name                   ChangeButton
	:owner                  StationControlPanel
	:help                   "The Change button updates the selected station with the current parameter settings.  If no station is selected, the named station is added or updated.  Changes to the parameters for a station that is currently broadcasting will not take effect until the transmitter is turned off.

The Change button also causes the current program parameters to be written out to the initialization file ($HOME/.radiorc)."
	:x                      111
	:y                      334
	:width                  64
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Change"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         change_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (StationFrame ChangeButton)
		:when                   (Notify )
		:to                     (StationFrame ChangeButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (change_notify)
		)
	)
)
(
	:type                   :button
	:name                   DeleteButton
	:owner                  StationControlPanel
	:help                   "The Delete button removes the selected station from the station list.  It also causes the current program parameters to be written out to the initialization file ($HOME/.radiorc)."
	:x                      180
	:y                      334
	:width                  57
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         delete_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (StationFrame DeleteButton)
		:when                   (Notify )
		:to                     (StationFrame DeleteButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (delete_notify)
		)
	)
)
)
