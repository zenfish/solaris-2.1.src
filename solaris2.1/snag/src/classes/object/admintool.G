;GIL-2
(
(
	:type                   :base-window
	:name                   basewin
	:owner                  nil
	:width                  404
	:height                 210
	:background-color       ""
	:foreground-color       ""
	:label                  "SunOS Administration Services"
	:label-type             :string
	:mapped                 t
	:show-footer            t
	:resizable              nil
	:icon-file              "admintool.icon"
	:icon-mask-file         ""
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   admintool_control
	:owner                  basewin
	:help                   "SunOS Administration Services gives you a single place to perform many administrative functions. Choose a type of administration, then press either the \"Administer\" button to bring up a window for that type, or the \"Tell About\" button to learn more about that type.
"
	:x                      0
	:y                      0
	:width                  404
	:height                 210
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :scrolling-list
	:name                   toollist
	:owner                  admintool_control
	:help                   "This scrolling list shows the administrative types that can be administered. Choose one of these types, then press the \"Administer\" button to open a window for that type, or press the \"Tell About\" button to get specific top-level help about that particular type."
	:x                      56
	:y                      16
	:width                  300
	:height                 127
	:foreground-color       ""
	:label                  "Administrative Types:"
	:label-type             :string
	:layout-type            :vertical
	:rows                   5
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:menu                   nil
	:notify-handler         toollist_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   run_button
	:owner                  admintool_control
	:help                   "This button opens a new window for the administrative type that was selected.

If a window has already been created for that type, you are informed of that fact and should use the window that already exists. The window might have been shrunk to an icon, so you might need to double-click that icon to reopen the window."
	:x                      76
	:y                      172
	:constant-width         nil
	:button-type            :normal
	:width                  85
	:height                 19
	:foreground-color       ""
	:label                  "Administer"
	:label-type             :string
	:menu                   nil
	:notify-handler         usetool_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   getinfo_button
	:owner                  admintool_control
	:help                   "This button displays information about the type that is selected in the scrolling list. This button does not actually open a window for that type.

Press the \"Administer\" button to actually open a window for the selected type."
	:x                      184
	:y                      172
	:constant-width         nil
	:button-type            :normal
	:width                  81
	:height                 19
	:foreground-color       ""
	:label                  "Tell About"
	:label-type             :string
	:menu                   nil
	:notify-handler         getinfo_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   help_button
	:owner                  admintool_control
	:help                   "This button causes a brief display on how to use spot help. Since you got this screen by using spot help, you are now an expert!

All other help is available using spot help. Position the cursor on the panel itself or on individual screen items and push the Help keyboard key to get particular details about the item pointed to."
	:x                      292
	:y                      172
	:constant-width         nil
	:button-type            :normal
	:width                  46
	:height                 19
	:foreground-color       ""
	:label                  "Help"
	:label-type             :string
	:menu                   nil
	:notify-handler         help_button_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
