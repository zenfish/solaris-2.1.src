cdef cps_check_locale(string name, bool status, int tag) => tag (status)
    tag tagprint
    name /localeknown JedLocaleManager send typedprint

cdef cps_createlocale(string name)
    name /createlocale JedLocaleManager send

cdef cps_localebegin(string name)
    name /getlocale JedLocaleManager send begin

cdef cps_localeend()
    end

cdef cps_copylocale(string name)
    name /copylocale JedLocaleManager send

cdef cps_send_locale_specific_code()
    /JedMenuCache   growabledict def

    /JedBuildMenu { % - => menu
	/Grid framebuffer /new ClassMenu send
	MenuNotifyProc /setnotifier 2 index send
	[
	    [ (File) gettext
		/Grid framebuffer /new ClassMenu send
		MenuNotifyProc /setnotifier 2 index send
		[   (Load File...) gettext
		    (Save Current File) gettext
		    (Store as New File...) gettext
		    (Include File...) gettext
		    (Empty Document) gettext
		    (Print...) gettext
		] /setitemlist 2 index send
		1 /setdefault 2 index send
		true /setpinnable 2 index send
	    ]
	    [ (View) gettext
		/Grid framebuffer /new ClassMenu send
		MenuNotifyProc /setnotifier 2 index send
		[   (Select Line at Number...) gettext
		    (What Line Number?) gettext
		    (Show Caret at Top) gettext
		    [ (Line Wrap) gettext
		      /Grid framebuffer /new ClassMenu send
		      MenuNotifyProc /setnotifier 2 index send
		      [ (Wrap at Character) gettext (Wrap at Word) gettext
			(Clip Lines) gettext (Right Justify) gettext
			(Full Justify) gettext (Center) gettext ]
			/setitemlist 2 index send
		      true /setpinnable 2 index send
		    ]
		    [ (Page layout) gettext
		      /Grid framebuffer /new ClassMenu send
		      MenuNotifyProc /setnotifier 2 index send
		      [ (Page Preview) gettext (Make View 8.5 x 11) gettext ]
		      /setitemlist 2 index send
		      true /setpinnable 2 index send
		    ]
		] /setitemlist 2 index send
		0 /setdefault 2 index send
		true /setpinnable 2 index send
	    ]
	    [ (Edit) gettext
		/Grid framebuffer /new ClassMenu send
		MenuNotifyProc /setnotifier 2 index send
		[ (Again) gettext
		  [ (Undo) gettext
		      /Grid framebuffer /new ClassMenu send
		      MenuNotifyProc /setnotifier 2 index send
		      [ (Last Change) gettext (All Changes) gettext
			(Redo) gettext ] /setitemlist 2 index send
		      true /setpinnable 2 index send
		      0 /setdefault 2 index send
		  ]
		  (Copy) gettext
		  (Paste) gettext
		  (Cut) gettext
		] /setitemlist 2 index send
		0 /setdefault 2 index send
		true /setpinnable 2 index send
	    ] 

	    [ (Styles) gettext
		/Grid framebuffer /new ClassMenu send
		MenuNotifyProc /setnotifier 2 index send
		[(Font Attributes...) gettext (Ruler Attributes...) gettext]
		    /setitemlist 2 index send
		0 /setdefault 2 index send
	    ] 

	    [ (Extras) gettext ExtrasMenu ]
	] /setitemlist 2 index send
	true /setpinnable 2 index send
    } def

    /ClassJedFontPanel ClassPanel []
    classbegin
	/WarpCursor? false def

	/NewInit { %
	    /Calculated /NewInit super send
	    /BuildPanel self send
	} def

	/SendClient { % <args> /method /client => <values>
	    /client self send {
		send
	    } if
	} def

	/BuildPanel {
	    growabledict begin

		% Create the canvas we are displaying the sample string in.
		%
		/FontDisplay framebuffer /new ClassJedFontCanvas send def
		0 0 220 100 /reshape FontDisplay send
		/Center /client JedWindow send {
		    /colors exch send
		    /setcolors FontDisplay send
		} if

		% Build the font menu and the menu button that will display
		% the font menu.
		%
		/FontMenu /Grid framebuffer /new ClassMenu send def
		[ /families FontManager send { 100 string cvs } forall ]
		    /setitemlist FontMenu send
		[false /itemcount FontMenu send
		    dup 9 div sqrt ceiling cvi % n columns
		    exch 1 index div ceiling cvi exch]
		    /setlayoutparameters FontMenu send
		/FontMenuButton /Spaced framebuffer /new ClassMenuButtons send def
		[[() FontMenu]] /setitemlist FontMenuButton send
		0 true /setabbreviated FontMenuButton send
		/FontLabel (Family:) gettext framebuffer /new ClassLabel send def
		/CurrentFontLabel () framebuffer /new ClassLabel send def

		% Create the style checkbox.
		%
		/StyleSetting /Grid framebuffer /new ClassSettings send def
		[false 2 2] /setlayoutparameters StyleSetting send
		[(Bold) gettext (Italic) gettext (Underline) gettext
		 (Strikethru) gettext]
		    /setitemlist StyleSetting send
		/NonExclusive /setchoicemode StyleSetting send
		/StyleLabel (Style:) gettext framebuffer /new ClassLabel send def

		% Size settings.
		%
		/SizeMenu /Grid framebuffer /new ClassMenu send def
		/Exclusive /setchoicemode SizeMenu send
		[ (8) (10) (12) (14) (16) (18) (20) (22) (24) (26) (32) (64) ]
		    /setitemlist SizeMenu send
		[true 2 6] /setlayoutparameters SizeMenu send
		{ % value menu => -
		    exch aload pop pop /item 3 -1 roll send 0 get cvi    % size
		    dup /setvalue /SizeNumeric /SendClient FontPanel send
		    /newsize /ExecuteNotifier /SizeNumeric /SendClient FontPanel send
		} /setnotifier SizeMenu send
		/SizeButton /Spaced framebuffer /new ClassMenuButtons send def
		[[() SizeMenu]] /setitemlist SizeButton send
		0 true /setabbreviated SizeButton send
		/SizeLabel (Size:) gettext framebuffer /new ClassLabel send def

		% Size numeric.
		%
		/SizeNumeric framebuffer /new ClassNumericField send def

		% Color sliders.
		[/Hue /Saturation /Brightness] { % name
		    framebuffer /new ClassHSlider send		% name slider
		    0 150 /setrange 3 index send			% name slider
		    0 0 /preferredsize 3 index send
			/reshape 5 index send
		    0 255 /setrange 3 index send
		    true /setendboxes 2 index send
		    def
		} forall

		/StyleButtons /Spaced framebuffer /new ClassButtons send def
		5 0 /setgaps StyleButtons send
		[[(Apply) gettext /newparameters]
		 [(Apply Differences) gettext /diffparameters]
		 [(Reset to Caret) gettext /restoreparameters]]
		    /setitemlist StyleButtons send
		FontDisplay /settarget StyleButtons send

		/HueLabel (Hue:) gettext framebuffer /new ClassLabel send def
		/SaturationLabel (Saturation:) gettext framebuffer /new ClassLabel send def
		/BrightnessLabel (Brightness:) gettext framebuffer /new ClassLabel send def
		/ColorLabel (Color) gettext framebuffer /new ClassLabel send def

		[/NorthWest {/NorthEast PREVIOUS POSITION 20 0 xyadd}]
		    /setlayoutparameters self send
		/FontLabel dup load [/NorthWest {/NorthWest PARENT POSITION
		    30 -5 xyadd } ] /addclient self send
		/FontMenuButton dup load [/West {/East PREVIOUS POSITION 10 0 xyadd}]
		    /addclient self send
		/CurrentFontLabel dup load [/West {/East PREVIOUS POSITION 10 0 xyadd}]
		    /addclient self send
		/SizeLabel dup load [/NorthEast {/SouthEast /FontLabel POSITION
		    10 sub}] /addclient self send
		/SizeButton dup load [/West {/East PREVIOUS POSITION 10 0 xyadd}]
		    /addclient self send
		/SizeNumeric dup load [/West {/East PREVIOUS POSITION 10 0 xyadd}]
		    /addclient self send

		/HueLabel dup load [/NorthEast {
		    /SouthEast /SizeLabel POSITION pop
		    /SouthWest /SizeNumeric POSITION exch pop 10 sub}]
		    /addclient self send
		[ /SaturationLabel /BrightnessLabel ] {
		    dup load [/NorthEast {/SouthEast PREVIOUS POSITION 5 sub}]
			/addclient self send
		} forall

		/Hue dup load [/West {/East /HueLabel POSITION 10 0 xyadd}]
		    /addclient self send
		/Saturation dup load [/West {/East /SaturationLabel POSITION 10 0 xyadd}]
		    /addclient self send
		/Brightness dup load [/West {/East /BrightnessLabel POSITION 10 0 xyadd}]
		    /addclient self send

		/StyleLabel dup load [/NorthEast {/SouthEast
		    /BrightnessLabel POSITION 15 sub}] /addclient self send
		/StyleSetting dup load [/NorthWest {/NorthEast PREVIOUS POSITION
		    10 0 xyadd}] /addclient self send

		/ResultLabel (Result:) gettext framebuffer /new ClassLabel send def
		/ResultLabel dup load [/NorthEast {/SouthEast /StyleLabel POSITION
		    55 sub}] /addclient self send

		/FontDisplay dup load [/NorthWest {/NorthEast PREVIOUS POSITION 10 0 xyadd}]
		    /addclient self send

		/Buttons StyleButtons [/SouthWest {/SouthWest PARENT POSITION 5 10 xyadd}]
		    /addclient self send
		/minsize {
		    /minsize super send 10 add round
		} /installmethod self send

		% Callbacks.
		%
		/SetCallback { % target notifier previewer => -
		    dup null ne {
			/setpreviewer 3 index send
		    } {
			pop
		    } ifelse
		    /setnotifier 2 index send
		    FontDisplay /settarget 3 -1 roll send
		} def

		SizeNumeric /newsize null SetCallback
		FontMenu /newfamily null SetCallback
		Hue /newH dup SetCallback
		Saturation /newS dup SetCallback
		Brightness /newB dup SetCallback
		StyleSetting /newstyle null SetCallback
	    end
	} def
    classend def

    /ClassJedFilePanel ClassPanel
	[/DirectoryField /FileField /DirectoryLabel /FileLable
	 /FormatCheckBox /FormatLabel /Button /tag]
    classbegin

	

	/NewInit { % button-label tag => -
	    /Calculated /NewInit super send
	    /tag exch def
	    /BuildComponents self send
	} def

	/BuildComponents { % button-name => -
	    /Button /Calculated self /new ClassButtons send def
	    [exch [/Center {/Center PARENT POSITION 5 sub}]]
		/setitemlist Button send
	    0 0 /preferredsize Button send 20 add /reshape Button send
	    [/DirectoryField /FileField] {
		framebuffer /new ClassTextField send	    % name field
		35 /setminimumvisible 2 index send
		def
	    } forall
	    /DirectoryLabel (Directory:) gettext framebuffer /new ClassLabel send def
	    /FileLabel (File:) gettext framebuffer /new ClassLabel send def
	    /FormatLabel (File Format:) gettext framebuffer /new ClassLabel send def
	    /FormatCheckBox /Spaced framebuffer /new ClassCheckBoxes send def
	    [(Text only) gettext (Jot format) gettext] /setitemlist FormatCheckBox send
	    20 0 /setgaps FormatCheckBox send
	    /Exclusive /setchoicemode FormatCheckBox send

	    /DirectoryLabel dup load [/NorthWest {/NorthWest PARENT POSITION
		20 -15 xyadd}] /addclient self send
	    /DirectoryField dup load [/West {/East PREVIOUS POSITION 5 0 xyadd}]
		/addclient self send
	    /FileField dup load [/NorthWest {/SouthWest PREVIOUS POSITION 5 sub}]
		/addclient self send
	    /FileLabel dup load [/East {/West PREVIOUS POSITION 5 0 xysub}]
		/addclient self send
	    /FormatCheckBox dup load [/NorthWest {/SouthWest /FileField POSITION
		20 sub}] /addclient self send
	    /FormatLabel dup load [/East {/West PREVIOUS POSITION 5 0 xysub}]
		/addclient self send
	    /Button dup load [/South {/South PARENT POSITION}]
		/addclient self send

	    FileField /setnextfocus DirectoryField send
	    [ FileField Button ] {
		self /settarget 2 index send
		/newfile /setnotifier 3 -1 roll send
	    } forall
	} def

	/newfile { % value control => -
	    pop pop
	    tag tagprint
	    /value DirectoryField send typedprint
	    /value FileField send typedprint
	    /value FormatCheckBox send dup length 0 eq {
		pop -1
	    } {
		0 get
	    } ifelse
	    typedprint
	} def

	/minsize { % - => width height
	    /minsize super send exch	    % height width
	    /preferredsize Button send pop	    % height width bwidth
	    2 div sub exch			    % width height
	} def

	/setfile { % directory file format_value => -
	    /setvalue FormatCheckBox send
	    /setvalue FileField send
	    /setvalue DirectoryField send
	} def

	/WarpCursor? true def

	/warpcursor { % - => -
	    gsave
		self setcanvas
		/bbox Button send
		2 { 2 div exch } repeat
		xyadd
		setcursorlocation
	    grestore
	} def

    classend def

    /ClassJedRulerPanel ClassPanel []
    classbegin
	/WarpCursor? false def

	/NewInit {
	    /Calculated /NewInit super send
	    /BuildItems self send
	} def

	/BuildItems { % - => -
	    30 dict begin

	    % Build all the labels
	    %
	    [[/CatalogueLabel (Catalogue) gettext] [/IndentsLabel (Indents) gettext]
	     [/LeftIndentLabel (Left:) gettext] [/RightIndentLabel (Right:) gettext]
	     [/FirstIndentLabel (First:) gettext]
	     [/SpacingLabel (Spacing) gettext ] [/SpaceAboveLabel (Above:) gettext]
	     [/SpaceBelowLabel (Below:) gettext] [/LineSpacingLabel (Line:) gettext]
	     [/LineStyleLabel (Alignment) gettext]
	    ] {
		aload pop framebuffer /new ClassLabel send def
	    } forall

	    % Build the text fields.
	    %
	    [/LeftField /RightField /FirstField /AboveField /BelowField
	     /LineSpacingField /RulerNameField] {
		framebuffer /new ClassTextField send	    % name field
		4 /setminimumvisible 2 index send		    % name field
		def						    % -
	    } forall

	    /LineStyleSetting /Grid framebuffer /new ClassSettings send def
	    /Exclusive /setchoicemode LineStyleSetting send
	    [(Justify) gettext (Left Align) gettext (Right Align) gettext (Center) gettext (Character Wrap) gettext (Character Clip) gettext]
		/setitemlist LineStyleSetting send
	    [false 3 2] /setlayoutparameters LineStyleSetting send

	    /CatalogueList framebuffer /new ClassScrollList send def
	    /Exclusive /setchoicemode CatalogueList send
	    /preferredsize {120 70} /installmethod CatalogueList send
	    /CatalogueSbar framebuffer /new ClassVScrollbar send def
	    /CatalogueBag framebuffer /new ClassBorderBag send def
	    /Center CatalogueList /addclient CatalogueBag send
	    CatalogueSbar /setscrollbar CatalogueList send
	    /DefaultPlacement CatalogueSbar send CatalogueSbar
		/addclient CatalogueBag send
	    /South RulerNameField /addclient CatalogueBag send
	    0 0 10 0 /setgaps CatalogueBag send

	    /RulerButtons /Spaced framebuffer /new ClassButtons send def
	    [(Display current ruler) gettext]
		/setitemlist RulerButtons send
	    5 0 /setgaps RulerButtons send

	    [/NorthEast {/SouthEast PREVIOUS POSITION 15 sub}]
		/setlayoutparameters self send

	    [
		[/IndentsLabel dup load [/NorthWest {/NorthWest PARENT POSITION 15 -10 xyadd}]]
		[/LeftIndentLabel dup load [/NorthEast {/SouthEast PREVIOUS POSITION 25 15 xysub}]]
		[/RightIndentLabel dup load nullarray]
		[/FirstIndentLabel dup load nullarray]
		[/LeftField dup load [/West {/East /LeftIndentLabel POSITION 5 0 xyadd}]]
		[/RightField dup load [/West {/East /RightIndentLabel POSITION 5 0 xyadd}]]
		[/FirstField dup load [/West {/East /FirstIndentLabel POSITION 5 0 xyadd}]]
		[/SpaceAboveLabel dup load [/West {/East /LeftIndentLabel POSITION 70 0 xyadd}]]
		[/SpaceBelowLabel dup load nullarray]
		[/LineSpacingLabel dup load nullarray]
		[/AboveField dup load [/West {/East /SpaceAboveLabel POSITION 5 0 xyadd}]]
		[/BelowField dup load [/West {/East /SpaceBelowLabel POSITION 5 0 xyadd}]]
		[/LineSpacingField dup load [/West {/East /LineSpacingLabel POSITION 5 0 xyadd}]]
		[/SpacingLabel dup load [/SouthEast {/NorthEast /SpaceAboveLabel POSITION 20 15 xyadd}]]
		[/CatalogueLabel dup load [/NorthEast {/NorthEast PARENT POSITION 40 10 xysub}]]
		[/CatalogueBag dup load [/North {/South PREVIOUS POSITION 10 sub}]]
		[/LineStyleSetting dup load [/NorthEast {/NorthWest /CatalogueBag POSITION 15 0 xysub}]]
		[/LineStyleLabel dup load [/South {/North PREVIOUS POSITION 10 add}]]
		[/RulerButtons dup load [/South {/South PARENT POSITION 10 add}]]
	    ] { aload pop /addclient self send } forall

	    0 1 /itemcount RulerButtons send 1 sub {
		/Inactive /setvisualstate RulerButtons send
	    } for

	    [AboveField SpaceAboveLabel BelowField SpaceBelowLabel
	     LineSpacingField LineSpacingLabel] {
		/Inactive /setvisualstate 3 -1 roll send
	    } forall
	    end
	} def

	/sendallvalues { % tag => -
	    tagprint
	    [
		[/LeftField /RightField /FirstField] {
		    /value exch /SendClient self send
		} forall
		/value /LineStyleSetting /SendClient self send 0 get
	    ] { typedprint } forall
	} def

	/minsize {
	    /minsize super send 20 add
	} def

	/SendClient { % <args> /method /client => <values>
	    /client self send {
		send
	    } if
	} def
    classend def

    /ClassJedPrintPanel ClassPanel [/tag]
    classbegin
	/WarpCursor? false def

	/NewInit { % tag => -
	    /Calculated /NewInit super send
	    /tag exch def
	    /BuildItems self send
	} def

	/BuildItems { % - => -
	    20 dict begin
		% First create all the text fields.
		%
		/Previous null def
		[/Left /Right /Top /Bottom /Printer /File] {
		    self /new ClassTextField send		    % name field
		    6 /setminimumvisible 2 index send	    % name field
		    Previous null ne {
			dup /setnextfocus Previous send	    % name field
		    } if
		    /Previous 1 index def			    % name field
		    def
		} forall

		[Left Right Top Bottom] {
		    (0.5 inches) gettext /setvalue 3 -1 roll send
		} forall

		9 /setminimumvisible Printer send
		22 /setminimumvisible File send

		% Create the Copies: numeric.
		%
		/Copies self /new ClassNumericField send def
		0 128 /setrange Copies send
		1 /setvalue Copies send

		% Create the buttons.
		%
		/Buttons /Spaced self /new ClassButtons send def
		[(Print) gettext (Save To File) gettext] /setitemlist Buttons send
		0 /setdefault Buttons send
		10 0 /setgaps Buttons send

		/PrintNotify /setnotifier Buttons send
		self /settarget Buttons send

		% Create all the labels we'll need for all these
		% components.
		%
		[(Left) gettext (Right) gettext (Top) gettext (Bottom) gettext
		 (File) gettext (Printer) gettext (Copies) gettext] {
		    dup (Label) gettext append cvn exch		    % name (name) 
		    (:) append self /new ClassLabel send def    % -
		} forall

		% Do this one separately because there is no colon
		% for this one.
		%
		/MarginsLabel (Margins) gettext self /new ClassLabel send def

		% Now lay them out in a reasonable fashion.
		%
		[[/MarginsLabel dup load [/North {/North PARENT POSITION 10 sub}]]
		 [/Left dup load [/NorthEast {/South PREVIOUS POSITION 5 sub}]]
		 [/Right dup load [/NorthEast {/SouthEast PREVIOUS POSITION 5 sub}]]
		 [/LeftLabel dup load [/SouthEast {/SouthWest /Left POSITION 5 0 xysub}]]
		 [/RightLabel dup load [/SouthEast {/SouthWest /Right POSITION 5 0 xysub}]]
		 [/BottomLabel dup load [/SouthWest {/SouthEast /Right POSITION 10 0 xyadd}]]
		 [/Bottom dup load [/SouthWest {/SouthEast /BottomLabel POSITION 5 0 xyadd}]]
		 [/Top dup load [/SouthEast {/NorthEast /Bottom POSITION 5 add}]]
		 [/TopLabel dup load [/SouthEast {/SouthWest /Top POSITION 5 0 xysub}]]
		 [/Printer dup load [/NorthEast {/SouthEast /Right POSITION 20 sub}]]
		 [/PrinterLabel dup load [/SouthEast {/SouthWest /Printer POSITION 5 0 xysub}]]
		 [/CopiesLabel dup load [/SouthWest {/SouthEast /Printer POSITION 15 0 xyadd}]]
		 [/Copies dup load [/SouthWest {/SouthEast /CopiesLabel POSITION 5 0 xyadd}]]
		 [/File dup load [/NorthWest {/SouthWest /Printer POSITION 5 sub}]]
		 [/FileLabel dup load [/SouthEast {/SouthWest /File POSITION 5 0 xysub}]]
		 [/Buttons dup load [/South {/South PARENT POSITION 10 add}]]
		] {
		    aload pop /addclient self send
		} forall
	    end
	} def

	/setprinter { % printer-name => -
	    /setvalue /Printer SendClient
	} def

	/SendClient { % <args> client => -
	    /client self send {
		send
	    } if
	} def

	/minsize {
	    /minsize super send 15 add
	} def

	/values { % - => [left right top bottom printer file copies]
	    [/Left /Right /Top /Bottom /Printer /File /Copies] {
		/value exch /SendClient self send typedprint
	    } forall
	} def

	/PrintNotify { % index buttons => -
	    pop tag tagprint typedprint
	    /pinned? Parent send not {
		/unpin Parent send
	    } if
	} def
    classend def

    /JedBuildAboutButton { % - => button
	/Spaced framebuffer /new ClassButtons send		    % but
	[ (About Jed...) gettext ] /setitemlist 2 index send	    % but
	MenuNotifyProc /setnotifier 2 index send		    % but
    } def
