;GIL-3
(
(
	:type                   :menu
	:name                   BasewinEdit_menu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Add User..." "Modify/View User..." "Copy User..." "Delete User" "" "Refresh List" )
	:menu-item-label-types  (:string :string :string :string :string :string )
	:menu-item-states       (:active :active :active :active :inactive :active )
	:menu-item-defaults     (nil nil nil nil nil nil )
	:initial-selections     (nil nil nil nil nil nil )
	:menu-item-handlers     (nil ModifyUser_notify CopyUser_notify nil nil RefreshList_notify )
	:menu-item-menus        (nil nil nil nil nil nil )
	:menu-item-colors       ("" "" "" "" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (BasewinEdit_menu "Modify/View User...")
		:when                   (Notify )
		:to                     (BasewinEdit_menu "Modify/View User...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModifyUser_notify)
		)
		(
		:from                   (BasewinEdit_menu "Copy User...")
		:when                   (Notify )
		:to                     (BasewinEdit_menu "Copy User...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (CopyUser_notify)
		)
		(
		:from                   (BasewinEdit_menu "Refresh List")
		:when                   (Notify )
		:to                     (BasewinEdit_menu "Refresh List")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (RefreshList_notify)
		)
		(
		:from                   (BasewinEdit_menu "Modify/View User...")
		:when                   (Notify )
		:to                     (ModifyUser_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (BasewinEdit_menu "Add User...")
		:when                   (Notify )
		:to                     (AddUser_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (BasewinEdit_menu "Copy User...")
		:when                   (Notify )
		:to                     (AddUser_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (BasewinEdit_menu "Delete User")
		:when                   (Notify )
		:to                     (DeleteUser_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :base-window
	:name                   basewin
	:owner                  nil
	:width                  418
	:height                 325
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager"
	:label-type             :string
	:initial-state          :open
	:show-footer            t
	:resizable              t
	:icon-file              "usermgr.mono.icon"
	:icon-label             "Users"
	:icon-mask-file         "usermgr.mask.icon"
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (basewin)
		:when                   (Resize )
		:to                     (basewin)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (BasewinResize_notify)
		)
	)
)
(
	:type                   :control-area
	:name                   BasewinControls
	:owner                  basewin
	:help                   "User Account Manager

User Account Manager allow you to manage user
accounts in your network. You can create new
accounts, and you can change the attributes of
existing accounts.  For more information, see
'man' page admintool(1M) and \"Sun OS5.1 Setting
Up User Accounts, Printers, and Mail\"
"
	:x                      0
	:y                      0
	:width                  418
	:height                 325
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
	:name                   PersonIcon_msg
	:owner                  BasewinControls
	:help                   "This is the User Account Manager icon, which
identifies the base window for the User Account
Manager application.
"
	:x                      375
	:y                      8
	:width                  32
	:height                 32
	:foreground-color       ""
	:label                  "person.icon"
	:label-type             :glyph
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   BasewinIcon_group
	:x                      375
	:y                      8
	:group-type             nil
	:members                (PersonIcon_msg )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          BasewinControls
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -11
	:vertical-offset        8
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   BasewinEdit_button
	:owner                  BasewinControls
	:help                   "              Edit Button

Add User...
    Brings up the Add window.

Modify User...
    Brings up the Modify window for the selected
    user. This option lets you view the
    information about an existing user account.

Copy User...
    Brings up Add window, with defaults filled in
    from the selected user account.

Delete User
    Asks you for confirmation, then deletes the
    selected user account.

Refresh List
    Refreshes the list of all user accounts for
    the selected naming service and domain or
    host. The scrolling list always shows all of
    your additions, changes, and deletions.
    However, if another administrator is making
    changes to user accounts at the same time as
    you are, those changes are not visible to you
    until you refresh the list.
"
	:x                      13
	:y                      13
	:width                  56
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Edit"
	:label-type             :string
	:initial-state          :active
	:menu                   BasewinEdit_menu
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   BasewinFind_button
	:owner                  BasewinControls
	:help                   "Find...

Brings up a pop-up window into which you can
enter search criteria to position the scrolling
list to the first entry matching your criteria.
"
	:x                      82
	:y                      13
	:width                  54
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Find..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (basewin BasewinFind_button)
		:when                   (Notify )
		:to                     (FindUser_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :group
	:name                   BasewinFindEdit_group
	:x                      13
	:y                      13
	:group-type             :row
	:members                (BasewinEdit_button BasewinFind_button )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     13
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
	:name                   BasewinNamingService_button
	:owner                  BasewinControls
	:help                   "Naming Service...

Brings back the original pop-up window so that
you can select a different naming service or
domain or host. You can also use this option to
show a subset of all user accounts.
"
	:x                      162
	:y                      13
	:width                  121
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Naming Service..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (basewin BasewinNamingService_button)
		:when                   (Notify )
		:to                     (NameService_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :button
	:name                   BasewinHelp_button
	:owner                  BasewinControls
	:help                   "Help...

Brings up a help handbook on the User Account
Manager.
"
	:x                      296
	:y                      13
	:width                  55
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Help..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         BasewinHelp_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (basewin BasewinHelp_button)
		:when                   (Notify )
		:to                     (basewin BasewinHelp_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (BasewinHelp_notify)
		)
	)
)
(
	:type                   :group
	:name                   BasewinNSHelp_group
	:x                      162
	:y                      13
	:group-type             :row
	:members                (BasewinNamingService_button BasewinHelp_button )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     13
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
	:name                   BasewinButtons_group
	:x                      13
	:y                      13
	:group-type             :row
	:members                (BasewinFindEdit_group BasewinNSHelp_group )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     26
	:vertical-spacing       10
	:anchor-object          BasewinControls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :scrolling-list
	:name                   UserList_list
	:owner                  BasewinControls
	:help                   "User Account List

This list shows some or all user accounts that
are contained in the naming service and domain or
host that you specified. To change the accounts
that are displayed, press the Naming Service...
button and make a different selection in the
pop-up window.
"
	:x                      13
	:y                      45
	:width                  370
	:height                 253
	:value-x                13
	:value-y                62
	:rows                   12
	:foreground-color       ""
	:label                  "  User Name   User ID   Comment"
	:title                  ""
	:label-type             :string
	:layout-type            :vertical
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:initial-state          :active
	:droppable              nil
	:default-drop-site      nil
	:menu                   nil
	:notify-handler         UserList_notify
	:event-handler          nil
	:initial-list-values    ()
	:initial-list-glyphs    ()
	:initial-selections     ()
	:user-data              ()
	:actions                (
		(
		:from                   (basewin UserList_list)
		:when                   (Notify )
		:to                     (basewin UserList_list)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (UserList_notify)
		)
	)
)
(
	:type                   :group
	:name                   BasewinUserList_group
	:x                      13
	:y                      45
	:group-type             nil
	:members                (UserList_list )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          BasewinButtons_group
	:anchor-point           :south-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   NameService_popup
	:owner                  basewin
	:width                  394
	:height                 250
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager: Select Naming Service"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           NameServicePopup_done_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (NameService_popup)
		:when                   (Done )
		:to                     (NameService_popup)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (NameServicePopup_done_notify)
		)
	)
)
(
	:type                   :control-area
	:name                   NameServiceSelect_controls
	:owner                  NameService_popup
	:help                   "Select Naming Service

Use this window to select which naming service to
use, which domain or host (if appropriate) to
work with, and which user accounts to show.
"
	:x                      0
	:y                      0
	:width                  394
	:height                 250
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
	:name                   NamingServiceLabel_msg
	:owner                  NameServiceSelect_controls
	:help                   ""
	:x                      9
	:y                      12
	:width                  110
	:height                 13
	:foreground-color       ""
	:label                  "Naming Service:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   NameService_setting
	:owner                  NameServiceSelect_controls
	:help                   "Naming Service choice

Choose either NIS or NIS+ if you are using a
naming service, or choose None if you are using
/etc files on a local machine.
"
	:x                      9
	:y                      37
	:width                  47
	:height                 69
	:value-x                9
	:value-y                37
	:rows                   0
	:columns                1
	:layout-type            :vertical
	:foreground-color       ""
	:setting-type           :exclusive
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("NIS+" "NIS" "None" )
	:choice-label-types     (:string :string :string )
	:choice-colors          ("" "" "" )
	:initial-selections     (nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (NameService_popup NameService_setting "NIS+")
		:when                   (Notify )
		:to                     (NameService_popup NISplusDomainName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS")
		:when                   (Notify )
		:to                     (NameService_popup NISplusDomainName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (NameService_popup NameService_setting "None")
		:when                   (Notify )
		:to                     (NameService_popup NISplusDomainName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS+")
		:when                   (Notify )
		:to                     (NameService_popup NISDomainName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS")
		:when                   (Notify )
		:to                     (NameService_popup NISDomainName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (NameService_popup NameService_setting "None")
		:when                   (Notify )
		:to                     (NameService_popup NISDomainName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS+")
		:when                   (Notify )
		:to                     (NameService_popup EtcFileName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS")
		:when                   (Notify )
		:to                     (NameService_popup EtcFileName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (NameService_popup NameService_setting "None")
		:when                   (Notify )
		:to                     (NameService_popup EtcFileName_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS+")
		:when                   (Notify )
		:to                     (AddUser_popup AddCredTableSetup_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (NameService_popup NameService_setting "NIS+")
		:when                   (Deselect )
		:to                     (AddUser_popup AddCredTableSetup_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
	)
)
(
	:type                   :text-field
	:name                   NISplusDomainName_text
	:owner                  NameServiceSelect_controls
	:help                   "Domain Name for NIS+

Enter the name of the domain in which you want to
manage user accounts. The default is the current
domain.
"
	:x                      67
	:y                      41
	:width                  307
	:height                 15
	:value-x                174
	:value-y                41
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Domain Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          "snaglab.east.sun.com"
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   NISDomainName_text
	:owner                  NameServiceSelect_controls
	:help                   "Domain Name for NIS

Shows the name of your current NIS domain. You
cannot change the NIS domain. When you choose NIS
for your naming service, you can only view user
account information; you cannot modify any NIS 
account information with User Account Manager.
"
	:x                      67
	:y                      64
	:width                  267
	:height                 15
	:value-x                174
	:value-y                64
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Domain Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          "snaglab.east.sun.com"
	:initial-state          :inactive
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   EtcFileName_text
	:owner                  NameServiceSelect_controls
	:help                   "Use /etc files on host:

Enter the name of the host on which you wish to
manage user account information using the /etc
files on that host. The default is the current
host.
"
	:x                      67
	:y                      89
	:width                  311
	:height                 15
	:value-x                226
	:value-y                89
	:value-length           19
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Use /etc files on host:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :inactive
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ShowSomeAllUsers_setting
	:owner                  NameServiceSelect_controls
	:help                   "Show:

Choose whether you want the scrolling list in the
main window to show all users, some users, or no
users.

Showing no users eliminates the time required to
fetch and display information about users, which
may be fine if you are just adding new user
accounts.

Showing some users allows you to show a
particular user or to show a subset of all users
based on a wildcard specification for the account
name. Note that doing a wildcard search may be
much slower than finding a single user account.
"
	:x                      9
	:y                      126
	:width                  153
	:height                 23
	:value-x                56
	:value-y                126
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Show:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("All Users" "Some Users" "No Users" )
	:choice-label-types     (:string :string :string )
	:choice-colors          ("" "" "" )
	:choice-defaults        (t nil nil )
	:initial-selections     (t nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "Some Users")
		:when                   (Notify )
		:to                     (NameService_popup ShowSomeUsersSpec_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "No Users")
		:when                   (Notify )
		:to                     (NameService_popup ShowSomeUsersSpec_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "All Users")
		:when                   (Notify )
		:to                     (NameService_popup ShowSomeUsersSpec_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "Some Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg1)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "No Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg1)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "All Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg1)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "Some Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg2)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "No Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg2)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "All Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg2)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "Some Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg3)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "All Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg3)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "No Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg3)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "Some Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg4)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "All Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg4)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
		(
		:from                   (NameService_popup ShowSomeAllUsers_setting "No Users")
		:when                   (Notify )
		:to                     (NameService_popup NameServiceNote_msg4)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Hide)
		)
	)
)
(
	:type                   :text-field
	:name                   ShowSomeUsersSpec_text
	:owner                  NameServiceSelect_controls
	:help                   "Show text entry field

Enter a string on which to match. 

If you use only alphabetic or numeric characters,
User Manager will look for an exact match on the
characters in the Login Name.  This is a fairly
fast operation.

Wildcard matching is done similarly to the
C-shell. For the name you enter to match the name
in an entry, they must be identical or satisfy
the following special sequences which appear in
the search pattern:
 
*	Matches any sequence of characters in
	the search pattern.
 
?	Matches any single character in the
	search pattern.
 
[chars]	Matches any character in the set given by
	[chars].  If a sequence of the form x-y
	appears in [chars], then any character
	between `x' and `y', inclusive, will
	match. For example, [qz] matches either
	'q' or 'z', while [a-d] matches any of
	'a', 'b', 'c', or 'd'.
 
\\x	Matches the single character `x'.  This
	provides a way of avoiding the special
	interpretation of the characters *?[]\\
	in the search pattern.
"
	:x                      162
	:y                      134
	:width                  172
	:height                 15
	:value-x                174
	:value-y                134
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  " "
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :invisible
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   NSSelectShowUsers_group
	:x                      9
	:y                      126
	:group-type             :row
	:members                (ShowSomeAllUsers_setting ShowSomeUsersSpec_text )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     0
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
	:type                   :message
	:name                   NameServiceNote_msg1
	:owner                  NameServiceSelect_controls
	:help                   "This note applies to the text entry field above
for showing some users. If you have a large
database of user accounts (several hundred),
wildcard searching may take a few minutes.
"
	:x                      59
	:y                      154
	:width                  208
	:height                 13
	:foreground-color       ""
	:label                  "Enter one name, or use a wildcard"
	:label-type             :string
	:label-bold             nil
	:initial-state          :invisible
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   NameServiceNote_msg2
	:owner                  NameServiceSelect_controls
	:help                   "This note applies to the text entry field above
for showing some users. If you have a large
database of user accounts (several hundred),
wildcard searching may take a few minutes.
"
	:x                      59
	:y                      167
	:width                  200
	:height                 13
	:foreground-color       ""
	:label                  "specification to retrieve multiple"
	:label-type             :string
	:label-bold             nil
	:initial-state          :invisible
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   NameServiceNote_msg3
	:owner                  NameServiceSelect_controls
	:help                   "This note applies to the text entry field above
for showing some users. If you have a large
database of user accounts (several hundred),
wildcard searching may take a few minutes.
"
	:x                      59
	:y                      180
	:width                  209
	:height                 13
	:foreground-color       ""
	:label                  "names. Retrieving multiple names"
	:label-type             :string
	:label-bold             nil
	:initial-state          :invisible
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   NameServiceNote_msg4
	:owner                  NameServiceSelect_controls
	:help                   "This note applies to the text entry field above
for showing some users. If you have a large
database of user accounts (several hundred),
wildcard searching may take a few minutes.
"
	:x                      59
	:y                      193
	:width                  80
	:height                 13
	:foreground-color       ""
	:label                  "may be slow."
	:label-type             :string
	:label-bold             nil
	:initial-state          :invisible
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   NSSelectMsg_group
	:x                      59
	:y                      154
	:group-type             :column
	:members                (NameServiceNote_msg1 NameServiceNote_msg2 NameServiceNote_msg3 NameServiceNote_msg4 )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       0
	:anchor-object          ShowSomeAllUsers_setting
	:anchor-point           :south-west
	:reference-point        :north-west
	:horizontal-offset      50
	:vertical-offset        5
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   SelectNameService_apply_button
	:owner                  NameServiceSelect_controls
	:help                   "Apply

Press this button to use the selections you have
made and to show the main window.
"
	:x                      139
	:y                      216
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         SelectNS_Apply_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (NameService_popup SelectNameService_apply_button)
		:when                   (Notify )
		:to                     (NameService_popup SelectNameService_apply_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (SelectNS_Apply_notify)
		)
	)
)
(
	:type                   :button
	:name                   SelectNameService_reset_button
	:owner                  NameServiceSelect_controls
	:help                   "Reset

Press this button to restore the default settings
for naming service, domain or host, and user
selection.
"
	:x                      205
	:y                      216
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         SelectNS_Reset_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (NameService_popup SelectNameService_reset_button)
		:when                   (Notify )
		:to                     (NameService_popup SelectNameService_reset_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (SelectNS_Reset_notify)
		)
	)
)
(
	:type                   :group
	:name                   NSSelectButtons_group
	:x                      139
	:y                      216
	:group-type             :row
	:members                (SelectNameService_apply_button SelectNameService_reset_button )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     13
	:vertical-spacing       10
	:anchor-object          NameServiceSelect_controls
	:anchor-point           :south
	:reference-point        :south
	:horizontal-offset      0
	:vertical-offset        -15
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   FindUser_popup
	:owner                  basewin
	:width                  326
	:height                 142
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager: Find User"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   FindUser_controls
	:owner                  FindUser_popup
	:help                   "Find User

Use this pop-up window to locate a particular
user account in the scrolling list of the base
window.  Enter a value into any of the three
fields where you want a match. The entry found
can match any of the values you enter, that is it
will find the first entry that matches the User
Name OR the User ID OR the Comment.  Press the
Find button to begin the search. Pressing the
Find button again will find the next match.

Find searches only the entries shown in the
scrolling list in the base window, which may be a
subset of all user accounts.
"
	:x                      0
	:y                      0
	:width                  326
	:height                 142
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
	:type                   :text-field
	:name                   FindUserName_text
	:owner                  FindUser_controls
	:help                   "User Name

Enter a string to match against user names.

Matching is done similarly to the C-shell. For
the name you enter to match the name in an
account, they must be identical or satisfy the
following special sequences which appear in the
search pattern:
 
*	Matches any sequence of characters in
	the search pattern.
 
?	Matches any single character in the
	search pattern.
 
[chars]	Matches any character in the set given by
	[chars].  If a sequence of the form x-y
	appears in [chars], then any character
	between `x' and `y', inclusive, will
	match.
 
\\x	Matches the single character `x'.  This
	provides a way of avoiding the special
	interpretation of the characters *?[]\\
	in the search pattern.
"
	:x                      16
	:y                      11
	:width                  290
	:height                 15
	:value-x                106
	:value-y                11
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User Name: "
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   FindUserID_text
	:owner                  FindUser_controls
	:help                   "User ID

Enter a string to match against user IDs.

Matching is done similarly to the C-shell. For
the ID you enter to match the ID in an account,
they must be identical or satisfy the following
special sequences which appear in the search
pattern:
 
*	Matches any sequence of characters in
	the search pattern.
 
?	Matches any single character in the
	search pattern.
 
[chars]	Matches any character in the set given by
	[chars].  If a sequence of the form x-y
	appears in [chars], then any character
	between `x' and `y', inclusive, will
	match.
 
\\x	Matches the single character `x'.  This
	provides a way of avoiding the special
	interpretation of the characters *?[]\\
	in the search pattern.
"
	:x                      44
	:y                      39
	:width                  126
	:height                 15
	:value-x                106
	:value-y                39
	:value-length           8
	:stored-length          8
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User ID:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   FindUserComment_text
	:owner                  FindUser_controls
	:help                   "Comment

Enter a string to match against user comments.

Matching is done similarly to the C-shell. For
the comment you enter to match the comment in an
account, they must be identical or satisfy the
following special sequences which appear in the
search pattern:
 
*	Matches any sequence of characters in
	the search pattern.
 
?	Matches any single character in the
	search pattern.
 
[chars]	Matches any character in the set given by
	[chars].  If a sequence of the form x-y
	appears in [chars], then any character
	between `x' and `y', inclusive, will
	match.
 
\\x	Matches the single character `x'.  This
	provides a way of avoiding the special
	interpretation of the characters *?[]\\
	in the search pattern.
"
	:x                      30
	:y                      67
	:width                  276
	:height                 15
	:value-x                106
	:value-y                67
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Comment:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   FindUserText_group
	:x                      16
	:y                      11
	:group-type             :column
	:members                (FindUserName_text FindUserID_text FindUserComment_text )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       13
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
	:name                   FindUser_find_button
	:owner                  FindUser_controls
	:help                   "Find

Press this button to begin searching for the
first user entry that matches your criteria.
"
	:x                      142
	:y                      109
	:width                  45
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Find"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         FindUser_find_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (FindUser_popup FindUser_find_button)
		:when                   (Notify )
		:to                     (FindUser_popup FindUser_find_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (FindUser_find_notify)
		)
	)
)
(
	:type                   :popup-window
	:name                   ModifyUser_popup
	:owner                  basewin
	:width                  424
	:height                 706
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager: Modify User"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   ModifyUser_top_controls
	:owner                  ModifyUser_popup
	:help                   "Modify User

Use this window to make changes to the user
account you selected. If you change your mind and
don't want to make any changes, just pull the
push-pin to dismiss the window.
"
	:x                      0
	:y                      0
	:width                  424
	:height                 384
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
	:name                   ModUserIdentity_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      17
	:y                      10
	:width                  104
	:height                 13
	:foreground-color       ""
	:label                  "USER IDENTITY"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModLoginName_text
	:owner                  ModifyUser_top_controls
	:help                   "User Name

This is the name by which a human user is known
to the system. A User Name may contain the
characters A-Z, a-z, 0-9. The first character
must be a letter, and the name must include at
least one lower-case letter. The name must be
between 2 and 8 characters in length.
"
	:x                      84
	:y                      25
	:width                  150
	:height                 15
	:value-x                170
	:value-y                25
	:value-length           8
	:stored-length          8
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModUserID_text
	:owner                  ModifyUser_top_controls
	:help                   "User ID

A user identifier is a decimal number in the
range of zero through 60001 inclusive that is
associated with one particular user name.
Remember that user identifiers 0-99 are reserved
for special purposes in Solaris.
"
	:x                      108
	:y                      50
	:width                  150
	:height                 15
	:value-x                170
	:value-y                50
	:value-length           11
	:stored-length          11
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User ID:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModPrimaryGroup_text
	:owner                  ModifyUser_top_controls
	:help                   "Primary Group

A group identifier is a decimal number in the
range of 0 through 60001 inclusive that is
associated with one particular group name.
Remember that user identifiers 0-99 are reserved
for special purposes in Solaris.

You may enter either the name or the number of
the group.
"
	:x                      60
	:y                      75
	:width                  190
	:height                 15
	:value-x                170
	:value-y                75
	:value-length           10
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Primary Group:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModSecondaryGroups_text
	:owner                  ModifyUser_top_controls
	:help                   "Secondary Groups

Enter one or more group names or numbers to which
this user also belongs in addtion to their
primary group. If you enter more than one name or
number, separate them with commas.
"
	:x                      36
	:y                      100
	:width                  358
	:height                 15
	:value-x                170
	:value-y                100
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Secondary Groups:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModComments_text
	:owner                  ModifyUser_top_controls
	:help                   "Comment

Use this field to store information any you find
useful. The comment is not used by any program.
Comments may contain any printable characters.

A typical use for the comment field is to store
the user's full name for reference. Sometimes
the user's company or group affiliation is also
included.
"
	:x                      94
	:y                      125
	:width                  300
	:height                 15
	:value-x                170
	:value-y                125
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Comment:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModDefaultShell_setting
	:owner                  ModifyUser_top_controls
	:help                   "Default Shell

Select one of the common shell programs, or
specify Other to use some other shell program. 
If you select Other, you must supply a full path
name to the shell binary file in the adjacent
text field.
"
	:x                      82
	:y                      150
	:width                  166
	:height                 23
	:value-x                170
	:value-y                150
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Login Shell:"
	:label-type             :string
	:notify-handler         ModDefaultShell_notify
	:event-handler          nil
	:choices                ("C" "Bourne" "Korn" "Other" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:choice-defaults        (nil t nil nil )
	:initial-selections     (nil t nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModDefaultShell_setting)
		:when                   (Notify )
		:to                     (ModifyUser_popup ModDefaultShell_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModDefaultShell_notify)
		)
	)
)
(
	:type                   :group
	:name                   ModUserIdentItems_group
	:x                      36
	:y                      25
	:group-type             :column
	:members                (ModLoginName_text ModUserID_text ModPrimaryGroup_text ModSecondaryGroups_text ModComments_text ModDefaultShell_setting )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:type                   :group
	:name                   ModUserIdentBox_group
	:x                      17
	:y                      10
	:group-type             nil
	:members                (ModUserIdentity_msg ModUserIdentItems_group )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:name                   ModDefaultShell_text
	:owner                  ModifyUser_top_controls
	:help                   "Default Shell path

If you select one of the standard shell programs,
this field will be filled in with the usual path
for that shell. If that shell is located in an
unusual place at your site, you should fill in
the correct path.

If you select Other for the Default Shell, you
must fill in this field with the full path to
that shell.
"
	:x                      242
	:y                      155
	:width                  136
	:height                 15
	:value-x                242
	:value-y                155
	:value-length           17
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModDefShellText_group
	:x                      255
	:y                      155
	:group-type             nil
	:members                (ModDefaultShell_text )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          ModDefaultShell_setting
	:anchor-point           :south-east
	:reference-point        :south-west
	:horizontal-offset      7
	:vertical-offset        -3
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModAccountSecurity_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      12
	:y                      182
	:width                  138
	:height                 13
	:foreground-color       ""
	:label                  "ACCOUNT SECURITY"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPassword_setting
	:owner                  ModifyUser_top_controls
	:help                   "Password

Use this item to set password status. If you
choose \"Normal password...\" a separate popup
window will appear allowing you to set the actual
password.
"
	:x                      95
	:y                      192
	:width                  270
	:height                 23
	:value-x                171
	:value-y                192
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Password:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Cleared until first login" "Account is locked" "No passwd -- setuid only" "Normal password..." )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:choice-defaults        (t nil nil nil )
	:initial-selections     (t nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModPassword_setting "Normal password...")
		:when                   (Notify )
		:to                     (SetPassword_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :text-field
	:name                   ModMinChange_text
	:owner                  ModifyUser_top_controls
	:help                   "Min Change

This field limits the frequency of password
changes by imposing a minimum number of days
between changes. Any change attempted within a
shorter interval will be rejected. This limiting
feature is useful in ensuring that users really
change their passwords periodically, rather than
making a change then returning to the old
password value a few seconds later. The number of
days is a decimal integer. If this field is
blank, no minimum is enforced.
"
	:x                      79
	:y                      223
	:width                  132
	:height                 15
	:value-x                171
	:value-y                223
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Min Change:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModMinChangeUnits_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      219
	:y                      225
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModMinChange_group
	:x                      79
	:y                      223
	:group-type             :row
	:members                (ModMinChange_text ModMinChangeUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   ModMaxChange_text
	:owner                  ModifyUser_top_controls
	:help                   "Max Change

This field limits how long a password may remain
unchanged. If the password has not been changed
within this number of days since the previous
change, the user will not be able to log in to
the account, and action must be taken by the
administrator to re-enable the account. The
number of days is a decimal integer.  If this
field is blank, no expiration is enforced.
"
	:x                      78
	:y                      246
	:width                  133
	:height                 15
	:value-x                171
	:value-y                246
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Max Change:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModMaxChangeUnits_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      219
	:y                      248
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModMaxChange_group
	:x                      78
	:y                      246
	:group-type             :row
	:members                (ModMaxChange_text ModMaxChangeUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   ModMaxInactive_text
	:owner                  ModifyUser_top_controls
	:help                   "Max Inactive

This field limits how many days an account may
remain unused (no login) before the account is
locked automatically. The number of days is a
decimal integer. If this field is blank, there 
is no limit.
"
	:x                      74
	:y                      269
	:width                  137
	:height                 15
	:value-x                171
	:value-y                269
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Max Inactive:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModMaxInactiveUnits_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      219
	:y                      271
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModMaxInactive_group
	:x                      74
	:y                      269
	:group-type             :row
	:members                (ModMaxInactive_text ModMaxInactiveUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   ModExpireDateDay_setting
	:owner                  ModifyUser_top_controls
	:help                   "Expiration Date - Day

Choose a day of the month for the expiration
date. Choose None for no expiration date.
"
	:x                      173
	:y                      288
	:width                  67
	:height                 23
	:value-x                173
	:value-y                288
	:rows                   4
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         ModExpireDaySet_notify
	:event-handler          nil
	:choices                ("None" "8" "16" "24" "1" "9" "17" "25" "2" "10" "18" "26" "3" "11" "19" "27" "4" "12" "20" "28" "5" "13" "21" "29" "6" "14" "22" "30" "7" "15" "23" "31" )
	:choice-label-types     (:string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" )
	:choice-defaults        (t nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModExpireDateDay_setting)
		:when                   (Notify )
		:to                     (ModifyUser_popup ModExpireDateDay_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModExpireDaySet_notify)
		)
	)
)
(
	:type                   :setting
	:name                   ModExpireDateMonth_setting
	:owner                  ModifyUser_top_controls
	:help                   "Expiration Date - Month

Choose a month for the expiration date. Choose
None for no expiration date.
"
	:x                      240
	:y                      288
	:width                  73
	:height                 23
	:value-x                240
	:value-y                288
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         ModExpireMonthSet_notify
	:event-handler          nil
	:choices                ("None" "Jan" "Feb" "March" "April" "May" "June" "July" "Aug" "Sept" "Oct" "Nov" "Dec" )
	:choice-label-types     (:string :string :string :string :string :string :string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" "" "" "" )
	:choice-defaults        (t nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModExpireDateMonth_setting)
		:when                   (Notify )
		:to                     (ModifyUser_popup ModExpireDateMonth_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModExpireMonthSet_notify)
		)
	)
)
(
	:type                   :setting
	:name                   ModExpireDateYear_setting
	:owner                  ModifyUser_top_controls
	:help                   "Expiration Date - Year

Choose a year for the expiration date. Choose
None for no expiration date.
"
	:x                      313
	:y                      288
	:width                  68
	:height                 23
	:value-x                313
	:value-y                288
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         ModExpireYearSet_notify
	:event-handler          nil
	:choices                ("None" "1992" "1993" "1994" "1995" "1996" "1997" "1998" "1999" "2000" "2001" )
	:choice-label-types     (:string :string :string :string :string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" "" )
	:choice-defaults        (t nil nil nil nil nil nil nil nil nil nil )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModExpireDateYear_setting)
		:when                   (Notify )
		:to                     (ModifyUser_popup ModExpireDateYear_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModExpireYearSet_notify)
		)
	)
)
(
	:type                   :group
	:name                   ModExpireDateSettings_group
	:x                      173
	:y                      288
	:group-type             :row
	:members                (ModExpireDateDay_setting ModExpireDateMonth_setting ModExpireDateYear_setting )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     0
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :east
	:reference-point        :west
	:horizontal-offset      10
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModExpireDate_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      55
	:y                      293
	:width                  108
	:height                 13
	:foreground-color       ""
	:label                  "Expiration Date:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModExpireDate_group
	:x                      55
	:y                      288
	:group-type             nil
	:members                (ModExpireDateSettings_group ModExpireDate_msg )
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
	:type                   :text-field
	:name                   ModWarning_text
	:owner                  ModifyUser_top_controls
	:help                   "Warning

This field specifies how many days before the
password expires that a warning message is
displayed to the user. The number of days is a
decimal integer. If this field is blank then no
warning is given.
"
	:x                      103
	:y                      315
	:width                  108
	:height                 15
	:value-x                171
	:value-y                315
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Warning:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModWarningUnits_msg
	:owner                  ModifyUser_top_controls
	:help                   ""
	:x                      219
	:y                      317
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModWarning_group
	:x                      103
	:y                      315
	:group-type             :row
	:members                (ModWarning_text ModWarningUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   ModPassword_group
	:x                      55
	:y                      192
	:group-type             nil
	:members                (ModPassword_setting ModMinChange_group ModMaxChange_group ModMaxInactive_group ModExpireDate_group ModWarning_group )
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
	:name                   ModSecurity_group
	:x                      12
	:y                      182
	:group-type             nil
	:members                (ModAccountSecurity_msg ModPassword_group )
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
	:name                   Mod_Apply_top_button
	:owner                  ModifyUser_top_controls
	:help                   "Apply

Press this button to make the changes you have
specified.
"
	:x                      118
	:y                      346
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ModApply_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup Mod_Apply_top_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup Mod_Apply_top_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModApply_notify)
		)
	)
)
(
	:type                   :button
	:name                   Mod_Reset_top_button
	:owner                  ModifyUser_top_controls
	:help                   "Reset

Press this button to restore the field values
that are still in the database, discarding any
changes you have made in this window.
"
	:x                      184
	:y                      346
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         Mod_Reset_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup Mod_Reset_top_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup Mod_Reset_top_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (Mod_Reset_notify)
		)
	)
)
(
	:type                   :button
	:name                   Mod_Help_top_button
	:owner                  ModifyUser_top_controls
	:help                   "Help

Press this button to show the Help Handbook
for User Account Manager.
"
	:x                      248
	:y                      346
	:width                  55
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Help..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ModHelp_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup Mod_Help_top_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup Mod_Help_top_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModHelp_notify)
		)
	)
)
(
	:type                   :button
	:name                   ModGrowWindow_button
	:owner                  ModifyUser_top_controls
	:help                   "+ Button

Press this button to enlarge the window to see
additional fields related to this user account.
"
	:x                      365
	:y                      346
	:width                  26
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "+"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ModGrowWindow_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModGrowWindow_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup ModGrowWindow_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModGrowWindow_notify)
		)
	)
)
(
	:type                   :group
	:name                   ModTopButtons_group
	:x                      118
	:y                      346
	:group-type             nil
	:members                (Mod_Apply_top_button Mod_Reset_top_button Mod_Help_top_button ModGrowWindow_button )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :control-area
	:name                   ModifyUser_bottom_controls
	:owner                  ModifyUser_popup
	:help                   "Modify User

Use this window to make changes to the user
account you selected. If you change your mind and
don't want to make any changes, just pull the
push-pin to dismiss the window.
"
	:x                      0
	:y                      384
	:width                  424
	:height                 322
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
	:name                   ModHomeDirectory_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      17
	:y                      10
	:width                  124
	:height                 13
	:foreground-color       ""
	:label                  "HOME DIRECTORY"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModHomeDirPath_text
	:owner                  ModifyUser_bottom_controls
	:help                   "Path

Specify the full path to the home directory for
this new user account.
"
	:x                      129
	:y                      30
	:width                  265
	:height                 15
	:value-x                170
	:value-y                30
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Path:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModHomeDirServer_text
	:owner                  ModifyUser_bottom_controls
	:help                   "Server

Specify the name of the system where the home
directory exists for this user account.
"
	:x                      115
	:y                      51
	:width                  279
	:height                 15
	:value-x                170
	:value-y                51
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Server:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModAutoHomeSetup_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "AutoHome Setup

Check this item if you want an automount entry
for this user's home directory to be set up.
"
	:x                      46
	:y                      72
	:width                  245
	:height                 23
	:value-x                170
	:value-y                72
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "AutoHome Setup:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Yes if checked" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModHomeDirItems_group
	:x                      46
	:y                      30
	:group-type             nil
	:members                (ModHomeDirPath_text ModHomeDirServer_text ModAutoHomeSetup_setting )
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
	:type                   :message
	:name                   ModPermissions_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      76
	:y                      109
	:width                  86
	:height                 13
	:foreground-color       ""
	:label                  "Permissions"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModRead_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      170
	:y                      109
	:width                  33
	:height                 13
	:foreground-color       ""
	:label                  "Read"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModWrite_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      212
	:y                      109
	:width                  36
	:height                 13
	:foreground-color       ""
	:label                  "Write"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModExecute_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      256
	:y                      109
	:width                  52
	:height                 13
	:foreground-color       ""
	:label                  "Execute"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModOwner_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      115
	:y                      131
	:width                  48
	:height                 13
	:foreground-color       ""
	:label                  "Owner:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModGroup_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      119
	:y                      152
	:width                  44
	:height                 13
	:foreground-color       ""
	:label                  "Group:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   ModWorld_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      121
	:y                      175
	:width                  42
	:height                 13
	:foreground-color       ""
	:label                  "World:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModUserPermisLabels_group
	:x                      76
	:y                      109
	:group-type             nil
	:members                (ModPermissions_msg ModRead_msg ModWrite_msg ModExecute_msg ModOwner_msg ModGroup_msg ModWorld_msg )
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
	:name                   ModPermisOwnerRead_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      180
	:y                      124
	:width                  34
	:height                 23
	:value-x                180
	:value-y                124
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisOwnerWrite_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      224
	:y                      124
	:width                  34
	:height                 23
	:value-x                224
	:value-y                124
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisOwnerExec_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      268
	:y                      124
	:width                  34
	:height                 23
	:value-x                268
	:value-y                124
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisGroupRead_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      180
	:y                      147
	:width                  34
	:height                 23
	:value-x                180
	:value-y                147
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisGroupWrite_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      224
	:y                      147
	:width                  34
	:height                 23
	:value-x                224
	:value-y                147
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisGroupExec_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      268
	:y                      147
	:width                  34
	:height                 23
	:value-x                268
	:value-y                147
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisWorldRead_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      180
	:y                      170
	:width                  34
	:height                 23
	:value-x                180
	:value-y                170
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisWorldWrite_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      224
	:y                      170
	:width                  34
	:height                 23
	:value-x                224
	:value-y                170
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModPermisWorldExec_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      268
	:y                      170
	:width                  34
	:height                 23
	:value-x                268
	:value-y                170
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModUserCheckBoxes_group
	:x                      180
	:y                      124
	:group-type             :row-column
	:members                (ModPermisOwnerRead_setting ModPermisOwnerWrite_setting ModPermisOwnerExec_setting ModPermisGroupRead_setting ModPermisGroupWrite_setting ModPermisGroupExec_setting ModPermisWorldRead_setting ModPermisWorldWrite_setting ModPermisWorldExec_setting )
	:rows                   3
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       0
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
	:name                   ModUserPermis_group
	:x                      76
	:y                      109
	:group-type             nil
	:members                (ModUserPermisLabels_group ModUserCheckBoxes_group )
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
	:name                   ModHomeDir_group
	:x                      17
	:y                      10
	:group-type             nil
	:members                (ModHomeDirectory_msg ModHomeDirItems_group ModUserPermis_group )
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
	:type                   :message
	:name                   ModMiscellaneous_msg
	:owner                  ModifyUser_bottom_controls
	:help                   ""
	:x                      17
	:y                      205
	:width                  114
	:height                 13
	:foreground-color       ""
	:label                  "MISCELLANEOUS"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   ModMailServerPath_text
	:owner                  ModifyUser_bottom_controls
	:help                   "Mail Server

Enter the host name of the system where this
user's mailbox exists.
"
	:x                      81
	:y                      222
	:width                  313
	:height                 15
	:value-x                170
	:value-y                222
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Mail Server:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   ModCredTableSetup_setting
	:owner                  ModifyUser_bottom_controls
	:help                   "Cred. Table Setup

Check this item to setup an NIS+ security entry
for this user.
"
	:x                      39
	:y                      245
	:width                  252
	:height                 23
	:value-x                170
	:value-y                245
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Cred. Table Setup:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Yes if checked" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   ModMiscItems_group
	:x                      39
	:y                      222
	:group-type             :column
	:members                (ModMailServerPath_text ModCredTableSetup_setting )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       8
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
	:name                   ModMisc_group
	:x                      17
	:y                      205
	:group-type             nil
	:members                (ModMiscellaneous_msg ModMiscItems_group )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :button
	:name                   Mod_Apply_bottom_button
	:owner                  ModifyUser_bottom_controls
	:help                   "Apply

Press this button to make the changes you have
specified.
"
	:x                      117
	:y                      284
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ModApply_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup Mod_Apply_bottom_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup Mod_Apply_bottom_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModApply_notify)
		)
	)
)
(
	:type                   :button
	:name                   Mod_Reset_bottom_button
	:owner                  ModifyUser_bottom_controls
	:help                   "Reset

Press this button to restore the field values
that are still in the database, discarding any
changes you have made in this window.
"
	:x                      183
	:y                      284
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         Mod_Reset_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup Mod_Reset_bottom_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup Mod_Reset_bottom_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (Mod_Reset_notify)
		)
	)
)
(
	:type                   :button
	:name                   Mod_Help_bottom_button
	:owner                  ModifyUser_bottom_controls
	:help                   "Help

Press this button to show the Help Handbook
for User Account Manager.
"
	:x                      247
	:y                      284
	:width                  55
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Help..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ModHelp_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup Mod_Help_bottom_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup Mod_Help_bottom_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModHelp_notify)
		)
	)
)
(
	:type                   :button
	:name                   ModShrinkWindow_button
	:owner                  ModifyUser_bottom_controls
	:help                   "- Button

Press this button to shrink the window, hiding
the extra fields in the lower half of the
window.
"
	:x                      357
	:y                      284
	:width                  26
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "-"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ModShrinkWindow_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ModifyUser_popup ModShrinkWindow_button)
		:when                   (Notify )
		:to                     (ModifyUser_popup ModShrinkWindow_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModShrinkWindow_notify)
		)
	)
)
(
	:type                   :group
	:name                   ModBottomButtons_group
	:x                      117
	:y                      284
	:group-type             nil
	:members                (Mod_Apply_bottom_button Mod_Reset_bottom_button Mod_Help_bottom_button ModShrinkWindow_button )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :popup-window
	:name                   AddUser_popup
	:owner                  basewin
	:width                  412
	:height                 710
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager: Add User"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 t
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   AddUser_controls
	:owner                  AddUser_popup
	:help                   "Add User

Use this window to add a new user account. You
must supply values for User Name, User ID, and
Primary Group. Other fields take the default
values shown.
"
	:x                      0
	:y                      0
	:width                  412
	:height                 710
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
	:name                   AddUserIdentity_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      15
	:y                      9
	:width                  104
	:height                 13
	:foreground-color       ""
	:label                  "USER IDENTITY"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddLoginName_text
	:owner                  AddUser_controls
	:help                   "User Name

This is the name by which a human user is known
to the system. A User Name may contain the
characters A-Z, a-z, 0-9. The first character
must be a letter, and the name must include at
least one lower-case letter. The name must be
between 2 and 8 characters in length.
"
	:x                      82
	:y                      26
	:width                  150
	:height                 15
	:value-x                168
	:value-y                26
	:value-length           8
	:stored-length          8
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddUserID_text
	:owner                  AddUser_controls
	:help                   "User ID

A user identifier is a decimal number in the
range of zero through 60001 inclusive that is
associated with one particular user name.
"
	:x                      106
	:y                      49
	:width                  150
	:height                 15
	:value-x                168
	:value-y                49
	:value-length           11
	:stored-length          11
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User ID:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddPrimaryGroup_text
	:owner                  AddUser_controls
	:help                   "Primary Group

A group identifier is a decimal number in the
range of 0 through 60001 inclusive that is
associated with one particular group name.
Remember that user identifiers 0-99 are reserved
for special purposes in Solaris.

You may enter either the name or the number of
the group.
"
	:x                      58
	:y                      72
	:width                  190
	:height                 15
	:value-x                168
	:value-y                72
	:value-length           10
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Primary Group:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddSecondaryGroups_text
	:owner                  AddUser_controls
	:help                   "Secondary Groups

Enter one or more group names or numbers to which
this user also belongs in addtion to their
primary group. If you enter more than one name or
number, separate them with commas.
"
	:x                      34
	:y                      95
	:width                  358
	:height                 15
	:value-x                168
	:value-y                95
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Secondary Groups:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddComment_text
	:owner                  AddUser_controls
	:help                   "Comment

Use this field to store information any you find
useful. The comment is not used by any program.
Comments may contain any printable characters.

A typical use for the comment field is to store
the user's full name for reference. Sometimes
the user's company or group affiliation is also
included.
"
	:x                      92
	:y                      118
	:width                  300
	:height                 15
	:value-x                168
	:value-y                118
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Comment:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddDefaultShell_setting
	:owner                  AddUser_controls
	:help                   "Default Shell

Select one of the common shell programs, or
specify Other to use some other shell program. 
If you select Other, you must supply a full path
name to the shell binary file in the adjacent
text field.
"
	:x                      80
	:y                      141
	:width                  166
	:height                 23
	:value-x                168
	:value-y                141
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Login Shell:"
	:label-type             :string
	:notify-handler         AddDefaultShell_notify
	:event-handler          nil
	:choices                ("C" "Bourne" "Korn" "Other" )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:choice-defaults        (nil t nil nil )
	:initial-selections     (nil t nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup AddDefaultShell_setting)
		:when                   (Notify )
		:to                     (AddUser_popup AddDefaultShell_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddDefaultShell_notify)
		)
	)
)
(
	:type                   :group
	:name                   AddUserIDItems_group
	:x                      34
	:y                      26
	:group-type             :column
	:members                (AddLoginName_text AddUserID_text AddPrimaryGroup_text AddSecondaryGroups_text AddComment_text AddDefaultShell_setting )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       8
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
	:name                   AddUserIdentBox_group
	:x                      15
	:y                      9
	:group-type             nil
	:members                (AddUserIdentity_msg AddUserIDItems_group )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:name                   AddDefaultShell_text
	:owner                  AddUser_controls
	:help                   "Default Shell path

If you select one of the standard shell programs,
this field will be filled in with the usual path
for that shell. If that shell is located in an
unusual place at your site, you should fill in
the correct path.

If you select Other for the Default Shell, you
must fill in this field with the full path to
that shell.
"
	:x                      253
	:y                      146
	:width                  136
	:height                 15
	:value-x                253
	:value-y                146
	:value-length           17
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddDefShellText_group
	:x                      253
	:y                      146
	:group-type             nil
	:members                (AddDefaultShell_text )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          AddDefaultShell_setting
	:anchor-point           :south-east
	:reference-point        :south-west
	:horizontal-offset      7
	:vertical-offset        -3
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddAccountSecurity_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      10
	:y                      180
	:width                  138
	:height                 13
	:foreground-color       ""
	:label                  "ACCOUNT SECURITY"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPassword_setting
	:owner                  AddUser_controls
	:help                   "Password

Use this item to set password status. If you
choose \"Normal password...\" a separate popup
window will appear allowing you to set the actual
password.
"
	:x                      93
	:y                      197
	:width                  270
	:height                 23
	:value-x                169
	:value-y                197
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Password:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Cleared until first login" "Account is locked" "No passwd -- setuid only" "Normal password..." )
	:choice-label-types     (:string :string :string :string )
	:choice-colors          ("" "" "" "" )
	:choice-defaults        (t nil nil nil )
	:initial-selections     (t nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup AddPassword_setting "Normal password...")
		:when                   (Notify )
		:to                     (SetPassword_popup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :text-field
	:name                   AddMinChange_text
	:owner                  AddUser_controls
	:help                   "Min Change

This field limits the frequency of password
changes by imposing a minimum number of days
between changes. Any change attempted within a
shorter interval will be rejected. This limiting
feature is useful in ensuring that users really
change their passwords periodically, rather than
making a change then returning to the old
password value a few seconds later. The number of
days is a decimal integer. If this field is
blank, no minimum is enforced.
"
	:x                      77
	:y                      228
	:width                  132
	:height                 15
	:value-x                169
	:value-y                228
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Min Change:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddMinChangeUnits_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      217
	:y                      230
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddMinChange_group
	:x                      77
	:y                      228
	:group-type             :row
	:members                (AddMinChange_text AddMinChangeUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   AddMaxChange_text
	:owner                  AddUser_controls
	:help                   "Max Change

This field limits how long a password may remain
unchanged. If the password has not been changed
within this number of days since the previous
change, the user will not be able to log in to
the account, and action must be taken by the
administrator to re-enable the account. The
number of days is a decimal integer.  If this
field is blank, no expiration is enforced.
"
	:x                      76
	:y                      251
	:width                  133
	:height                 15
	:value-x                169
	:value-y                251
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Max Change:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddMaxChangeUnits_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      217
	:y                      253
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddMaxChange_group
	:x                      76
	:y                      251
	:group-type             :row
	:members                (AddMaxChange_text AddMaxChangeUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   AddMaxInactive_text
	:owner                  AddUser_controls
	:help                   "Max Inactive

This field limits how many days an account may
remain unused (no login) before the account is
locked automatically. The number of days is a
decimal integer. If this field is blank, there 
is no limit.
"
	:x                      72
	:y                      274
	:width                  137
	:height                 15
	:value-x                169
	:value-y                274
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Max Inactive:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddMaxInactiveUnits_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      217
	:y                      276
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddMaxInactive_group
	:x                      72
	:y                      274
	:group-type             :row
	:members                (AddMaxInactive_text AddMaxInactiveUnits_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   AddExpireDateDay_setting
	:owner                  AddUser_controls
	:help                   "Expiration Date - Day

Choose a day of the month for the expiration
date. Choose None for no expiration date.
"
	:x                      171
	:y                      292
	:width                  67
	:height                 23
	:value-x                171
	:value-y                292
	:rows                   4
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         AddExpireDaySet_notify
	:event-handler          nil
	:choices                ("None" "8" "16" "24" "1" "9" "17" "25" "2" "10" "18" "26" "3" "11" "19" "27" "4" "12" "20" "28" "5" "13" "21" "29" "6" "14" "22" "30" "7" "15" "23" "31" )
	:choice-label-types     (:string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" "" )
	:choice-defaults        (t nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup AddExpireDateDay_setting)
		:when                   (Notify )
		:to                     (AddUser_popup AddExpireDateDay_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddExpireDaySet_notify)
		)
	)
)
(
	:type                   :setting
	:name                   AddExpireDateMonth_setting
	:owner                  AddUser_controls
	:help                   "Expiration Date - Month

Choose a month for the expiration date. Choose
None for no expiration date.
"
	:x                      238
	:y                      292
	:width                  73
	:height                 23
	:value-x                238
	:value-y                292
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         AddExpireMonthSet_notify
	:event-handler          nil
	:choices                ("None" "Jan" "Feb" "March" "April" "May" "June" "July" "Aug" "Sept" "Oct" "Nov" "Dec" )
	:choice-label-types     (:string :string :string :string :string :string :string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" "" "" "" )
	:choice-defaults        (t nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup AddExpireDateMonth_setting)
		:when                   (Notify )
		:to                     (AddUser_popup AddExpireDateMonth_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddExpireMonthSet_notify)
		)
	)
)
(
	:type                   :setting
	:name                   AddExpireDateYear_setting
	:owner                  AddUser_controls
	:help                   "Expiration Date - Year

Choose a year for the expiration date. Choose
None for no expiration date.
"
	:x                      311
	:y                      292
	:width                  68
	:height                 23
	:value-x                311
	:value-y                292
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         AddExpireYearSet_notify
	:event-handler          nil
	:choices                ("None" "1992" "1993" "1994" "1995" "1996" "1997" "1998" "1999" "2000" "2001" )
	:choice-label-types     (:string :string :string :string :string :string :string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" "" "" "" "" "" "" )
	:choice-defaults        (t nil nil nil nil nil nil nil nil nil nil )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup AddExpireDateYear_setting)
		:when                   (Notify )
		:to                     (AddUser_popup AddExpireDateYear_setting)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddExpireYearSet_notify)
		)
	)
)
(
	:type                   :group
	:name                   AddExpireDateSettings_group
	:x                      171
	:y                      292
	:group-type             :row
	:members                (AddExpireDateDay_setting AddExpireDateMonth_setting AddExpireDateYear_setting )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     0
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :east
	:reference-point        :west
	:horizontal-offset      10
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddExpireDate_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      53
	:y                      297
	:width                  108
	:height                 13
	:foreground-color       ""
	:label                  "Expiration Date:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddExpireDate_group
	:x                      53
	:y                      292
	:group-type             nil
	:members                (AddExpireDateSettings_group AddExpireDate_msg )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:type                   :text-field
	:name                   AddWarning_text
	:owner                  AddUser_controls
	:help                   "Warning

This field specifies how many days before the
password expires that a warning message is
displayed to the user. The number of days is a
decimal integer. If this field is blank then no
warning is given.
"
	:x                      101
	:y                      320
	:width                  108
	:height                 15
	:value-x                169
	:value-y                320
	:value-length           5
	:stored-length          5
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Warning:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddWarning_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      217
	:y                      322
	:width                  28
	:height                 13
	:foreground-color       ""
	:label                  "days"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddWarning_group
	:x                      101
	:y                      320
	:group-type             :row
	:members                (AddWarning_text AddWarning_msg )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :labels
	:horizontal-spacing     8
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
	:name                   AddPassword_group
	:x                      53
	:y                      197
	:group-type             nil
	:members                (AddPassword_setting AddMinChange_group AddMaxChange_group AddMaxInactive_group AddExpireDate_group AddWarning_group )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   AddSecurity_group
	:x                      10
	:y                      180
	:group-type             nil
	:members                (AddAccountSecurity_msg AddPassword_group )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:type                   :message
	:name                   AddHomeDirectory_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      10
	:y                      351
	:width                  124
	:height                 13
	:foreground-color       ""
	:label                  "HOME DIRECTORY"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddCreateHomeDir_setting
	:owner                  AddUser_controls
	:help                   "Create Home Dir

Check this item to create a home directory for
the new user account using the information in the
three items below this item.

If you don't check this box, you may still enter
information about the location of the user's home
directory, which you may have already created or
may create later manually.
"
	:x                      48
	:y                      368
	:width                  244
	:height                 23
	:value-x                171
	:value-y                368
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Create Home Dir:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Yes if checked" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddHomeDirSkelPath_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddHomeDirSkelPath_text)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddExecute_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddExecute_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisOwnerRead_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisOwnerRead_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisOwnerWrite_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisOwnerWrite_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisOwnerExec_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisOwnerExec_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisGroupRead_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisGroupRead_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisGroupWrite_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisGroupWrite_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisGroupExec_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisGroupExec_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisWorldRead_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisWorldRead_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisWorldWrite_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisWorldWrite_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermisWorldExec_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermisWorldExec_setting)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddGroup_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddGroup_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddOwner_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddOwner_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddPermissions_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddPermissions_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddRead_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddRead_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddWorld_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddWorld_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Notify )
		:to                     (AddUser_popup AddWrite_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (AddUser_popup AddCreateHomeDir_setting "Yes if checked")
		:when                   (Deselect )
		:to                     (AddUser_popup AddWrite_msg)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
	)
)
(
	:type                   :text-field
	:name                   AddHomeDirPath_text
	:owner                  AddUser_controls
	:help                   "Path

Specify the full path to the home directory for
this new user account.
"
	:x                      130
	:y                      399
	:width                  265
	:height                 15
	:value-x                171
	:value-y                399
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Path:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddHomeDirServer_text
	:owner                  AddUser_controls
	:help                   "Server

Specify the name of the system where the home
directory exists or will be created for this user
account.
"
	:x                      116
	:y                      422
	:width                  279
	:height                 15
	:value-x                171
	:value-y                422
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Server:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddHomeDirSkelPath_text
	:owner                  AddUser_controls
	:help                   "Skeleton Path

Specify the full path of the directory on the
server system that contains the skeleton files to
be supplied for this user. Typical skeleton files
include \".login\" and similar files.
"
	:x                      67
	:y                      445
	:width                  328
	:height                 15
	:value-x                171
	:value-y                445
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Skeleton Path:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddAutoHomeSetup_setting
	:owner                  AddUser_controls
	:help                   "AutoHome Setup

Check this item if you want an automount entry
for this user's home directory to be set up.
"
	:x                      47
	:y                      468
	:width                  245
	:height                 23
	:value-x                171
	:value-y                468
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "AutoHome Setup:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Yes if checked" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddHomeDirItems_group
	:x                      47
	:y                      368
	:group-type             :column
	:members                (AddCreateHomeDir_setting AddHomeDirPath_text AddHomeDirServer_text AddHomeDirSkelPath_text AddAutoHomeSetup_setting )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       8
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddPermissions_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      77
	:y                      499
	:width                  86
	:height                 13
	:foreground-color       ""
	:label                  "Permissions"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddRead_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      177
	:y                      500
	:width                  33
	:height                 13
	:foreground-color       ""
	:label                  "Read"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddWrite_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      217
	:y                      500
	:width                  36
	:height                 13
	:foreground-color       ""
	:label                  "Write"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddExecute_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      261
	:y                      500
	:width                  52
	:height                 13
	:foreground-color       ""
	:label                  "Execute"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddOwner_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      118
	:y                      520
	:width                  48
	:height                 13
	:foreground-color       ""
	:label                  "Owner:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddGroup_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      122
	:y                      542
	:width                  44
	:height                 13
	:foreground-color       ""
	:label                  "Group:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   AddWorld_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      124
	:y                      565
	:width                  42
	:height                 13
	:foreground-color       ""
	:label                  "World:"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddUserPermisLabels_group
	:x                      77
	:y                      499
	:group-type             nil
	:members                (AddPermissions_msg AddRead_msg AddWrite_msg AddExecute_msg AddOwner_msg AddGroup_msg AddWorld_msg )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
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
	:name                   AddPermisOwnerRead_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      187
	:y                      515
	:width                  34
	:height                 23
	:value-x                187
	:value-y                515
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisOwnerWrite_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      231
	:y                      515
	:width                  34
	:height                 23
	:value-x                231
	:value-y                515
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisOwnerExec_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      275
	:y                      515
	:width                  34
	:height                 23
	:value-x                275
	:value-y                515
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisGroupRead_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      187
	:y                      538
	:width                  34
	:height                 23
	:value-x                187
	:value-y                538
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisGroupWrite_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      231
	:y                      538
	:width                  34
	:height                 23
	:value-x                231
	:value-y                538
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisGroupExec_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      275
	:y                      538
	:width                  34
	:height                 23
	:value-x                275
	:value-y                538
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisWorldRead_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      187
	:y                      561
	:width                  34
	:height                 23
	:value-x                187
	:value-y                561
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisWorldWrite_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      231
	:y                      561
	:width                  34
	:height                 23
	:value-x                231
	:value-y                561
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddPermisWorldExec_setting
	:owner                  AddUser_controls
	:help                   "Permissions

Use these check items to set the permissions on
the home directory.
"
	:x                      275
	:y                      561
	:width                  34
	:height                 23
	:value-x                275
	:value-y                561
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ()
	:choice-label-types     ()
	:choice-colors          ()
	:initial-selections     ()
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddUserCheckBoxes_group
	:x                      187
	:y                      515
	:group-type             :row-column
	:members                (AddPermisOwnerRead_setting AddPermisOwnerWrite_setting AddPermisOwnerExec_setting AddPermisGroupRead_setting AddPermisGroupWrite_setting AddPermisGroupExec_setting AddPermisWorldRead_setting AddPermisWorldWrite_setting AddPermisWorldExec_setting )
	:rows                   3
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       0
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
	:name                   AddPermis_group
	:x                      77
	:y                      499
	:group-type             nil
	:members                (AddUserPermisLabels_group AddUserCheckBoxes_group )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :group
	:name                   AddHomeDir_group
	:x                      10
	:y                      351
	:group-type             nil
	:members                (AddHomeDirectory_msg AddHomeDirItems_group AddPermis_group )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :message
	:name                   AddMiscellaneous_msg
	:owner                  AddUser_controls
	:help                   ""
	:x                      10
	:y                      597
	:width                  114
	:height                 13
	:foreground-color       ""
	:label                  "MISCELLANEOUS"
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   AddMailServer_text
	:owner                  AddUser_controls
	:help                   "Mail Server

Enter the name of the system where this user's
mailbox is located.
"
	:x                      80
	:y                      614
	:width                  313
	:height                 15
	:value-x                169
	:value-y                614
	:value-length           28
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Mail Server:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   AddCredTableSetup_setting
	:owner                  AddUser_controls
	:help                   "Cred. Table Setup

Check this item to setup an NIS+ security entry
for this user.
"
	:x                      38
	:y                      637
	:width                  252
	:height                 23
	:value-x                169
	:value-y                637
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  "Cred. Table Setup:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Yes if checked" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (t )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   AddMiscItems_group
	:x                      38
	:y                      614
	:group-type             :column
	:members                (AddMailServer_text AddCredTableSetup_setting )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       8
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
	:name                   AddMisc_group
	:x                      10
	:y                      597
	:group-type             nil
	:members                (AddMiscellaneous_msg AddMiscItems_group )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :button
	:name                   Add_Add_button
	:owner                  AddUser_controls
	:help                   "Add

Press this button to add the user account using
information supplied in this window.
"
	:x                      133
	:y                      680
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         AddUser_Add_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup Add_Add_button)
		:when                   (Notify )
		:to                     (AddUser_popup Add_Add_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddUser_Add_notify)
		)
	)
)
(
	:type                   :button
	:name                   Add_Reset_button
	:owner                  AddUser_controls
	:help                   "Reset

Press this button to restore the items in the Add
User window to their default values.
"
	:x                      188
	:y                      680
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         AddUser_Reset_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup Add_Reset_button)
		:when                   (Notify )
		:to                     (AddUser_popup Add_Reset_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddUser_Reset_notify)
		)
	)
)
(
	:type                   :button
	:name                   Add_Help_button
	:owner                  AddUser_controls
	:help                   "Help

Press this button to show the Help Handbook
for User Account Manager.
"
	:x                      252
	:y                      680
	:width                  55
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Help..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         AddUser_Help_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (AddUser_popup Add_Help_button)
		:when                   (Notify )
		:to                     (AddUser_popup Add_Help_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddUser_Help_notify)
		)
	)
)
(
	:type                   :group
	:name                   AddButtons_group
	:x                      133
	:y                      680
	:group-type             nil
	:members                (Add_Add_button Add_Reset_button Add_Help_button )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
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
	:type                   :popup-window
	:name                   SetPassword_popup
	:owner                  basewin
	:width                  344
	:height                 164
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager: Set Password"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   SetPassword_controls
	:owner                  SetPassword_popup
	:help                   "Set Password

Enter the new password. The characters you type
echo as asterisks so that the password does not
appear on the screen where others might see it.
Since you can't see it either, you must enter it
twice on the two different lines to be sure that
you typed what you really intended.
"
	:x                      0
	:y                      0
	:width                  344
	:height                 164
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
	:name                   SetPasswordInstructions_msg1
	:owner                  SetPassword_controls
	:help                   ""
	:x                      14
	:y                      12
	:width                  284
	:height                 13
	:foreground-color       ""
	:label                  "Please enter a password on the top line.  Then"
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   SetPasswordInstructions_msg2
	:owner                  SetPassword_controls
	:help                   ""
	:x                      14
	:y                      28
	:width                  300
	:height                 13
	:foreground-color       ""
	:label                  "type it again on the bottom line for verification.  "
	:label-type             :string
	:label-bold             nil
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   SetPasswordInstr_group
	:x                      14
	:y                      12
	:group-type             :column
	:members                (SetPasswordInstructions_msg1 SetPasswordInstructions_msg2 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       3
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
	:name                   password1_text
	:owner                  SetPassword_controls
	:help                   "Password line one

Enter your password on this line. Enter the same
password on the line below. The characters you
type echo as asterisks.
"
	:x                      14
	:y                      63
	:width                  236
	:height                 15
	:value-x                90
	:value-y                63
	:value-length           20
	:stored-length          20
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Password:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         password_text1_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (SetPassword_popup password1_text)
		:when                   (Notify )
		:to                     (SetPassword_popup password1_text)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (password_text1_notify)
		)
	)
)
(
	:type                   :text-field
	:name                   password2_text
	:owner                  SetPassword_controls
	:help                   "Password second line

Enter the same password here that you entered on
the line above.
"
	:x                      90
	:y                      93
	:width                  160
	:height                 15
	:value-x                90
	:value-y                93
	:value-length           20
	:stored-length          20
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  ""
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         password_text2_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (SetPassword_popup password2_text)
		:when                   (Notify )
		:to                     (SetPassword_popup password2_text)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (password_text2_notify)
		)
	)
)
(
	:type                   :group
	:name                   SetPasswordText_group
	:x                      14
	:y                      63
	:group-type             :column
	:members                (password1_text password2_text )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :right-edges
	:horizontal-spacing     10
	:vertical-spacing       15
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
	:name                   password_apply_button
	:owner                  SetPassword_controls
	:help                   "Apply

Press this button when you have entered the
password on both lines.
"
	:x                      87
	:y                      131
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         password_apply_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (SetPassword_popup password_apply_button)
		:when                   (Notify )
		:to                     (SetPassword_popup password_apply_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (password_apply_notify)
		)
	)
)
(
	:type                   :button
	:name                   password_reset_button
	:owner                  SetPassword_controls
	:help                   "Reset

Press this button to clear both lines of the
password so that you can enter the password
again.
"
	:x                      153
	:y                      131
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         password_reset_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (SetPassword_popup password_reset_button)
		:when                   (Notify )
		:to                     (SetPassword_popup password_reset_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (password_reset_notify)
		)
	)
)
(
	:type                   :button
	:name                   password_help_button
	:owner                  SetPassword_controls
	:help                   "Help

Press this button to show the Help Handbook
for User Account Manager.
"
	:x                      217
	:y                      131
	:width                  55
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Help..."
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         password_help_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (SetPassword_popup password_help_button)
		:when                   (Notify )
		:to                     (SetPassword_popup password_help_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (password_help_notify)
		)
	)
)
(
	:type                   :group
	:name                   SetPasswordButtons_group
	:x                      87
	:y                      131
	:group-type             :row
	:members                (password_apply_button password_reset_button password_help_button )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :right-edges
	:horizontal-spacing     13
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
	:type                   :popup-window
	:name                   DeleteUser_popup
	:owner                  basewin
	:width                  320
	:height                 208
	:background-color       ""
	:foreground-color       ""
	:label                  "User Account Manager: Delete User"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   DelUser_controls
	:owner                  DeleteUser_popup
	:help                   "Delete User

This window shows the account that you selected
from the scrolling list and gives you options
about what to do. In addition to deleting the
user account, you may also delete the user's home
directory and its contents, and delete the user's
mailbox. Check these options before you press the
Delete button. If you press Cancel, no action is
taken.
"
	:x                      0
	:y                      0
	:width                  320
	:height                 208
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
	:type                   :text-field
	:name                   DelUserName_text
	:owner                  DelUser_controls
	:help                   "User Name

This shows the name of the account to delete if
you press the Delete button. You cannot change
the name of the account to delete in this window.
To delete a different account, choose that
account from the scrolling list in the main
window and select Delete... from the Edit menu.
"
	:x                      13
	:y                      13
	:width                  166
	:height                 15
	:value-x                99
	:value-y                13
	:value-length           10
	:stored-length          10
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          ""
	:initial-state          :active
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   DelUserID_text
	:owner                  DelUser_controls
	:help                   "User ID

This shows the ID number of the account to delete
if you press the Delete button. You cannot change
the ID of the account to delete in this window.
To delete a different account, choose that
account from the scrolling list in the main
window and select Delete... from the Edit menu.
"
	:x                      37
	:y                      36
	:width                  142
	:height                 15
	:value-x                99
	:value-y                36
	:value-length           10
	:stored-length          10
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "User ID:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          ""
	:initial-state          :active
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   DelUserComment_text
	:owner                  DelUser_controls
	:help                   "Comment

This shows the comment information for the
account to delete if you press the Delete button.
You cannot change the account to delete in this
window. To delete a different account, choose
that account from the scrolling list in the main
window and select Delete... from the Edit menu.
"
	:x                      23
	:y                      59
	:width                  276
	:height                 15
	:value-x                99
	:value-y                59
	:value-length           25
	:stored-length          25
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Comment:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          ""
	:initial-state          :active
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   DelUserText_group
	:x                      13
	:y                      13
	:group-type             :column
	:members                (DelUserName_text DelUserID_text DelUserComment_text )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
	:column-alignment       :labels
	:horizontal-spacing     10
	:vertical-spacing       8
	:anchor-object          DelUser_controls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   DelUserDelHomeDir_setting
	:owner                  DelUser_controls
	:help                   "Delete home directory

Check this box to delete the user's home
directory when the user's account is deleted.
Checking this box has no effect until the Delete
button is pressed.
"
	:x                      24
	:y                      100
	:width                  271
	:height                 23
	:value-x                24
	:value-y                100
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Delete home directory and its contents" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   DelUserDelMailbox_setting
	:owner                  DelUser_controls
	:help                   "Delete mailbox

Check this box to delete the user's mailbox when
the user's account is deleted.  Checking this box
has no effect until the Delete button is
pressed.
"
	:x                      24
	:y                      123
	:width                  228
	:height                 23
	:value-x                24
	:value-y                123
	:rows                   0
	:columns                1
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :check
	:selection-required     t
	:label                  ""
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Delete mailbox and its contents" )
	:choice-label-types     (:string )
	:choice-colors          ("" )
	:initial-selections     (nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   DelUserDelOtherStuff_group
	:x                      21
	:y                      100
	:group-type             :column
	:members                (DelUserDelHomeDir_setting DelUserDelMailbox_setting )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       0
	:anchor-object          DelUserText_group
	:anchor-point           :south
	:reference-point        :north
	:horizontal-offset      0
	:vertical-offset        26
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   Delete_Delete_button
	:owner                  DelUser_controls
	:help                   "Delete

Press this button to delete the account shown.
"
	:x                      88
	:y                      172
	:width                  57
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Delete"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         DelUserDelete_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (DeleteUser_popup Delete_Delete_button)
		:when                   (Notify )
		:to                     (DeleteUser_popup Delete_Delete_button)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (DelUserDelete_notify)
		)
	)
)
(
	:type                   :button
	:name                   Delete_Cancel_button
	:owner                  DelUser_controls
	:help                   "Cancel

Press this button to be cancel the delete
operation.  You can also just pull out the
push-pin on the window to cancel the delete.
"
	:x                      171
	:y                      172
	:width                  59
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Cancel"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   DelUserButtons_group
	:x                      85
	:y                      172
	:group-type             :row
	:members                (Delete_Delete_button Delete_Cancel_button )
	:rows                   1
	:row-alignment          :horizontal-centers
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     26
	:vertical-spacing       10
	:anchor-object          DelUserDelOtherStuff_group
	:anchor-point           :south
	:reference-point        :north
	:horizontal-offset      0
	:vertical-offset        26
	:user-data              ()
	:actions                ()
)
)
