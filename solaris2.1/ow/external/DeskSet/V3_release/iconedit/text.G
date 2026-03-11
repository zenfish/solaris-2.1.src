;GIL-2
(
(
	:type                   :popup-window
	:name                   popup
	:owner                  nil
	:width                  178
	:height                 98
	:background-color       ""
	:foreground-color       ""
	:label                  "Icon Editor: Text"
	:label-type             :string
	:mapped                 nil
	:show-footer            t
	:resizable              nil
	:pinned                 nil
	:done-handler           nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :control-area
	:name                   controls
	:owner                  popup
	:help                   ""
	:x                      0
	:y                      0
	:width                  178
	:height                 98
	:background-color       ""
	:foreground-color       ""
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :text-field
	:name                   text
	:owner                  controls
	:help                   ""
	:x                      7
	:y                      4
	:width                  153
	:height                 15
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Text:"
	:label-type             :string
	:value-x                48
	:value-y                4
	:layout-type            :horizontal
	:value-length           14
	:stored-length          80
	:read-only              nil
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   font_family_bt
	:owner                  controls
	:help                   ""
	:x                      8
	:y                      36
	:constant-width         nil
	:button-type            :abbreviated
	:width                  61
	:height                 15
	:foreground-color       ""
	:label                  "Font:"
	:label-type             :string
	:menu                   font_family_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
(
	:type                   :button
	:name                   font_size_bt
	:owner                  controls
	:help                   ""
	:x                      8
	:y                      70
	:constant-width         nil
	:button-type            :abbreviated
	:width                  60
	:height                 15
	:foreground-color       ""
	:label                  "Size:"
	:label-type             :string
	:menu                   font_size_menu
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
)
)
