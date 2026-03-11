;GIL-3
;	@(#)gfm.G	2.8 91/05/15 Copyright 1990 Sun Microsystems
(
(
	:type                   :popup-window
	:name                   popup
	:owner                  nil
	:width                  346
	:height                 331
	:background-color       ""
	:foreground-color       ""
	:label                  "File Chooser"
	:label-type             :string
	:initial-state          :invisible
	:show-footer            t
	:resizable              t
	:pinned                 nil
	:done-handler           nil
	:event-handler          gfm_resize
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (popup)
		:when                   (AnyEvent )
		:to                     (popup)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (gfm_resize)
		)
	)
)
(
	:type                   :control-area
	:name                   controls
	:owner                  popup
	:help                   ""
	:x                      0
	:y                      0
	:width                  346
	:height                 331
	:background-color       ""
	:foreground-color       ""
	:initial-state          :active
	:show-border            nil
	:menu                   nil
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                ()
)
(
	:type                   :text-field
	:name                   directory
	:owner                  controls
	:help                   "This is where the"
	:x                      8
	:y                      8
	:width                  298
	:height                 15
	:value-x                82
	:value-y                8
	:value-length           28
	:stored-length          1024
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Directory:"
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
	:type                   :scrolling-list
	:name                   list
	:owner                  controls
	:help                   "Doubleclick on the file or directory.  If it
is a directory that directory will be entered
and listed, otherwise the selected file will
be moved into the file textfield."
	:x                      8
	:y                      33
	:width                  275
	:height                 200
	:value-x                8
	:value-y                33
	:rows                   10
	:foreground-color       ""
	:label                  ""
	:title                  ""
	:label-type             :string
	:layout-type            :horizontal
	:read-only              t
	:multiple-selections    nil
	:selection-required     t
	:initial-state          :active
	:droppable              nil
	:default-drop-site      nil
	:menu                   nil
	:notify-handler         gfm_list_proc
	:event-handler          nil
	:events                 ()
	:initial-list-values    ()
	:initial-list-glyphs    ()
	:initial-selections     ()
	:user-data              ()
	:actions                (
		(
		:from                   (popup list)
		:when                   (Notify )
		:to                     (popup list)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (gfm_list_proc)
		)
	)
)
(
	:type                   :text-field
	:name                   file
	:owner                  controls
	:help                   "This is where the selected file is displayed.
You can type a file name here and it will be
opened.  This is especially helpful for files
that are on a different branch of the directory tree."
	:x                      16
	:y                      243
	:width                  290
	:height                 15
	:value-x                66
	:value-y                243
	:value-length           30
	:stored-length          1024
	:rows                   3
	:foreground-color       ""
	:text-type              :alphanumeric
	:label                  "Name:"
	:label-type             :string
	:layout-type            :horizontal
	:value-underlined       t
	:initial-value          ""
	:initial-state          :active
	:read-only              nil
	:notify-handler         gfm_file_notify
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (popup file)
		:when                   (Notify )
		:to                     (popup file)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (gfm_file_notify)
		)
	)
)
(
	:type                   :setting
	:name                   format
	:owner                  controls
	:help                   "Audio file format
"
	:x                      8
	:y                      268
	:width                  327
	:height                 23
	:value-x                66
	:value-y                268
	:rows                   1
	:columns                0
	:layout-type            :horizontal
	:foreground-color       ""
	:setting-type           :stack
	:selection-required     t
	:label                  "Format:"
	:label-type             :string
	:notify-handler         nil
	:event-handler          nil
	:events                 ()
	:choices                ("Compressed (g.721 ADPCM)" "Uncompressed (8-bit, 8000hz, u-law)" )
	:choice-label-types     (:string :string )
	:choice-colors          ("" "" )
	:choice-defaults        (nil nil )
	:initial-selections     (nil nil )
	:initial-state          :invisible
	:user-data              ()
	:actions                ()
)
(
	:type                   :group
	:name                   name_format_group
	:x                      8
	:y                      243
	:group-type             :column
	:members                (file format )
	:rows                   0
	:row-alignment          :top-edges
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
	:name                   file_list_group
	:x                      8
	:y                      8
	:group-type             :column
	:members                (directory list name_format_group )
	:rows                   0
	:row-alignment          :horizontal-centers
	:columns                1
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
	:name                   load
	:owner                  controls
	:help                   "Select open and the file named in the textfield
will be given to the program."
	:x                      148
	:y                      303
	:width                  46
	:height                 19
	:constant-width         nil
	:button-type            :normal
	:foreground-color       ""
	:label                  "Load"
	:label-type             :string
	:initial-state          :active
	:menu                   nil
	:notify-handler         gfm_open
	:event-handler          nil
	:events                 ()
	:user-data              ()
	:actions                (
		(
		:from                   (popup load)
		:when                   (Notify )
		:to                     (popup load)
		:function_type          CallFunction
		:arg_type               ()
		:action                 (gfm_open)
		)
	)
)
(
	:type                   :group
	:name                   props_group
	:x                      8
	:y                      8
	:group-type             :column
	:members                (file_list_group load )
	:rows                   0
	:row-alignment          :top-edges
	:columns                1
	:column-alignment       :vertical-centers
	:horizontal-spacing     10
	:vertical-spacing       12
	:anchor-object          nil
	:anchor-point           :north-west
	:reference-point        :north-west
	:horizontal-offset      0
	:vertical-offset        0
	:user-data              ()
	:actions                ()
)
)
