.SH
Window Grabber
.DS L
(formerly known as Window Helper)

Preliminary Design Discussion

July 26, 1988

.nf
.ta 1.2i
Jerry Evans	(jevans@syzygy)
James M. Putnam	(jputnam@raptor)
.fi
.DE
.SH
Introduction
.LP
With the advent of the X11/NeWS window system comes a problem: How do
high-performance graphics applications gain access to graphics hardware?
Window Grabber is a performance "back door" that allows a performance-sensitive
application to coexist peacefully with a protocol-based window
system.  This mechanism is also known as "direct canvas".  The proposed 
facility has two goals: communication between server and application and 
synchronization for access to shared hardware.  Additionally, if multiple
independent processes are to share hardware that can contain state 
information, provision must be made for the management of state context 
switching.
.LP
Protocol-based window systems provide for both of the above goals, with
varying degrees of effectiveness.  Synchronization is enforced by giving the
server exclusive access to graphics hardware.  Information
sharing is realized through the server protocol, with the disadvantage that
the information supplied is a snapshot of current state (that may have
changed by the time the information is received by the requesting
process).  Communication with a server via protocol can be expensive
in time, particularly if a server round-trip is needed to deliver the
requested data.
.LP
The server maintains information about all windows, and most processes
are content to draw through the server protocol. Some applications,
especially those which have knowledge about a particular accelerator,
must be permitted to directly access bits of graphics hardware.  For
the sake of generality, processes which can draw onto a dumb frame buffer
should also be supported.  If several processes directly access the same 
hardware, there must be some mechanism to manage accesses so that
consistency is maintained.
.LP
Window Grabber supplies information and synchronization for processes
that want to access individual windows directly.  In order to do this,
information about the target window's current position and size must
be made available to the interested process.  Further, information about
a window's clipping environment must be made available and some provision 
made for cursor maintenance.  There must be a reliable mechanism to explicitly 
grant and release access to shared hardware so that no process changes a 
window while another is accessing it.  Finally, the server must have a way 
to tell an interested process that the window attributes have changed.  
.LP
It is likely that an application will have two kinds of windows, ordinary 
(non-grabbed) windows and grabbed windows.  Window Grabber supplements normal 
protocol-based methods.  There are many operations, such as window creation 
and manipulation, that will be done by protocol request.  Window Grabber 
provides additional capabilities for graphics processes that need them.  
.LP
The initial development of Window Grabber will be for LEGO, but should be 
sufficiently general to work for the dumb frame buffer style of hardware.
Much of this document talks about mechanisms most appropriate to LEGO and
dumb frame buffer devices.
.SH
Initialization
.LP
Initialization is how a graphics process registers its intent to use
grabbed windows.  This area is concerned with the initialization of the
communication mechanism and can be accomplished through an extension 
to the server protocol.  Afterward, each window that is to be grabbed
must also be registered with the server, probably soon after create time.
This can also be done with a protocol extension and since it is done at 
most once for each window that the process wants to grab, protocol overhead 
is probably not significant.  Processes need not register all of their 
windows as grabbed. Input Only windows will never be registered as grabbed.
.SH
Termination
.LP
When a process wants to destroy a grabbed window, it will make a 
terminate request prior to the protocol request to destroy the window.  
This should be explicitly done for each grabbed window, to simplify
server bookkeeping.
.SH
Context Switching
.LP
If processes are to share hardware that contains state information, that
information must be maintained on a per process basis, similar to the
maintenance of individual process register contents at context switch time.  
.LP
For simple devices such as dumb frame buffers, no context switching is 
needed. For devices like LEGO, where graphics context is held in device 
registers, and only a single copy of those registers is maintained by the
device, a kernel-based context swapping mechanism will be required.
.LP
The implementation of Window Grabber for LEGO will use a segment driver
which is currently being developed by Sin-Yaw Wang. 
.SH
Synchronization
.LP
Server and window-grabbed process communication requires several forms 
of synchronization.  The server needs to know when a window-grabbed process
is modifying window contents, and a window-grabbed process needs to know when 
the server is modifying window position/size or clip list.  Likewise, if the
server and window-grabbed process use shared memory to communicate, the
window-grabbed process needs to know when the server is modifying 
shared information, such as the clipping list.  For LEGO, it is proposed 
that shared memory be used to hold binary semaphores (with System V semaphores 
as a backup), as well as per window information.  The binary semaphore is
used to signal availability of per window data. The System V semaphore is
used to block a window-grabbed process that has been locked out of the per 
window information, and to wake it up when the area is available.
.LP
When a window-grabbed process wants to render into a window, it will
attempt to acquire the corresponding per window area in shared memory.  This
can be done with an atomic test-and-set operation on the "available" 
semaphore.  If the "available" semaphore was not set, the window-grabbed 
process can continue.  The window-grabbed process checks a status word to
see if window information has changed since the last time it used this
window. If it was, the process updates local data structures and completes
the window operation.
.LP
If, however, the "available" semaphore was set when the window-grabbed
process tried to acquire it, the process blocks by waiting on a System V 
semaphore which will be signaled by the server upon completion.  It must 
re-acquire the "available" semaphore.  If the server tries to acquire the 
per window area prior to some modification of the window and is locked out, 
it signals a "wanted" semaphore and is guaranteed to acquire the per window 
area when the window-grabbed process has completed the sequence in progress.
.LP
When the window-grabbed process decides to give up the per window area
it checks the "wanted" semaphore, and if set, blocks.
.SH
Communications
.LP
A server and window-grabbed process can communicate through a shared memory 
region. This area contains the aforementioned semaphores and information about 
each grabbed window.  The server process is responsible for the 
initialization and maintenance of the common memory.  When an interested
graphics process creates a window (via protocol request to the server), it 
receives a "handle" to corresponding window information in the shared memory
area. 
.DS
struct window_info {
    SEMAPHORE	avail;
    SYSV_SEM	wanted;
    short	x,y,width,height;
    off_t	cliplist;
    .
    .
    .
};
.DE
.LP
The window-grabbed process does an mmap(2) to get a pointer to the window
information, and another to get a pointer to the clipping information.
If the window-grabbed process has more than one grabbed window, it may generate 
additional pointers into shared memory. Keeping the window information
separate from the clipping information allows easier management of shared
memory.  This means that a window-grabbed process will maintain a separate
mapping for the clip information, and must be prepared to remap that pointer
if the server relocates it.
.LP
The first part of the shared memory area contains an array of window_info
structures and the "handle" spoken of previously is an index into this array.
The remainder of the shared memory is occupied with clipping lists.
.SH
Conclusion
.LP
We have described a facility for the sharing of hardware between a window
system server and a graphics process, and suggested a collection of 
mechanisms and data structures for the implementation of that facility.
This facility does not address the problems associated with a software
cursor.  We feel that other requirements, such as the handling of the 
color map, may be infrequent enough to permit effective handling by the
server protocol.  We invite your comment on these and any other issues
raised in this discussion.
