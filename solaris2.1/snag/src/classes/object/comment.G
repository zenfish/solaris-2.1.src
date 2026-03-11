;GIL-3
(
(
	:type                   :base-window
	:name                   comment
	:owner                  nil
	:width                  614
	:height                 366
	:background-color       ""
	:foreground-color       ""
	:label                  "Distributed System Manager Comments"
	:label-type             :string
	:initial-state          :open
	:show-footer            t
	:resizable              t
	:icon-file              "comment.mono.icon"
	:icon-mask-file         "comment.mask.icon"
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :control-area
	:name                   controls1
	:owner                  comment
	:help                   "Click SELECT on the appropriate category
for your comments. If you are unsure
which category to choose, please click 
SELECT on \"Other\". When you have finished
selecting a category and have entered your
comment, click SELECT on \"Send Comment\".

Your comments will automatically be 
emailed to the engineering group
and will be used to help us
improve the SNAG product line.

Thank you for your support."
	:x                      0
	:y                      0
	:width                  614
	:height                 118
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
	:type                   :message
	:name                   what_to_do_msg
	:owner                  controls1
	:help                   ""
	:x                      10
	:y                      15
	:width                  528
	:height                 13
	:foreground-color       ""
	:label                  "Select a category, fill in your comment, then press the Send Comment button."
	:label-type             :string
	:label-bold             t
	:initial-state          :active
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :setting
	:name                   category
	:owner                  controls1
	:help                   "Click SELECT on the appropriate category
for your comments. If you are unsure
which category to choose, please click 
SELECT on \"Other\". 
"
	:x                      10
	:y                      40
	:width                  580
	:height                 23
	:value-x                150
	:value-y                40
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :exclusive
	:selection-required     t
	:label                  "Comment Category:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Functionality" "Usability" "Feature Request" "Documentation" "Other" )
	:choice-label-types     (:string :string :string :string :string )
	:choice-colors          ("" "" "" "" "" )
	:initial-selections     (nil nil nil nil nil )
	:initial-state          :active
	:user-data              ()
	:actions                ()
)
(
	:type                   :button
	:name                   send
	:owner                  controls1
	:help                   "Click SELECT on this button when you 
have finished entering your comments
and after you have selected an
appropriate comment category.

Your comments will automatically be 
emailed to SNAG engineering.
"
	:x                      220
	:y                      80
	:width                  166
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Send Comment and Exit"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         send_message
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (comment send)
		:when                   (Notify )
		:to                     (comment send)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (send_message)
		)
	)
)
(
	:type                   :text-pane
	:name                   text
	:owner                  comment
	:help                   "Use this area to enter a comment about
the Distributed System Manager, including
Database Manager and Host Manager. Please
provide sufficient context so that we may
understand which part of the product you
are commenting on.

After entering your comment make sure you 
have selected an appropriate comment category. 
If you are unsure which category to choose, 
please click SELECT on \"Other\". When you 
have finished selecting a category and have 
entered your comment, click SELECT on 
\"Send Comment\".
"
	:x                      0
	:y                      118
	:width                  614
	:height                 248
	:background-color       ""
	:foreground-color       ""
	:initial-state          :visible
	:show-border            t
	:read-only              nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
)
