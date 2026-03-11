;GIL-3
(
(
	:type                   :popup-window
	:name                   pop_autohome
	:owner                  nil
	:width                  347
	:height                 114
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls1
	:owner                  pop_autohome
	:help                   ""
	:x                      0
	:y                      0
	:width                  347
	:height                 114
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
	:name                   textfield1
	:owner                  controls1
	:help                   ""
	:x                      13
	:y                      13
	:width                  206
	:height                 15
	:value-x                99
	:value-y                13
	:value-length           15
	:stored-length          80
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
	:name                   textfield2
	:owner                  controls1
	:help                   ""
	:x                      58
	:y                      41
	:width                  281
	:height                 15
	:value-x                99
	:value-y                41
	:value-length           30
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
	:type                   :group
	:name                   group1
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield1 textfield2 )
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
	:name                   but_add
	:owner                  controls1
	:help                   ""
	:x                      123
	:y                      82
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   but_reset
	:owner                  controls1
	:help                   ""
	:x                      178
	:y                      82
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group2
	:x                      123
	:y                      82
	:group-type             :row
	:members                (but_add but_reset )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group3
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group1 group2 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls1
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_bootparams
	:owner                  nil
	:width                  338
	:height                 107
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls2
	:owner                  pop_bootparams
	:help                   ""
	:x                      0
	:y                      0
	:width                  338
	:height                 107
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
	:name                   textfield3
	:owner                  controls2
	:help                   ""
	:x                      26
	:y                      13
	:width                  285
	:height                 15
	:value-x                111
	:value-y                13
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Host Name:"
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
	:name                   textfield4
	:owner                  controls2
	:help                   ""
	:x                      13
	:y                      41
	:width                  298
	:height                 15
	:value-x                111
	:value-y                41
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "File Systems:"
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
	:name                   group4
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield3 textfield4 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   but_add1
	:owner                  controls2
	:help                   ""
	:x                      109
	:y                      82
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   but_reset1
	:owner                  controls2
	:help                   ""
	:x                      164
	:y                      82
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group5
	:x                      109
	:y                      82
	:group-type             :row
	:members                (but_add1 but_reset1 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group6
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group4 group5 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls2
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_ethers
	:owner                  nil
	:width                  392
	:height                 140
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls3
	:owner                  pop_ethers
	:help                   ""
	:x                      0
	:y                      0
	:width                  392
	:height                 140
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
	:name                   textfield5
	:owner                  controls3
	:help                   ""
	:x                      56
	:y                      13
	:width                  325
	:height                 15
	:value-x                141
	:value-y                13
	:value-length           30
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Host Name:"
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
	:name                   textfield6
	:owner                  controls3
	:help                   ""
	:x                      13
	:y                      41
	:width                  288
	:height                 15
	:value-x                141
	:value-y                41
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Ethernet Address:"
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
	:name                   textfield7
	:owner                  controls3
	:help                   ""
	:x                      65
	:y                      69
	:width                  316
	:height                 15
	:value-x                141
	:value-y                69
	:value-length           30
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
	:name                   group7
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield5 textfield6 textfield7 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button1
	:owner                  controls3
	:help                   ""
	:x                      144
	:y                      110
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button2
	:owner                  controls3
	:help                   ""
	:x                      199
	:y                      110
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group8
	:x                      144
	:y                      110
	:group-type             :row
	:members                (button1 button2 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group9
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group7 group8 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls3
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_group
	:owner                  nil
	:width                  328
	:height                 144
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls4
	:owner                  pop_group
	:help                   ""
	:x                      0
	:y                      0
	:width                  328
	:height                 144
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
	:name                   textfield8
	:owner                  controls4
	:help                   ""
	:x                      23
	:y                      13
	:width                  175
	:height                 15
	:value-x                118
	:value-y                13
	:value-length           10
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Group Name:"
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
	:name                   textfield9
	:owner                  controls4
	:help                   ""
	:x                      47
	:y                      41
	:width                  151
	:height                 15
	:value-x                118
	:value-y                41
	:value-length           10
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Group ID:"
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
	:name                   textfield10
	:owner                  controls4
	:help                   ""
	:x                      13
	:y                      69
	:width                  305
	:height                 15
	:value-x                118
	:value-y                69
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Members List:"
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
	:name                   group10
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield8 textfield9 textfield10 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button3
	:owner                  controls4
	:help                   ""
	:x                      112
	:y                      110
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button4
	:owner                  controls4
	:help                   ""
	:x                      167
	:y                      110
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group11
	:x                      112
	:y                      110
	:group-type             :row
	:members                (button3 button4 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group12
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group10 group11 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls4
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_netgroup
	:owner                  nil
	:width                  336
	:height                 113
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls5
	:owner                  pop_netgroup
	:help                   ""
	:x                      0
	:y                      0
	:width                  336
	:height                 113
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
	:name                   textfield11
	:owner                  controls5
	:help                   ""
	:x                      39
	:y                      13
	:width                  239
	:height                 15
	:value-x                118
	:value-y                13
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Net Group:"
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
	:name                   textfield12
	:owner                  controls5
	:help                   ""
	:x                      13
	:y                      41
	:width                  305
	:height                 15
	:value-x                118
	:value-y                41
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Members List:"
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
	:name                   group13
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield11 textfield12 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button5
	:owner                  controls5
	:help                   ""
	:x                      112
	:y                      82
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button6
	:owner                  controls5
	:help                   ""
	:x                      167
	:y                      82
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group14
	:x                      112
	:y                      82
	:group-type             :row
	:members                (button5 button6 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group15
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group13 group14 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls5
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_netmasks
	:owner                  nil
	:width                  348
	:height                 138
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls6
	:owner                  pop_netmasks
	:help                   ""
	:x                      0
	:y                      0
	:width                  348
	:height                 138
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
	:name                   textfield13
	:owner                  controls6
	:help                   ""
	:x                      13
	:y                      13
	:width                  283
	:height                 15
	:value-x                136
	:value-y                13
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Network Number"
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
	:name                   textfield14
	:owner                  controls6
	:help                   ""
	:x                      37
	:y                      41
	:width                  259
	:height                 15
	:value-x                136
	:value-y                41
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Subnet Mask:"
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
	:name                   textfield15
	:owner                  controls6
	:help                   ""
	:x                      60
	:y                      69
	:width                  276
	:height                 15
	:value-x                136
	:value-y                69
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
	:name                   group16
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield13 textfield14 textfield15 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button7
	:owner                  controls6
	:help                   ""
	:x                      121
	:y                      110
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button8
	:owner                  controls6
	:help                   ""
	:x                      176
	:y                      110
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group17
	:x                      121
	:y                      110
	:group-type             :row
	:members                (button7 button8 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group18
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group16 group17 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls6
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_networks
	:owner                  nil
	:width                  319
	:height                 165
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls7
	:owner                  pop_networks
	:help                   ""
	:x                      0
	:y                      0
	:width                  319
	:height                 165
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
	:name                   textfield16
	:owner                  controls7
	:help                   ""
	:x                      29
	:y                      13
	:width                  237
	:height                 15
	:value-x                106
	:value-y                13
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Net Name:"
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
	:name                   textfield17
	:owner                  controls7
	:help                   ""
	:x                      13
	:y                      41
	:width                  213
	:height                 15
	:value-x                106
	:value-y                41
	:value-length           15
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Net Number:"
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
	:name                   textfield18
	:owner                  controls7
	:help                   ""
	:x                      44
	:y                      69
	:width                  262
	:height                 15
	:value-x                106
	:value-y                69
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Aliases:"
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
	:name                   textfield19
	:owner                  controls7
	:help                   ""
	:x                      30
	:y                      97
	:width                  276
	:height                 15
	:value-x                106
	:value-y                97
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
	:name                   group20
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield16 textfield17 textfield18 textfield19 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button9
	:owner                  controls7
	:help                   ""
	:x                      106
	:y                      138
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button10
	:owner                  controls7
	:help                   ""
	:x                      161
	:y                      138
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group19
	:x                      106
	:y                      138
	:group-type             :row
	:members                (button9 button10 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group21
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group20 group19 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls7
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_passwd
	:owner                  nil
	:width                  364
	:height                 424
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls8
	:owner                  pop_passwd
	:help                   ""
	:x                      0
	:y                      0
	:width                  364
	:height                 424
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
	:name                   textfield20
	:owner                  controls8
	:help                   ""
	:x                      86
	:y                      13
	:width                  102
	:height                 15
	:value-x                148
	:value-y                13
	:value-length           5
	:stored-length          80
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
	:name                   textfield21
	:owner                  controls8
	:help                   ""
	:x                      62
	:y                      41
	:width                  150
	:height                 15
	:value-x                148
	:value-y                41
	:value-length           8
	:stored-length          80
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
	:type                   :setting
	:name                   setting1
	:owner                  controls8
	:help                   ""
	:x                      25
	:y                      69
	:width                  302
	:height                 23
	:value-x                148
	:value-y                69
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Password Status:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:choices                ("Paul, see me about this" "Choice" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:choice-defaults        (nil nil )
	:initial-selections     (nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   textfield22
	:owner                  controls8
	:help                   ""
	:x                      72
	:y                      105
	:width                  276
	:height                 15
	:value-x                148
	:value-y                105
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
	:type                   :text-field
	:name                   textfield23
	:owner                  controls8
	:help                   ""
	:x                      64
	:y                      133
	:width                  284
	:height                 15
	:value-x                148
	:value-y                133
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Home Path:"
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
	:name                   textfield24
	:owner                  controls8
	:help                   ""
	:x                      102
	:y                      161
	:width                  246
	:height                 15
	:value-x                148
	:value-y                161
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Shell:"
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
	:name                   textfield30
	:owner                  controls8
	:help                   ""
	:x                      77
	:y                      189
	:width                  135
	:height                 15
	:value-x                148
	:value-y                189
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Group ID:"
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
	:name                   textfield31
	:owner                  controls8
	:help                   ""
	:x                      33
	:y                      217
	:width                  179
	:height                 15
	:value-x                148
	:value-y                217
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Max Days Valid:"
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
	:name                   textfield25
	:owner                  controls8
	:help                   ""
	:x                      42
	:y                      245
	:width                  170
	:height                 15
	:value-x                148
	:value-y                245
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Days Warning:"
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
	:name                   textfield26
	:owner                  controls8
	:help                   ""
	:x                      41
	:y                      273
	:width                  171
	:height                 15
	:value-x                148
	:value-y                273
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Last Mod Date:"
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
	:name                   textfield27
	:owner                  controls8
	:help                   ""
	:x                      32
	:y                      301
	:width                  196
	:height                 15
	:value-x                148
	:value-y                301
	:value-length           10
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Expiration Date:"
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
	:name                   textfield29
	:owner                  controls8
	:help                   ""
	:x                      14
	:y                      329
	:width                  198
	:height                 15
	:value-x                148
	:value-y                329
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Min Inactive Days:"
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
	:name                   textfield28
	:owner                  controls8
	:help                   ""
	:x                      13
	:y                      357
	:width                  199
	:height                 15
	:value-x                148
	:value-y                357
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Max Inactive Days:"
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
	:name                   group22
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield20 textfield21 setting1 textfield22 textfield23 textfield24 textfield30 textfield31 textfield25 textfield26 textfield27 textfield29 textfield28 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button11
	:owner                  controls8
	:help                   ""
	:x                      127
	:y                      398
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button12
	:owner                  controls8
	:help                   ""
	:x                      182
	:y                      398
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group23
	:x                      127
	:y                      398
	:group-type             :row
	:members                (button11 button12 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group24
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group22 group23 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls8
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_protocols
	:owner                  nil
	:width                  349
	:height                 175
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls9
	:owner                  pop_protocols
	:help                   ""
	:x                      0
	:y                      0
	:width                  349
	:height                 175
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
	:name                   textfield32
	:owner                  controls9
	:help                   ""
	:x                      29
	:y                      13
	:width                  269
	:height                 15
	:value-x                138
	:value-y                13
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Protocol Name:"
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
	:name                   textfield33
	:owner                  controls9
	:help                   ""
	:x                      13
	:y                      41
	:width                  165
	:height                 15
	:value-x                138
	:value-y                41
	:value-length           5
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Protocol Number:"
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
	:name                   textfield34
	:owner                  controls9
	:help                   ""
	:x                      76
	:y                      69
	:width                  222
	:height                 15
	:value-x                138
	:value-y                69
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Aliases:"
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
	:name                   textfield35
	:owner                  controls9
	:help                   ""
	:x                      62
	:y                      97
	:width                  276
	:height                 15
	:value-x                138
	:value-y                97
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
	:name                   group25
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield32 textfield33 textfield34 textfield35 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button13
	:owner                  controls9
	:help                   ""
	:x                      122
	:y                      138
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button14
	:owner                  controls9
	:help                   ""
	:x                      177
	:y                      138
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group26
	:x                      122
	:y                      138
	:group-type             :row
	:members                (button13 button14 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group27
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group25 group26 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls9
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_RPC
	:owner                  nil
	:width                  318
	:height                 164
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls10
	:owner                  pop_RPC
	:help                   ""
	:x                      0
	:y                      0
	:width                  318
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
	:type                   :text-field
	:name                   textfield36
	:owner                  controls10
	:help                   ""
	:x                      29
	:y                      13
	:width                  240
	:height                 15
	:value-x                109
	:value-y                13
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "RPC Name:"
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
	:name                   textfield37
	:owner                  controls10
	:help                   ""
	:x                      13
	:y                      41
	:width                  256
	:height                 15
	:value-x                109
	:value-y                41
	:value-length           20
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "RPC Number:"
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
	:name                   textfield38
	:owner                  controls10
	:help                   ""
	:x                      47
	:y                      69
	:width                  262
	:height                 15
	:value-x                109
	:value-y                69
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Aliases:"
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
	:name                   textfield39
	:owner                  controls10
	:help                   ""
	:x                      33
	:y                      97
	:width                  276
	:height                 15
	:value-x                109
	:value-y                97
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
	:name                   group28
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield36 textfield37 textfield38 textfield39 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button16
	:owner                  controls10
	:help                   ""
	:x                      108
	:y                      138
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button15
	:owner                  controls10
	:help                   ""
	:x                      163
	:y                      138
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group29
	:x                      108
	:y                      138
	:group-type             :row
	:members                (button16 button15 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group30
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group28 group29 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls10
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_services
	:owner                  nil
	:width                  345
	:height                 195
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls11
	:owner                  pop_services
	:help                   ""
	:x                      0
	:y                      0
	:width                  345
	:height                 195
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
	:name                   textfield40
	:owner                  controls11
	:help                   ""
	:x                      18
	:y                      13
	:width                  304
	:height                 15
	:value-x                122
	:value-y                13
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Service Name:"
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
	:name                   textfield43
	:owner                  controls11
	:help                   ""
	:x                      25
	:y                      41
	:width                  161
	:height                 15
	:value-x                122
	:value-y                41
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Port Number:"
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
	:name                   textfield42
	:owner                  controls11
	:help                   ""
	:x                      13
	:y                      69
	:width                  173
	:height                 15
	:value-x                122
	:value-y                69
	:value-length           8
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Protocol Name:"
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
	:name                   textfield44
	:owner                  controls11
	:help                   ""
	:x                      60
	:y                      97
	:width                  262
	:height                 15
	:value-x                122
	:value-y                97
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Aliases:"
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
	:name                   textfield41
	:owner                  controls11
	:help                   ""
	:x                      46
	:y                      125
	:width                  276
	:height                 15
	:value-x                122
	:value-y                125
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
	:name                   group31
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield40 textfield43 textfield42 textfield44 textfield41 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button17
	:owner                  controls11
	:help                   ""
	:x                      114
	:y                      166
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button18
	:owner                  controls11
	:help                   ""
	:x                      169
	:y                      166
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group32
	:x                      114
	:y                      166
	:group-type             :row
	:members                (button17 button18 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group33
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group31 group32 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls11
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
(
	:type                   :popup-window
	:name                   pop_timezone
	:owner                  nil
	:width                  346
	:height                 136
	:background-color       ""
	:foreground-color       ""
	:label                  "Database Manager: Add Entry"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls12
	:owner                  pop_timezone
	:help                   ""
	:x                      0
	:y                      0
	:width                  346
	:height                 136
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
	:name                   textfield45
	:owner                  controls12
	:help                   ""
	:x                      49
	:y                      13
	:width                  285
	:height                 15
	:value-x                134
	:value-y                13
	:value-length           25
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Host Name:"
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
	:name                   textfield46
	:owner                  controls12
	:help                   ""
	:x                      13
	:y                      41
	:width                  241
	:height                 15
	:value-x                134
	:value-y                41
	:value-length           15
	:stored-length          80
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Timezone Name:"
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
	:name                   textfield47
	:owner                  controls12
	:help                   ""
	:x                      58
	:y                      69
	:width                  276
	:height                 15
	:value-x                134
	:value-y                69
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
	:name                   group34
	:x                      13
	:y                      13
	:group-type             :column
	:members                (textfield45 textfield46 textfield47 )
	:rows                   0
	:row-alignment          :bottom-edges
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
	:name                   button19
	:owner                  controls12
	:help                   ""
	:x                      120
	:y                      110
	:width                  42
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Add"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         nil
	:event-handler          nil
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   button20
	:owner                  controls12
	:help                   ""
	:x                      175
	:y                      110
	:width                  51
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Reset"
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
	:name                   group35
	:x                      120
	:y                      110
	:group-type             :row
	:members                (button19 button20 )
	:rows                   1
	:row-alignment          :bottom-edges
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
	:name                   group36
	:x                      13
	:y                      13
	:group-type             :column
	:members                (group34 group35 )
	:rows                   0
	:row-alignment          :bottom-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       26
	:anchor-object          controls12
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      13
	:vertical-offset        13
	:user-data              ()
	:actions                ()
)
)
