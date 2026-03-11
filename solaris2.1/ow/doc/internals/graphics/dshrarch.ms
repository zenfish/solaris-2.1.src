.de Ip
.IP \(bu 3
..
.ds CF "Sun Confidential
.TL
A Software/Hardware Architecture for Graphics and Windows
.AU
David S. H. Rosenthal
.NH
Introduction
.LP
Nola Donato asked me to respond to the paper she and Bob Rochetti wrote
called
.I
Foundation Graphics Library Position Paper,
.R
and my response takes the form of a complete alternative proposal.
I believe that the concept of a Foundation Graphics Library represents an
attempt to treat the symptoms of a problem,
so I start by identifying the problem I believe needs to be solved.
.NH
The Problem
.LP
The major problem may be stated as:
.QP
Sun is committed to providing its customers with a number N of application
programming interfaces (APIs) covering graphics and windows functionality.
Providing these APIs across the range of M displays in Sun's current and
planned product line requires NxM ports.
Further,  to provide a given API on a given display on each of the P systems
it can be plugged into with the optimum performance requires NxMxP laborious
hand-tunings of the software to the configuration.
Sun does not have the resources to do all this work.
.LP
Donato and Rochetti's approach to solving this problem is to invent a single
API,  in terms of which each of the higher-level APIs must be implemented.
This reduces the effort from NxMxP to N+MxP.
They then expose this API to the customers, in an attempt to solve an
unrelated problem,  namely:
.QP
Some of Sun's customers demand a low-level,
non-standard API,
in the belief that this can provide them with higher performance by getting
their application ``closer to the hardware''.
.NH
A Critique
.LP
The following assumptions underlie Donato and Rochetti's approach:
.IP a) 3
That the number (M) of display hardware options with incompatible interfaces
will continue to increase and,
implicitly,
that this is a good thing.
.IP b) 3
That the number (N) of supported APIs will continue to increase and,
implicitly,
that this is a good thing.
.LP
In the current organization,
(a) is likely to be true,
because the cost of porting the software to a new,
incompatible display is not borne by the group developing the display.
However,
this is not a good thing and neither is the proliferation of incompatible
hardware that it leads to.
It is as if every new CPU chip Sun built achieved its speed by inventing a
wholly new instruction set.
Donato and Rochetti's answer to this is to provide each new chip with an
interpreter for a low-level language,
and translate all higher-level languages into this low-level one.
It reminds me irresistibly of the IBM/360 and /370 microcode.
.LP
Nor is proliferation of APIs a good thing.
Besides the engineering resources involved in developing a new API,
it requires support resources,
marketing resources,
and training resources,
all of which are in short supply.
.NH
An Architecture
.LP
Rather than passively accept the inevitability of proliferation,
as Donato and Rochetti do,
I would prefer to attack the problem directly by:
.Ip
Selecting a set of APIs which Sun will fully support in the future
with the best possible performance.
.Ip
Relegating other currently supported APIs to a ``second-class'' status,
in which they will continue to be supported but will not provide the
best possible performance.
.Ip
Develop an architectural interface which supports the ``first-class''
API with the best possible performance,
and enforce this interface for all future displays.
.LP
Fortunately,
the small set of first-class APIs can be easily identified.
They are the APIs that are sufficiently strong standards that Sun cannot
avoid supporting them,  namely X,
PHIGS (including PHIGS+ and PEX),
and PostScript.
X is currently defined as a byte-stream protocol,
but it will shortly also be defined on a shared-memory transport which will
provide better performance.
A similar evolution is likely for PEX and PostScript.
.LP
I propose that we leverage these developments,
and commit to the following four rules:
.IP 1. 3
The shared-memory X,  PEX and PostScript interfaces are
the boundary between the software and hardware that a new display product
must provide,
and the rest of the system.
.IP 2. 3
No interfaces below the level of these three are to be visible to customers.
.IP 3. 3
The performance of each display will be measured at the shared-memory
interface.
.IP 4. 3
The cost of developing,
testing and supporting these interfaces falls on the team developing each
new display product.
.LP
Each team may choose any combination of hardware and software it likes to
support them,
but must understand that using commonly available elements (such as the
routines that might be found in a Shapes-based Foundation Library,
and the X11/NeWS server from the Windows group) will greatly reduce
the costs of development,
testing and support.
.LP
In effect,
these rules say that the X/NeWS/PEX server is in the microcode of each
display product and that,
therefore,
no lower-level interface is necessary or possible.
.NH
Justification
.LP
This approach offers a number of advantages:
.Ip
Focus.
.IP
We will have to commit whole-heartedly to supporting standards.
We will no longer to be able to make a half-hearted attempt at
the standards while undermining their marketing message by saying
``of course,  if you want to go fast,  we have this non-standard
interface that you should really use''.
.Ip
Architectural Stability.
.IP
Since the interfaces to which we would be committing are externally
defined,
we would be able to avoid the temptation to evade design issues by
changing the interfaces.
This temptation has typically wasted much of the time Sun spends
on design.
.Ip
Maximum Scope for Innovation.
.IP
Committing to a low-level interface such as Shapes prevents the use
of hardware to accelerate functions above the interface.
At present,
Lego accelerates the Shapes part of X/NeWs so much that further
acceleration would be unnoticeable;
the bottleneck is at the higher levels.
In Donato and Rochetti's scenario,
we would be unable to use special-purpose hardware (such as the X-card,
see below) to attack this bottleneck.
.Ip
Maximum Performance
.IP
It is becoming evident that the write pipelines and caching strategies
of future SPARC implementations will impose long latencies on communications
between the CPU(s) and display hardware.
For example,
on SunDragon a read of a register on an S-bus card is the equivalent of
at least 60 instructions.
Thus,
the protocols that will be used to communicate between CPUs and future
display hardware should be designed to cope with long latencies.
Fortunately,
the X,
PEX and NeWS protocols are designed for exactly that purpose;
they have to cope with network latencies.
We would be committing to interfaces that are well-suited to future hardware.
.NH
A Family of Products
.LP
To illustrate the application of this architecture in practice,
consider a family of S-bus graphics options:
.Ip
A dumb 8-bit frame buffer with an X/NeWS/PEX server supporting shared-memory
transport.
.Ip
A 8-bit frame buffer with Lego and an X/NeWS/PEX server supporting shared-memor
y
transport.
.Ip
An ``X-card'',  a hypothetical card containing say 8M of DRAM,
a single-chip SPARC (the Phillips or Sunergy chips) and a single-chip Lego.
The X/NeWS/PEX server runs on the board itself,
using some of the board's DRAM for the shared-memory transport.
Another part of the DRAM is used to refresh the video.
.Ip
A ``PEX-card'',  a similar card containing more memory and some 3D support
hardware.
The X/NeWS/PEX server would run on-board with better 3D performance.
.Ip
A modified version of Hawk,
in which the display list in main memory was reformatted to match the PEX
shared-memory interface.
The X/NeWS/PEX server would run on (one of) the workstation's CPU(s),
but would not be involved in structure traversal,
which would be performed by the Hawk itself.
.LP
Note that from the client's point of view,
the only difference between these systems is their performance.
In each case,
the client writes to and (much less frequently) reads from shared memory.
The client neither knows nor cares how the data is read from this memory,
nor what is done with it thereafter.
.LP
Note also that products such as the X-card or PEX-card cannot provide the
Shapes interface efficiently.
The low-level rendering interface in the X/NeWS server on these cards is
not accessible to the workstation's CPU.
Nor is it clear to me how an existing or improved Hawk would provide this
interface.
.LP
In this environment,
supporting a new display option requires 2 ports (X/NeWS and PEX) and 2*P
tunings.
Moreover,
in the case of display options such as the X-card or PEX-card,
the scope for tuning the software to the system is very limited.
The clients simply write X or PEX or NeWS protocol into memory on the S-bus.
Because the X/NeWS/PEX server runs on the board,
it should be largely unaffected by the system into which it is plugged.
.NH
Supporting Existing APIs
.NH 2
GKS & GPCI
.LP
Both GKS and GPCI,
as second-class APIs,
can be adequately supported by porting them to use the immediate-mode
capabilities of PEX.
They would then need no effort to port to new displays.
.NH 2
Pixrects/Pixwins
.LP
In the current X/NeWS system,
pixrect/pixwin programs are supported using the existing kernel support.
They access the display hardware (such as Lego) directly and thus require
effort to port to new displays.
.LP
Fortunately,
the shared-memory X facilities provide an alternative means for supporting
them.
We can develop a pixrect library that opens a shared X11 pixmap and operates
on it as if it were the screen.
Some minimal kernel support keeps track of the ioctl() calls that size and
position windows within this pixmap,
and of the page faults that indicate parts of it are dirty.
The X server copies the contents of the dirty parts of this pixmap to actual
X windows as appropriate.
In this way,
we can support old Sunview clients without needing extensive kernel support,
white boundaries around them,
or requiring their windows to be on top.
The cost is that Sunview programs will always see a dumb memory FB
and will not benefit from hardware acceleration.
But this is,
after all,
a second-class API.
.NH
Preparing for Future APIs
.LP
X,
PEX,
and NeWS are not adequate for all possible uses.
We can reassure the customers who want a low-level interface for performance
by pointing out that the interfaces we are offering are directly supported by
the higher-end hardware;
there is no lower-level interface.
.LP
But there will be new standards for us to support.
Although we should choose carefully,
some other standards (perhaps Renderman?) will also need to be supported
at the first-class level.
When this happens,
we should define a shared-memory interface for them (or use an existing one)
and support them in the same way.
The fact that this is a fairly expensive way to suport them will act as
an impediment to rash adoption of new standards as first-class interfaces.
.NH
A Caveat
.LP
The normal way to express an interface in Sun's architecture would be as
a procedural interface to a shared library.
The reason for choosing a shared data representation instead of (or more
accurately,
as well as) a procedural one is that the performance requirements of
these interfaces are such that procedure call overhead in the interface
is not tolerable.
.NH
Conclusion
.LP
By deciding on a small number of APIs to support as first-class interfaces,
by supporting other interfaces in terms of them,
and by committing to their expression in shared-memory form as the interface
to display option products (without regard as to whether these products actuall
y
support these interfaces in hardware,
``microcode'',
or software),
the load of supporting new displays can be kept to a manageable level.
In particular,
this approach makes the full costs of incompatible interfaces fall on the group
proposing the incompatibility.
This approach also assigns the correct role to a Foundation Library such as
Shapes;
that of a resource on which the developers of new display options can call to
provide their products with well-tested,
high-performance and time-to-market code.
