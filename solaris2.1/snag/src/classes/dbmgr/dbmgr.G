;GIL-3
(
(
	:type                   :menu
	:name                   FileMenu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Load Database File...." "Write Text File..." )
	:menu-item-label-types  (:string :string )
	:menu-item-states       (:active :active )
	:menu-item-defaults     (nil nil )
	:initial-selections     (nil nil )
	:menu-item-handlers     (nil WriteTextFileMenu_notify )
	:menu-item-menus        (nil nil )
	:menu-item-colors       ("" "" )
	:pinnable               nil
	:user-data              ()
	:actions                (
		(
		:from                   (FileMenu "Write Text File...")
		:when                   (Notify )
		:to                     (FileMenu "Write Text File...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (WriteTextFileMenu_notify)
		)
		(
		:from                   (FileMenu "Load Database File....")
		:when                   (Notify )
		:to                     (LoadPopup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :menu
	:name                   ViewMenu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Show All Entries" "Show Entries that Match..." "" "List by XXX" "" "Find..." )
	:menu-item-label-types  (:string :string :string :string :string :string )
	:menu-item-states       (:active :active :active :active :active :active )
	:menu-item-defaults     (nil nil nil nil nil nil )
	:initial-selections     (nil nil nil nil nil nil )
	:menu-item-handlers     (ShowAllMenu_notify nil nil ListByFieldMenu_notify nil nil )
	:menu-item-menus        (nil nil nil nil nil nil )
	:menu-item-colors       ("" "" "" "" "" "" )
	:pinnable               nil
	:user-data              ()
	:actions                (
		(
		:from                   (ViewMenu "Show All Entries")
		:when                   (Notify )
		:to                     (ViewMenu "Show All Entries")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ShowAllMenu_notify)
		)
		(
		:from                   (ViewMenu "List by XXX")
		:when                   (Notify )
		:to                     (ViewMenu "List by XXX")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ListByFieldMenu_notify)
		)
		(
		:from                   (ViewMenu "Show Entries that Match...")
		:when                   (Notify )
		:to                     (ShowMatchPopup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
		(
		:from                   (ViewMenu "Find...")
		:when                   (Notify )
		:to                     (FindPopup)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :menu
	:name                   EditMenu
	:help                   ""
	:columns                1
	:menu-type              :command
	:menu-handler           nil
	:menu-title             ""
	:menu-item-labels       ("Add Entry..." "Modify Entry..." "Delete Entry" )
	:menu-item-label-types  (:string :string :string )
	:menu-item-states       (:active :active :active )
	:menu-item-defaults     (nil nil nil )
	:initial-selections     (nil nil nil )
	:menu-item-handlers     (AddMenu_notify ModifyMenu_notify DeleteMenu_notify )
	:menu-item-menus        (nil nil nil )
	:menu-item-colors       ("" "" "" )
	:pinnable               t
	:user-data              ()
	:actions                (
		(
		:from                   (EditMenu "Add Entry...")
		:when                   (Notify )
		:to                     (EditMenu "Add Entry...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (AddMenu_notify)
		)
		(
		:from                   (EditMenu "Modify Entry...")
		:when                   (Notify )
		:to                     (EditMenu "Modify Entry...")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ModifyMenu_notify)
		)
		(
		:from                   (EditMenu "Delete Entry")
		:when                   (Notify )
		:to                     (EditMenu "Delete Entry")
		:function_type          CallFunction
		:arg_type               ()
		:action                 (DeleteMenu_notify)
		)
	)
)
(
	:type                   :base-window
	:name                   Basewin
	:owner                  nil
	:width                  394
	:height                 275
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager - XXX Database"
	:label-type             :string
	:initial-state          :open
	:show-footer            t
	:resizable              t
	:icon-file              "dbmgr_base_mono.icon"
	:icon-label             ""
	:icon-mask-file         "dbmgr_base_mask.icon"
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (Basewin)
		:when                   (Resize )
		:to                     (Basewin)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (BasewinResize_notify)
		)
	)
)
(
	:type                   :control-area
	:name                   BasewinControls
	:owner                  Basewin
	:help                   "Database Manager

This window displays a summary of the contents of
the current database.  Several actions are
available from the menu buttons at the top. You
can also double-click on a list item to modify or
view all the data for that item.
"
	:x                      0
	:y                      0
	:width                  394
	:height                 275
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
	:name                   BaseIconMsg
	:owner                  BasewinControls
	:help                   "This is just a little picture to remind you that
you are in the Database Manager window.
"
	:x                      349
	:y                      6
	:width                  32
	:height                 32
	:foreground-color       ""
	:label                  "dbmgr_winpic.icon"
	:label-type             :glyph
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   BasewinIconGroup
	:x                      349
	:y                      6
	:group-type             nil
	:members                (BaseIconMsg )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          BasewinControls
	:anchor-point           :north-east
	:reference-point        :north-east
	:horizontal-offset      -13
	:vertical-offset        6
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   BasewinFileButton
	:owner                  BasewinControls
	:help                   "File Button - displays a submenu with two 
 commands:

 Load Database File...

   Use this command to load a different 
   database into the Base window.  It opens 
   a window that lists all the databases that 
   you can work on.  This is the Load Database
   window, which also appears when you first 
   open the Database Manager.

   In the window, select a database and press
   the Load button; or double-click over the
   database.  The new database is loaded into
   the Base Window.

 Write Text File...

   Use this command to write the entire contents
   of the database into a text file.  It opens
   a window that prompts for a filename.  Enter
   the filename and either press Return or select
   the Write button.  The text file will have the
   same format as a local /etc file.  
"
	:x                      13
	:y                      13
	:width                  54
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "File"
	:label-type             :string
	:initial-state          :active
	:menu                   FileMenu
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   BasewinViewButton
	:owner                  BasewinControls
	:help                   "View Button - displays a submenu with four or more
 commands that you can use to specify which 
 entries you want to display:

 Show All Entries

   Use this command to display all entries in the 
   database.

 Show Entries that Match...
    
   Use this command to display only the entries
   that match a particular search string.  It
   opens a window that prompts you for the search
   string.  Supply the search string and press the
   Apply button.  (The Reset button erases the 
   search string.)

 List by <column>
   
   Use any of these commands to sort the entries
   in the database according to the alphanumeric 
   order of the entries in <column>.  

 Find...
   
   Use this command to select a particular entry.
   It opens a window that prompts for the a search
   string.  Fill in a search string and press the
   Find button.
"
	:x                      80
	:y                      13
	:width                  62
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "View"
	:label-type             :string
	:initial-state          :active
	:menu                   ViewMenu
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   BasewinEditButton
	:owner                  BasewinControls
	:help                   "Edit Button - displays a submenu with three 
 commands that you can use to edit the contents
 of the database:

 Add Entry...

   Use this command to add an entry to the
   database.  It opens a window that prompts for
   the fields of the entry.  Fill in the fields
   (advance through the fields by pressing the
   TAB key) and press the Add Button.  (The Reset
   button erases the fields that have not yet 
   been added.)

 Modify Entry...
  
   Use this command to modify an entry in the  
   database.  It opens a window that displays the
   current fields of the entry.  Edit the fields
   and press the Modify Button. For the NIS
   naming service, this choice will be
   \"View Entry...\" since you cannot modify NIS
   database entries.

 Delete Entry...

   Use this command to delete the selected entry
   from the database.  It opens a confirmation
   window.  Select Cancel to cancel the operation
   or Delete to delete the entry.
"
	:x                      155
	:y                      13
	:width                  56
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Edit"
	:label-type             :string
	:initial-state          :active
	:menu                   EditMenu
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   BasewinButtonsGroup
	:x                      13
	:y                      13
	:group-type             :row
	:members                (BasewinFileButton BasewinViewButton BasewinEditButton )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     13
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
	:type                   :button
	:name                   BasewinHelpButton
	:owner                  BasewinControls
	:help                   "Help Button - accesses online help handbook"
	:x                      237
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
	:notify-handler         BasewinHelpButton_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (Basewin BasewinHelpButton)
		:when                   (Notify )
		:to                     (Basewin BasewinHelpButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (BasewinHelpButton_notify)
		)
	)
)
(
	:type                   :group
	:name                   BasewinHelpGroup
	:x                      237
	:y                      13
	:group-type             :row
	:members                (BasewinHelpButton )
	:rows                   1
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :vertical-centers
	:horizontal-spacing     13
	:vertical-spacing       10
	:anchor-object          BasewinButtonsGroup
	:anchor-point           :east
	:reference-point        :west
	:horizontal-offset      26
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :scrolling-list
	:name                   DbContentsList
	:owner                  BasewinControls
	:help                   "This list summarizes the contents of the database
selected in the Load Database window.  To display
more entries, or to widen the fields, resize the
entire Base Window.  To examine all fields of a
particular entry, choose Edit -> Modify or
double-click on the entry.

To display the contents of a different database,
select File -> Load Database File.  
"
	:x                      13
	:y                      45
	:width                  350
	:height                 217
	:value-x                13
	:value-y                62
	:rows                   10
	:foreground-color       ""
	:label                  "   Field1Name     Field2Name"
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
	:notify-handler         DbContentsList_Notify
	:event-handler          nil
	:initial-list-values    ("12345678901234567890123456789012345678901234567890" "okemo              129.145.43.105         Patti Russo" "moonbase         129.145.43.106         Hagan Heller" "godot                129.145.43.107         David Rivers" "phaedrus          129.145.43.108         Eric Bergman" "yarra                 129.145.43.109        Kate Ehrlich" "boxboro            129.145.43.101         Harry Hersh" "twinkie             129.145.43.106         Amy O'Connor" "alaska               129.144.43.106         Mary Lautman" "cranberry          129.143.43.102         Susan Knapp" "tigger                129.145.44.106         Paul Sawyer" )
	:initial-list-glyphs    ("" "" "" "" "" "" "" "" "" "" "" )
	:initial-selections     (t nil nil nil nil nil nil nil nil nil nil )
	:user-data              ()
	:actions                (
		(
		:from                   (Basewin DbContentsList)
		:when                   (Notify )
		:to                     (Basewin DbContentsList)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (DbContentsList_Notify)
		)
	)
)
(
	:type                   :group
	:name                   DbContentsListGroup
	:x                      13
	:y                      45
	:group-type             nil
	:members                (DbContentsList )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          nil
	:anchor-point           :south-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   LoadPopup
	:owner                  Basewin
	:width                  385
	:height                 370
	:background-color       ""
	:foreground-color       ""
	:label                  "Load Database"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           LoadPopupDone_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (LoadPopup)
		:when                   (Done )
		:to                     (LoadPopup)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (LoadPopupDone_notify)
		)
		(
		:from                   (LoadPopup)
		:when                   (Resize )
		:to                     (LoadPopup)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (LoadwinResize_notify)
		)
	)
)
(
	:type                   :control-area
	:name                   LoadControls
	:owner                  LoadPopup
	:help                   "Load Database

This window shows the available databases and
naming services. Select a naming service, select
a database, then press Load. You can also double-
click a database in the scrolling list to load
that database.
"
	:x                      0
	:y                      0
	:width                  385
	:height                 370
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
	:type                   :scrolling-list
	:name                   DBNamesList
	:owner                  LoadControls
	:help                   "Databases:

This list displays the types of databases you can 
work on with the Database Manager.  To view the
contents of a database, choose a naming service
and enter the domainname (if not already present).
Then either double-click on a database type or
select it and press the Load button.  The contents
of the database appear in the Base Window.
"
	:x                      13
	:y                      13
	:width                  340
	:height                 181
	:value-x                13
	:value-y                30
	:rows                   8
	:foreground-color       ""
	:label                  "Databases:"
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
	:notify-handler         DBNamesList_notify
	:event-handler          nil
	:initial-list-values    ("12345678901234567890123456789012345678901234567890" "Auto_home " "Bootparams" "Ethers" "Group" "Hosts" "Netgroup" "Netmasks" "Networks" "Passwd" "Protocols" "Rpc" "Services" "Timezone" )
	:initial-list-glyphs    ("" "" "" "" "" "" "" "" "" "" "" "" "" "" )
	:initial-selections     (nil t nil nil nil nil nil nil nil nil nil nil nil nil )
	:user-data              ()
	:actions                (
		(
		:from                   (LoadPopup DBNamesList)
		:when                   (Notify )
		:to                     (LoadPopup DBNamesList)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (DBNamesList_notify)
		)
	)
)
(
	:type                   :message
	:name                   NameServiceLabelMsg
	:owner                  LoadControls
	:help                   "Naming Service:

Select the naming service whose databases you
want to work on.  If you select NIS+, your
domain appears in the Domain Name field.  You
can enter the name of a different domain.  If
you select NIS, the domain name also appears
in the Domain Name field, but you cannot change
it.  If you select None, the Database Manager
will use the local /etc files of the workstation
named in the adjacent field.

To view the contents of a database, be sure one
is selected and press the Load button.
"
	:x                      13
	:y                      207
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
	:type                   :group
	:name                   NameServiceLabelGroup
	:x                      13
	:y                      207
	:group-type             nil
	:members                (NameServiceLabelMsg )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          DBNamesList
	:anchor-point           :south-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   NameServiceSetting
	:owner                  LoadControls
	:help                   "Naming Service:

Select the naming service whose databases you
want to work on.  If you select NIS+, your
domain appears in the Domain Name field.  You
can enter the name of a different domain.  If
you select NIS, the domain name also appears
in the Domain Name field, but you cannot change
it.  If you select None, the Database Manager
will use the local /etc files of the workstation
named in the adjacent field.

To view the contents of a database, be sure one
is selected and press the Load button.
"
	:x                      13
	:y                      229
	:width                  47
	:height                 69
	:value-x                13
	:value-y                229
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
	:initial-selections     (t nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                (
		(
		:from                   (LoadPopup NameServiceSetting "NIS+")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceNispDomainText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "NIS")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceNispDomainText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "None")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceNispDomainText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "NIS+")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceNisDomainText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "NIS")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceNisDomainText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "None")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceNisDomainText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "NIS+")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceEtcHostText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "NIS")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceEtcHostText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Disable)
		)
		(
		:from                   (LoadPopup NameServiceSetting "None")
		:when                   (Notify )
		:to                     (LoadPopup NameServiceEtcHostText)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Enable)
		)
	)
)
(
	:type                   :group
	:name                   NameServiceSetGroup
	:x                      13
	:y                      229
	:group-type             nil
	:members                (NameServiceSetting )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          NameServiceLabelGroup
	:anchor-point           :south-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        9
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   NameServiceNispDomainText
	:owner                  LoadControls
	:help                   "Domain Name:

This field identifies the NIS+ domain whose
databases the Database Manager will display.
It is active only when the NIS+ setting to
its left is activated.  To change the domain, 
edit the field. The change takes effect when you
press the Load button.
"
	:x                      71
	:y                      235
	:width                  291
	:height                 15
	:value-x                178
	:value-y                235
	:value-length           23
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Domain Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          "snaglab.east.Sun.COM"
	:initial-state          :active
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   NameServiceNisDomainText
	:owner                  LoadControls
	:help                   "Domain Name:

This field identifies the NIS domain whose 
databases the Database Manager will display. It
is active only when the NIS setting to its left
is activated. Since NIS has only one domain, 
you cannot change the value of this field.
"
	:x                      71
	:y                      256
	:width                  299
	:height                 15
	:value-x                178
	:value-y                256
	:value-length           24
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Domain Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       nil
	:initial-value          "snaglab.East.Sun.COM"
	:initial-state          :inactive
	:read-only              t
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   NameServiceEtcHostText
	:owner                  LoadControls
	:help                   "Use /etc files on host:

This field identifies the workstation whose
/etc files the Database Manager will display.  It
is active only when the None setting to its left
is activated.  To change the workstation, edit
the field.  The change takes effect when you 
press the Load button.
"
	:x                      71
	:y                      277
	:width                  295
	:height                 15
	:value-x                230
	:value-y                277
	:value-length           17
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Use /etc files on host:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          "avatar"
	:initial-state          :inactive
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   NameServiceTextGroup
	:x                      71
	:y                      235
	:group-type             :column
	:members                (NameServiceNispDomainText NameServiceNisDomainText NameServiceEtcHostText )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       6
	:anchor-object          NameServiceSetting
	:anchor-point           :east
	:reference-point        :west
	:horizontal-offset      11
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   LoadwinLoadButton
	:owner                  LoadControls
	:help                   "Load

This button loads the contents of the selected
database from the activated naming service into
the Base Window.  The Base Window can hold only
one database at a time.  To view multiple 
databases, open multiple copies of the Database
Manager.
"
	:x                      182
	:y                      322
	:width                  46
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Load"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (LoadPopup LoadwinLoadButton)
		:when                   (Notify )
		:to                     (Basewin)
		:function_type          :user_defined
		:arg_type               ()
		:action                 (Show)
		)
	)
)
(
	:type                   :group
	:name                   NameServiceButtonGroup
	:x                      182
	:y                      322
	:group-type             nil
	:members                (LoadwinLoadButton )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          NameServiceTextGroup
	:anchor-point           :south
	:reference-point        :north
	:horizontal-offset      -15
	:vertical-offset        30
	:user-data              ()
	:actions                ()
)
(
	:type                   :message
	:name                   NullMsg
	:owner                  LoadControls
	:help                   ""
	:x                      195
	:y                      346
	:width                  20
	:height                 13
	:foreground-color       ""
	:label                  "     "
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   NullMsgGroup
	:x                      195
	:y                      346
	:group-type             nil
	:members                (NullMsg )
	:rows                   0
	:row-alignment          :top-edges
	:columns                0
	:column-alignment       :left-edges
	:horizontal-spacing     10
	:vertical-spacing       10
	:anchor-object          NameServiceButtonGroup
	:anchor-point           :south
	:reference-point        :north
	:horizontal-offset      0
	:vertical-offset        5
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   ShowMatchPopup
	:owner                  Basewin
	:width                  362
	:height                 87
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Show Entries that Match"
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
	:name                   ShowMatchControls
	:owner                  ShowMatchPopup
	:help                   "Show Entries that Match

Use this window to enter a search string for 
database entries.  The Base Window displays only
the entries that match the search string.  You
can use any printing character in the string. 
The * character matches any number of characters.
The ? character matches any single character.
Press the Apply button to start the search.  
Press the Cancel button to erase the string.
Note that all fields of the database are
searched, not just those fields that are shown
in the list.
"
	:x                      0
	:y                      0
	:width                  362
	:height                 87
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
	:name                   ShowMatchText
	:owner                  ShowMatchControls
	:help                   "Show Entries that Match

Use this window to enter a search string for 
database entries.  The Base Window displays only
the entries that match the search string.  You
can use any printing character in the string. 
The * character matches any number of characters.
The ? character matches any single character.
Press the Apply button to start the search.  
Press the Cancel button to erase the string.
Note that all fields of the database are
searched, not just those fields that are shown
in the list.
"
	:x                      13
	:y                      13
	:width                  336
	:height                 15
	:value-x                189
	:value-y                13
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Show Entries that Match:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         ShowMatchText_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ShowMatchPopup ShowMatchText)
		:when                   (Notify )
		:to                     (ShowMatchPopup ShowMatchText)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ShowMatchText_notify)
		)
	)
)
(
	:type                   :button
	:name                   ShowMatchApplyButton
	:owner                  ShowMatchControls
	:help                   "Apply

This button begins the search for all entries
in the database that match the search string.
"
	:x                      123
	:y                      54
	:width                  53
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Apply"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ShowMatchApply_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ShowMatchPopup ShowMatchApplyButton)
		:when                   (Notify )
		:to                     (ShowMatchPopup ShowMatchApplyButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ShowMatchApply_notify)
		)
	)
)
(
	:type                   :button
	:name                   ShowMatchResetButton
	:owner                  ShowMatchControls
	:help                   "Reset

This button erases the search string.
"
	:x                      189
	:y                      54
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         ShowMatchResetButton_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (ShowMatchPopup ShowMatchResetButton)
		:when                   (Notify )
		:to                     (ShowMatchPopup ShowMatchResetButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (ShowMatchResetButton_notify)
		)
	)
)
(
	:type                   :group
	:name                   ShowMatchButtonsGroup
	:x                      123
	:y                      54
	:group-type             :row
	:members                (ShowMatchApplyButton ShowMatchResetButton )
	:rows                   1
	:row-alignment          :bottom-edges
	:columns                0
	:column-alignment       :vertical-centers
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
	:name                   ShowMatchGroup
	:x                      13
	:y                      13
	:group-type             :column
	:members                (ShowMatchText ShowMatchButtonsGroup )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          ShowMatchControls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   FindPopup
	:owner                  Basewin
	:width                  329
	:height                 87
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Find"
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
	:name                   FindControls
	:owner                  FindPopup
	:help                   "Find

Enter a search string.  
The * character finds any number of characters.
The ? character finds any single character.
When finished, press the Find button.
The first entry that matches your search string
will be selected. Searching begins with the entry
following your currently selected entry, so you
can continue to press the Find button to search
for other entries that match.
"
	:x                      0
	:y                      0
	:width                  329
	:height                 87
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
	:name                   FindWinSearchText
	:owner                  FindControls
	:help                   "Search For

Enter a search string.  
The * character finds any number of characters.
The ? character finds any single character.
When finished, press the Find button.
The first entry that matches your search string
will be selected. Searching begins with the entry
following your currently selected entry, so you
can continue to press the Find button to search
for other entries that match.
"
	:x                      13
	:y                      13
	:width                  298
	:height                 15
	:value-x                95
	:value-y                13
	:value-length           27
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Search For:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         SearchForText_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (FindPopup FindWinSearchText)
		:when                   (Notify )
		:to                     (FindPopup FindWinSearchText)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (SearchForText_notify)
		)
	)
)
(
	:type                   :button
	:name                   FindWinFindButton
	:owner                  FindControls
	:help                   "Find Button

Press the button when you have finished entering
a search string in the field above. The first
entry that matches your search string will be
selected. Searching begins with the entry
following your currently selected entry, so you
can continue to press the Find button to search
for other entries that match.
"
	:x                      140
	:y                      54
	:width                  45
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Find"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         FindwinFindButton_notify
	:event-handler          nil
	:user-data              ()
	:actions                (
		(
		:from                   (FindPopup FindWinFindButton)
		:when                   (Notify )
		:to                     (FindPopup FindWinFindButton)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (FindwinFindButton_notify)
		)
	)
)
(
	:type                   :group
	:name                   FindGroup
	:x                      13
	:y                      13
	:group-type             :column
	:members                (FindWinSearchText FindWinFindButton )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          FindControls
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
)
