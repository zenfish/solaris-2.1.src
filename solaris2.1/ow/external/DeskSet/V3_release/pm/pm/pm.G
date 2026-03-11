;GIL-2
; @(#)pm.G	3.1 12/7/90
(
(
	:type                   :menu
	:name                   Messages_Menu
	:help                   ""
	:columns                1
	:label                  ""
	:label-type             :string
	:menu-type              :command
	:menu-handler           nil
	:menu-title             "Messages"
	:menu-item-labels       ("Start/Stop Showing Messages" "Log/Don't Log Messages" "Clean Up Messages" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-defaults     (nil nil nil )
	:menu-item-handlers     (UI_ShowHideMessages UI_LogDontLogMessages UI_CleanUpMessages )
	:menu-item-menus        (nil nil nil )
	:menu-item-colors       ("" "" "" )
	:pinnable               nil
	:user-data              ()
)
(
	:type                   :base-window
	:name                   BaseWindow
	:owner                  nil
	:width                  579
	:height                 294
	:background-color       ""
	:foreground-color       ""
	:label                  "Process Manager"
	:label-type             :string
	:mapped                 t
	:show-footer            t
	:resizable              t
	:icon-file              ""
	:icon-mask-file         ""
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   PM_Controls
	:owner                  BaseWindow
	:help                   "To control a process, select it in the
Current Processes list and then press
one of the control buttons:

	Cancel, Suspend, Continue,
	Finish Now, or Restart

Only the buttons that applicable to the
selected process will be active.

Use the Messages menu to control how the
Process Manager displays and logs Process
Status messages.  Use the Properties
button to display and modify Process Manager
properties."
	:x                      0
	:y                      0
	:width                  579
	:height                 28
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          UI_FunctionKey
	:events                 (:keyboard-left )
	:user-data              ()
)
(
	:type                   :button
	:name                   Cancel_Button
	:owner                  PM_Controls
	:help                   "The \"Cancel\" Button

Cancels the selected process."
	:x                      8
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  59
	:height                 19
	:foreground-color       ""
	:label                  "Cancel"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_CancelProcess
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   Suspend_Button
	:owner                  PM_Controls
	:help                   "The \"Suspend\" button:

Asks the selected process to suspend.  Use
the Continue button to continue a suspended
process.

"
	:x                      72
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  70
	:height                 19
	:foreground-color       ""
	:label                  "Suspend"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_SuspendProcess
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   Continue_Button
	:owner                  PM_Controls
	:help                   "The \"Continue\" Button

Continues the selected process.  Use the
Suspend button to suspend a process."
	:x                      148
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  74
	:height                 19
	:foreground-color       ""
	:label                  "Continue"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_ContinueProcess
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   Restart_Button
	:owner                  PM_Controls
	:help                   "The \"Restart\" button:

Asks the selected process to restart.

"
	:x                      228
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  61
	:height                 19
	:foreground-color       ""
	:label                  "Restart"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_RestartProcess
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   FinishNow_Button
	:owner                  PM_Controls
	:help                   "The \"Finish Now\" button:

Asks the selected process to finish immediately,
possibly producing a partial result.  Not all
processes can \"Finish Now\".
"
	:x                      296
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  86
	:height                 19
	:foreground-color       ""
	:label                  "Finish Now"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_FinishNow
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   Messages_Button
	:owner                  PM_Controls
	:help                   "The \"Messages\" menu button:

The Messages menu button contains items which
control the way the Process Manager handles
Process Status messages:

    Start/Stop Showing Messages
	Controls whether messages from the
        selected process will appear
	in the Process Status window.

    Log/Don't Log Messages
	Controls whether messages from the
	selected process will be logged to the
	Process Manager log file.

    Clean Up Messages
	Removes messages from the Process Status
	window that were sent from processes
	that are no longer active.
"
	:x                      388
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  89
	:height                 19
	:foreground-color       ""
	:label                  "Messages"
	:label-type             :string
	:menu                   Messages_Menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   Properties_Button
	:owner                  PM_Controls
	:help                   "The \"Properties\" button:

Displays the Process Manager's property sheet.

Use this property sheet to change:

    o  What the Process Manager should do
       when a new status messages is received.

    o  The name of the file used to log
       process status messages.
"
	:x                      484
	:y                      8
	:constant-width         nil
	:button-type            :normal
	:width                  89
	:height                 19
	:foreground-color       ""
	:label                  "Properties..."
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_Properties
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   CPLabel_Controls
	:owner                  BaseWindow
	:help                   ""
	:x                      0
	:y                      28
	:width                  579
	:height                 160
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          UI_FunctionKey
	:events                 (:keyboard-left )
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   Process_List
	:owner                  CPLabel_Controls
	:help                   "The \"Current Processes\" list:

The list of processes controlled and monitored
by the Process Manager appear here.

Select a process in this list and then
use the process control buttons (Cancel,
Suspend, etc.) to control it."
	:x                      8
	:y                      8
	:width                  550
	:height                 109
	:foreground-color       ""
	:label                  "Current Processes:"
	:label-type             :string
	:layout-type            :vertical
	:rows                   4
	:read-only              t
	:multiple-selections    nil
	:selection-required     nil
	:menu                   nil
	:notify-handler         UI_ProcessList
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   Status_Label
	:owner                  CPLabel_Controls
	:help                   ""
	:x                      12
	:y                      140
	:width                  176
	:height                 13
	:foreground-color       ""
	:label                  "Process Status Messages:"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-pane
	:name                   Messages_TextPane
	:owner                  BaseWindow
	:help                   "The \"Process Status Messages\" text window:

Messages from processes appear in this window.
Use the Messages menu to control which
processes will write messages here."
	:x                      0
	:y                      188
	:width                  579
	:height                 106
	:background-color       ""
	:foreground-color       ""
	:show-border            t
	:read-only              t
	:event-handler          UI_FunctionKey
	:events                 (:keyboard-left )
	:user-data              ()
)
(
	:type                   :popup-window
	:name                   PropsWindow
	:owner                  BaseWindow
	:width                  465
	:height                 182
	:background-color       ""
	:foreground-color       ""
	:label                  "Process Manager Properties"
	:label-type             :string
	:mapped                 nil
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   Props_Controls
	:owner                  PropsWindow
	:help                   "This is the Process Manager property sheet.

Modify Process Manager settings and then press Apply.  Remove the pushpin to dismiss the 
property sheet.

Or, press Cancel to dismiss the property sheet without making any changes.

"
	:x                      0
	:y                      0
	:width                  465
	:height                 182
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
	:name                   PropMessages_Setting
	:owner                  Props_Controls
	:help                   "The \"When messages is posted\" setting:

When the Process Manager posts a new
process status message, one of the following
additional actions can be specified:

    o  Beep

    o  Flash -- the Process Manager icon will
                flash.

    o  Open Window -- the Process Manager icon
		will open.

"
	:x                      16
	:y                      16
	:width                  399
	:height                 23
	:value-x                198
	:value-y                16
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :nonexclusive
	:rows                   1
	:columns                0
	:label                  "When message is posted:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Beep" "Flash" "Open Window" )
	:choice-label-types     (:string :string :string )
	:choice-colors          ("" "" "" )
	:user-data              ()
)
(
	:type                   :text-field
	:name                   DefaultLogFile_Text
	:owner                  Props_Controls
	:help                   "The \"Log file\" text item:

Type in the name of the Process Manager log
file here.  Status messages from processes
which are set to log messages will be saved
in this file.  (See the Messages menu button.)

"
	:x                      16
	:y                      72
	:width                  385
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Log File:"
	:label-type             :string
	:value-x                81
	:value-y                72
	:layout-type            :horizontal
	:value-length           40
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :message
	:name                   Version_Label
	:owner                  Props_Controls
	:help                   ""
	:x                      16
	:y                      116
	:width                  197
	:height                 13
	:foreground-color       ""
	:label                  "Process Manager Version 1.0"
	:label-type             :string
	:label-bold             t
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   PropsApply_Button
	:owner                  Props_Controls
	:help                   "The \"Apply\" button:

Saves the currently displayed properties.  The new properties take effect immediately."
	:x                      120
	:y                      144
	:constant-width         nil
	:button-type            :normal
	:width                  53
	:height                 19
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_ApplyProps
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   PropsDefaults_Button
	:owner                  Props_Controls
	:help                   "The \"Defaults\" button:

Restores the property sheet to its original
state."
	:x                      196
	:y                      144
	:constant-width         nil
	:button-type            :normal
	:width                  69
	:height                 19
	:foreground-color       ""
	:label                  "Defaults"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_DefaultProps
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   PropsCancel_Button
	:owner                  Props_Controls
	:help                   "The \"Cancel\" button:

Dismisses the property sheet without making
any changes.

"
	:x                      288
	:y                      144
	:constant-width         nil
	:button-type            :normal
	:width                  59
	:height                 19
	:foreground-color       ""
	:label                  "Cancel"
	:label-type             :string
	:menu                   nil
	:notify-handler         UI_CancelProps
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
