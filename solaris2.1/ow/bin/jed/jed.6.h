static char	helptext[] = "\
{\\rtf1\\ansi\\deff0{\\fonttbl{\\f0\\froman Helvetica;}}{\\colortbl\\red0\\green0\\blue0;\n\
\\red255\\green255\\blue255;\\red255\\green0\\blue0;\\red0\\green208\\blue255;\n\
\\red216\\green0\\blue255;\\red0\\green150\\blue255;\\red57\\green208\\blue255;\n\
\\red255\\green40\\blue40;}{\\stylesheet{\\s1\\fs32\\b\\f0 Heading;}{\\s2\\li720\\fs30\\qj\\f0 \n\
Body;}{\\s3\\li720\\fs30\\f0 Body;}{\\s4\\f0\\fs30\\fi-720\\li1440 Hanging;}\n\
}\n\
\\pard\\plain\\s1\\fs32\\b\\f0 NAME\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0{\\cf2 jed - Jot EDitor for TNT with \n\
a textedit feel and styled text}\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 SYNOPSIS\\par\n\
\n\
\\pard\\plain\\s3\\li720\\fs30\\f0{\\b jed} [{\\cf3{\\i generic-tool-arguments}}] \n\
[-{\\b s} {\\cf3{\\i pointsize}}] [-{\\b p}] [{\\cf3{\\i filename}}]\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 DESCRIPTION\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0{\\cf4{\\i jed} is a mouse-based text \n\
editor similar to {\\b textedit}(1) from openwindows.  In addition, \n\
{\\i jed} has the ability to apply different styles to arbitrary spans \n\
of text.  This includes changing fonts, the text color, underline, \n\
pointsize, bold, italic, etc.  {\\i jed} can display variable width \n\
fonts and do full justification.  Finally it is possible to print \n\
documents created in {\\i jed}.\\par\n\
}\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 OPTIONS\\par\n\
\n\
\\pard\\plain\\s4\\f0\\fs30\\fi-720\\li1440{\\b -help}\\tab list all the available \n\
arguments\\par\n\
{\\cf3{\\i generic-tool-arguments}}\\par\n\
\\tab   jed accepts most of the generic tool arguments described in \n\
the Reference manual.\\par\n\
-{\\b font}\\tab specify an alternative font to the default LucidaSansTypewriter\\par\n\
-{\\b s}\\tab specify the pointsize to use instead of the default 13 \n\
point font\\par\n\
-{\\b p}\\tab force a JED NeWS package reload (for debugging)\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 BASIC USAGE\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0 You fire up {\\i jed} with a file \n\
name, and it displays the file for editing.  If the file was previously \n\
saved by {\\i jed} with styled information in it, {\\i jed} will read \n\
that style information by default.  Text is inserted and deleted \n\
in the same way as in {\\i textedit}. Insert characters by typing \n\
them and they will appear at the caret.  To delete characters, press \n\
the Delete key.\\par\n\
\\par\n\
{\\cf5{\\i jed} has a different idea of what undo means than {\\i textedit}. \n\
 The way undo works is by keeping a history of editing operations. \n\
 To undo an insertion the corresponding deletion is performed.  To \n\
undo a deletion, the deleted characters are re-inserted.  Undoing \n\
an operation can be thought of as going backward in time through \n\
the edit history.  Redoing can be thought of as going forward in \n\
time, or back to the future.  Once back in time, starting new editing \n\
operations will erase the future.  {\\i jed} remembers the last 50 \n\
edit operations.  In {\\i jed}, consecutive insertions are grouped \n\
into a single undo operation.  The same goes for consecutive deletions. \n\
 When a new file is loaded, the edit history is erased and a new \n\
one is started.}\\par\n\
\\par\n\
Many of the keyboard commands for moving the caret available in {\\i textedit} \n\
are not available in {\\i jed}.  Where {\\i jed} does allow keyboard \n\
commands, they are often similar to the {\\cf2 EMACS} command set. \n\
 All the commands to {\\i jed} have long names that are used to bind \n\
them to keys or to sequences of keys.  Most of the commands are bound \n\
by default to certain keys.  Below is a list...\\par\n\
\\par\n\
{\\cf6{\\b beginning-of-file\\tab\\tab\\tab ESC <\\par\n\
{\\cf6{\\b end-of-file\\tab\\tab\\tab\\tab ESC >\\par\n\
}}beginning-of-line\\tab\\tab Control-A\\par\n\
{\\cf6{\\b end-of-line\\tab\\tab\\tab\\tab Control-E\\par\n\
}}{\\cf6{\\b forward-word\\tab\\tab\\tab ESC F\\par\n\
backward-word\\tab\\tab\\tab ESC B\\par\n\
next-line\\tab\\tab\\tab\\tab Control-N, Down arrow key\\par\n\
previous-line\\tab\\tab\\tab Control-P, Up arrow key\\par\n\
}}{\\cf6{\\b find-forward\\tab\\tab\\tab\\tab FIND key\\par\n\
find-backward\\tab\\tab\\tab Shift-FIND key\\par\n\
backward-character\\tab\\tab Control-B\\par\n\
forward-character\\tab\\tab Control-F\\par\n\
}}{\\cf6{\\b show-caret-at-top\\tab\\tab MENU Show Caret at Top\\par\n\
{\\cf6{\\b select-line-at-number\\tab MENU Select Line at Number...\\par\n\
}}}}\\par\n\
delete-backward\\tab\\tab\\tab Delete, Backspace\\par\n\
delete-forward\\tab\\tab\\tab Control-D\\par\n\
delete-word-backward\\tab ESC Delete\\par\n\
delete-word-forward\\tab\\tab ESC D\\par\n\
\\par\n\
insert-newline\\tab\\tab\\tab Return\\par\n\
self-insert\\tab\\tab\\tab\\tab <all non-control characters>\\par\n\
newline-and-backup\\tab\\tab Control-O\\par\n\
quote-next-character\\tab\\tab Control-Q\\par\n\
{\\cf6{\\b transpose-characters\\tab\\tab Control-T\\par\n\
}}\\par\n\
undo\\tab\\tab\\tab\\tab\\tab UNDO key\\par\n\
redo\\tab\\tab\\tab\\tab\\tab Shift-UNDO key\\par\n\
{\\cf6{\\b undo-all\\tab\\tab\\tab\\tab MENU Undo All\\par\n\
}}\\par\n\
load-file\\tab\\tab\\tab\\tab ESC L, Control-X Control-R\\par\n\
write-file\\tab\\tab\\tab\\tab ESC S\\par\n\
{\\cf6{\\b save-current-file\\tab\\tab\\tab Control-X Control-S\\par\n\
}}{\\cf6{\\b insert-file\\tab\\tab\\tab\\tab MENU Insert File...\\par\n\
empty-buffer\\tab\\tab\\tab MENU Empty Document...\\par\n\
}}{\\cf6{\\b print\\tab\\tab\\tab\\tab\\tab Control-X Control-P\\par\n\
}}\\par\n\
start-remembering\\tab\\tab Control-X Control-(\\par\n\
stop-remembering\\tab\\tab Control-X Control-)\\par\n\
execute-kbd-macro\\tab\\tab Control-X Control-E\\par\n\
again\\tab\\tab\\tab\\tab\\tab AGAIN key\\par\n\
\\par\n\
wrap-at-word\\tab\\tab\\tab MENU Wrap at Word\\par\n\
wrap-at-character\\tab\\tab MENU Wrap at Character\\par\n\
left-justify-lines\\tab\\tab\\tab MENU Wrap at Word\\par\n\
right-justify-lines\\tab\\tab MENU Right Justify\\par\n\
full-justify-lines\\tab\\tab\\tab MENU Full Justify\\par\n\
center-lines\\tab\\tab\\tab\\tab MENU Center Lines\\par\n\
clip-lines\\tab\\tab\\tab\\tab MENU Clip Lines\\par\n\
{\\cf6{\\b make-view-8.5-by-11\\tab MENU Make View 8.5 x 11\\par\n\
}}\\par\n\
{\\cf6{\\b display-position\\tab\\tab\\tab Control-X =\\par\n\
}}copy-selection\\tab\\tab\\tab COPY key\\par\n\
paste-selection\\tab\\tab\\tab PASTE key\\par\n\
cut-selection\\tab\\tab\\tab CUT key\\par\n\
about-jed-popup\\tab\\tab ESC ?, Control-X ?\\par\n\
preview-pages\\tab\\tab\\tab MENU Page Preview...\\par\n\
\\par\n\
font-style-popup\\tab\\tab MENU Font Attributes...\\par\n\
ruler-style-popup\\tab\\tab MENU Ruler Attributes...\\par\n\
}}{\\cf6{\\b make-selection-bold\\tab\\tab [unbound]\\par\n\
make-selection-italic\\tab\\tab [unbound]\\par\n\
make-selection-underline\\tab [unbound]\\par\n\
make-selection-strikethru\\tab [unbound]\\par\n\
\\par\n\
}}{\\cf6{\\b quit-jed\\tab\\tab\\tab\\tab\\tab Control-X Control-C, Control-X \n\
Control-Z\\par\n\
}}\\par\n\
In addition to the command names, there are also some variables. \n\
 These variables can be set in your ~/.miterc (see below).  Their \n\
names and default values are:\\par\n\
\\par\n\
{\\cf6{\\b checkpoint-format\\tab\\tab %d/%f%%%%\\par\n\
backup-format\\tab\\tab\\tab %d/%f%%\\par\n\
font\\tab\\tab\\tab\\tab\\tab LucidaSans-Typewriter\\par\n\
font-size\\tab\\tab\\tab\\tab 12\\par\n\
}}\\par\n\
{\\i checkpoint-format} and {\\i backup-format} are filename templates. \n\
 They can contain literal characters as well as \"%\" directives like \n\
in printf.  Whenever a \"%d\" occurs in the template, the directory \n\
of the current file is substituted.  \"%f\" is replaced with the current \n\
filename.  To get a \"%\" in the actual filename, use \"%%\".  This flexibility \n\
allows for things like storing all backup and checkpoint files in \n\
a single directory.  The default format makes checkpoint files be \n\
the same name as the current filename, with \"%%\" appended, and the \n\
default backup format is the same as the current file name with a \n\
single \"%\" appended.\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 STYLE USAGE\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0 Right now the only interface to making \n\
style changes is to make a selection, and then bring the Font Attributes \n\
popup (from the Styles menu) and play with the current settings. \n\
 When you have some settings you like, you can simply hit the {\\cf2{\\b Apply}} \n\
key and it will make the selection have those attributes.  If you \n\
want to see what the current attributes are for a given position, \n\
move the caret to that position and press the {\\cf2{\\b Reset}} button \n\
and the popup window will update itself.\\par\n\
\\par\n\
If you apply a style and change your mind, just hit the {\\cf2{\\b UNDO}} \n\
key.  If you decide that you rather liked it, type {\\cf2{\\b Shift-UNDO}} \n\
which means redo.  {\\i jed} will remember the last 50 major operations, \n\
so you can play around with the undo history and watch how it works \n\
with styles.  It's pretty neat.\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 CUSTOMIZATION\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0{\\i jed} will read a file called .miterc \n\
in your home directory if it exists.  Your .miterc file will contain \n\
commands to set the value of some variables or bind some commands \n\
to arbitary key sequences.  Here's an example:\\par\n\
\\par\n\
\\tab set font Helvetica\\par\n\
\\tab set font-size 16\\par\n\
\\tab bind forward-character ^[[C\\par\n\
\\tab filter [225z sort -rn\\par\n\
\\par\n\
This is fairly primitive right now, so make sure your line does not \n\
begin with white space.  The \"^[[C\" is actually 4 characters in your \n\
.miterc: '^' '[' '[' 'C'.  {\\i jed} parses this and turns it into \n\
the three characters 'ESC' '[' 'C' which is what a lot of terminal \n\
emulators generate when you type the right arrow key.  The key bindings \n\
can be arbitrary key sequences so you should have no problem binding \n\
commands to the Sun function keys.  In fact, the filter line contains \n\
the key sequence for the F2 key.  You can insert the key sequence \n\
for any function key into a Jed document by typing ^Q (that's Control-Q) \n\
followed by the function key.  ^Q is bound to quote-next-character, \n\
which in this case is the ESC that the function key sends.  That \n\
ESC will be inserted, and then the rest of the characters insert \n\
themselves normally.\\par\n\
\\par\n\
The file is called .miterc because some time in the future all this \n\
work will appear in a program called mite.\\par\n\
\\par\n\
You can link your ~/.text_extras_menu file to ~/.mite_menu, and your \n\
textedit filters will be available in {\\i jed}.\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 FILES\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0 ~/.miterc\\tab\\tab personal customization \n\
file.\\par\n\
~/.mite_menu\\tab personal menu filters\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 SEE ALSO\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0{\\b textedit}(1) to get a general \n\
idea of what to expect from {\\i jed}\\par\n\
{\\i The NeWS Toolkit Reference Manual\\par\n\
NeWS 2.1 Programmer's Guide\\par\n\
OPEN LOOK Graphical User Interface Functional Specifcations}\\par\n\
\\par\n\
\n\
\\pard\\plain\\s1\\fs32\\b\\f0 BUGS\\par\n\
\n\
\\pard\\plain\\s2\\li720\\fs30\\qj\\f0{\\cf7 Right now there are boundery \n\
conditions that make using the styles somewhat painful.  If you are \n\
at the either end of a style and start typing, the new text will \n\
not have those attributes.  The only way to make that work is by \n\
starting your typing some place in the middle of the style, or one \n\
character in from either end.  \\par\n\
\\par\n\
Rulers exist but there is no UI to define a new ruler, or insert \n\
an existing one into the document.\\par\n\
\\par\n\
Jed is having a hard time deciding between being a textedit replacement \n\
and being a simple document editor.\\par\n\
\\par\n\
There are no user defined tabstops, so using Jed to line up columns \n\
is a pain.}\\par\n\
}\n\
";
