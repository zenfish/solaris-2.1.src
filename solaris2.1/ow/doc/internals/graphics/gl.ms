.\" Uses me macros

.ds NS N\s-2e\s+2WS
.ds PS P\s-3OST\s+3S\s-3CRIPT\s+3
.ds IW 4Sight
.ds FL Foundation Layer
.ds IF \*(IW \*(FL

.ie t .po 1.3i
.el .po 1i

.he ''%''
.fo 'Preliminary''SGI Confidential'
.b
.ce 6
.sz +4
GL Canvases in \*(IW
.sp
.sz -2
.i
Mark Callow
.sz -2
.r
Silicon Graphics, Inc.
2011 Stierlin Road
Mountain View, CA 94043
\*(td
.sp 2
.sh 1 Introduction
.pp
The \*(IW (aka \*(NS) Server manages a collection of drawing surfaces
called canvases.  Normally the \*(IW Server images onto these canvases
using the \*(PS imaging model.  \*(IW also provides a special kind of canvas
called a \fIGL Canvas\fP.  A GL Canvas supports clients who wish to
image by issuing Silicon Graphics \fIGraphics Library\fP calls direct
to the hardware.  We call these \fIGL Clients\fP
.pp
The GL Canvas essentially cuts out a space
on the screen into which the client can draw bypassing the server.
The server doesn't draw in this cutout space and furthermore it sets up
clipping hardware to protect
other canvases from being damaged by the asynchronously drawing GL Client.
.pp
This paper describes how we implemented GL Canvases in \*(NS Release 1.1.
It is intended for those intimately familiar with \*(NS.
.sh 1 "Hardware Clipping"
.pp
Throughout the rest of this paper you will come across the magic words
\fIset up the hardware clipping\fP.  Familiarity with what this entails
will aid the reader in understanding the rest of the paper.
.pp
The first step is to load clipping information into the graphics processor.
This may be in the form of a \fIpiece list\fP, a list of visible rectangles,
or of painting the visible shape into a set of clipping planes.  Next we
must inform the client of the location and size of its window.  We
stash this information in a piece of shared memory and then send a 
REDRAW token back to the GL client.  The REDRAW token tells the client
that something about its window has changed so it retrieves the size and
origin data and reshapes its viewport to draw in the new place.
.pp
We use shared memory for historical reasons.  Many old clients have
a habit of polling the window size and origin information because on
earlier machines it wasn't necessary to reshape your viewport
when the window moved.
.pp
This information could be sent back through the network with the
REDRAW token and cached locally.
.sh 1 "How Do GL Canvases Work"
.sh 2 "From \*(PS"
.pp
A canvas becomes a GL canvas when the /GLCanvas key in the canvas dictionary
is set to true.  The GL canvas is a convenient place to store
information pertinent to managing the GL Client and the hardware
clipping.   We added the following keys:
.(l
/GLCpid		process id of canvas owner
/GLCicnum	graphics input channel of canvas owner
/GLCgfnum	graphics output context of canvas owner
.)l
.pp
This information is provided by the client when the GL canvas is
created.  GL Canvases must be opaque in order for
clipping to work properly.  They also can't be retained because
our hardware has no way to render to anything other than the screen.
Setting /GLCanvas to true has the side
effect of enforcing opacity and also of turning off retainedness.
.pp
Damage notification works as for any canvas.  However
the \fIdamagepath\fP primitive has the side effect of validating
clip.  That action sets up the hardware clipping.  An alternative is to
add a primitive that validates clip.
The damagepath side effect is more elegant.
We found we did need
to add a \fIforcevalidateclip\fP primitive.  I
have a suspicion that this was needed only because of bugs in
the handling of \fBcv_reclip()\fP (see below) and I think we can
get rid of it.
.sh 2 "Inside the Server"
.pp
We added fields to the canvas data structure corresponding to the
dictionary keys listed above and the appropriate magic dictionary magic
to \fBserver/canvas.c\fP.
I also added the flag \fIhasglchild\fP to the canvas data structure.
.pp
GL Canvases receive special treatment in the following functions in
\fIgraphics/scene.c\fP.
.ip \(bu
When \fBcv_validate_clip()\fP is operating
on a GL canvas it calls a function that sets the hardware clipping.
This function takes three arguments: the canvas, the visible shape
and the clip shape.  Usage of these two shapes
depends upon the type of clipping hardware but both shapes are needed.
On hardware with clipping planes, we have to set the clipping planes,
even when clipping \*(NS canvases.  Since we don't currently use the
clipping planes to clip \*(NS canvases, this really only has to be
done when we are covering a GL canvas but there was no easy way to derive
that information.
.ip \(bu
In \fBcv_save_fragment()\fP the GL canvas
is added to a \fIreclip list\fP.  Calling cv_save_fragment() is an
indication that the canvas's visible region is being reduced.  The reclip
list is very like the damage list even to the extent of using the
\fIindamqueue\fP and \fIdamnext\fP fields of the canvas.
.ip
After every place where cv_save_fragment is applied to the intersecting
canvases the function \fBcv_reclip()\fP is called.  This calls
cv_validate_clip() for each canvas in the reclip list to reflect the
reduced visibility of the canvas.
This must happen before damage is distributed to avoid the possibility
of an asynchronous GL client damaging a newly
restored window.
The call to cv_reclip is placed to ensure that
the pixrects have previously been validated.
.ip \(bu
In \fBcv_unmap()\fP if we are unmapping a GL canvas we have to set the
clipping hardware to deny the client any access to the screen.  This has
to happen
\fIbefore\fP \fBcv_restore_fragment()\fP is applied to intersecting fragments
of the parent because cv_restore_fragment() might restore bits from a retained
canvas which would then be trashed by the asynchronous GL client.
In other words cv_invalidate_clip happens too late.
.ip \(bu
In \fBcs_insertcanvasabove()\fP if the canvas isn't moving but its
visible shape changes and the canvas is a GL canvas or has a GL child canvas
then I apply cv_save_fragment() to the difference between the old and the new
shapes and and cv_reclip().  This handles the situation when the
visible region of the GL canvas becomes smaller.
.ip \(bu
Also in \fBcs_insertcanvasabove()\fP if the GL canvas is moving we must
deny the client access to the screen.  We do this the same way as in
cv_unmap().
.ip \(bu
Lastly in \fBcs_insertcanvasabove()\fP we circumvent the pixel copying
optimization if a GL canvas is being moved or the canvas has a GL child.
This is not strictly
necessary but as the client needs to know the window has been moved
we have to send it a REDRAW.  The pixel copying is wasted.
.pp
In \fBdamagepath()\fP in \fIserver/shape.c\fP, we call cv_validate_clip()
for GL Canvases.
.sh 1 "Observations"
.pp
The support added to xnews to generate visibility change events for X
should make implementing GL canvases much easier.
.pp
Reduced visibility events must be distributed before damage events.
.pp
If I'd been a little smarter perhaps I could have made
cv_invalidate_clip() deny the GL client access to the screen.
Instead I added extra code at the places outlined above.  I did this
because cv_invalidate_clip is called from several places (e.g. cv_map)
where it was unnecessary for me to block the client's access to
the screen.  Perhaps NeWS doesn't even need cv_invalidate_clip() at
these places.  I think its use needs investigating.
.pp
We need to save data from the window-id planes for save-behinds.
This data is per-pixel display mode information as well as the
clipping information.  Thus we need additional additional pixel
memory in retained canvase buffers.  This will also be needed when
we start using the clipping
planes to clip \*(NS canvases. Encapsulating the
code that allocates a retained canvas and saves and restores the
bits as functions will help reduce the widespread nature of the changes.
In NeWS Release 1.1 I had to hit every place where
rop was called to operate on retained canvases.
.pp
Normally GL clients draw so fast that they don't care about such
optimizations as retained canvases and moves by pixel copying.
Nevertheless there is a class of clients for whom redraws are
slow enough that these would be useful.  A hint to the server
that pixel copying is useful would be good.



