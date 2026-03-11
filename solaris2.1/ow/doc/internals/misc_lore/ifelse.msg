From owen@bigmac Mon Mar 14 10:07:51 1988
From: owen@bigmac (Owen Densmore)
To: ikarus@babylon, sevans@window, ssp@polar, vmh@vmh
Subject: Re: ifelse chain

I think the "cond" discussion that went on over new-news is important
to capture.  Especially the last message from james.  Could you make
sure it is included in whereever we keep "Lore"?

Owen

==================================================================
>From jag@norquay Fri Mar 11 17:14:25 1988
From: James Gosling <jag@norquay>
Subject: Re: ifelse chain
To: new-NeWS@norquay

Here's another entry in the cond-test.  It's like Owen & Jerry's last
ones in that it uses forall to step through all the elements, except
instead of leaving a boolean or integer on the top of the stack to tell
it what to do on the next iteration, it puts the code to be executed
itself.  Notice the mind-bending self referentiality:

/XYZ     { exec { { exec null exit } } { { pop /XYZ load } } ifelse } def
/cond { % args array => args
	//XYZ				% args a nextproc
        exch {				% args nextproc ai
            exch exec			% args newnextproc
        } forall
	pop
} def

The "/XYZ load" in the definition of /XYZ should really be //XYZ except
that XYZ isn't defined yet...  I suppose that I could reach into the
array an build a loop.

XYZ contains the code to be executed the next time a test is to be
made, "exec null exit" gets executed in the clause after a true result,
"pop /XYZ load" gets executed in the clause after a false result -
which is setting up for the next test.


From jfarrell@jf Mon Mar 14 12:12:59 1988
From: jfarrell@jf (Jerry Farrell)
To: owen@bigmac
Subject: cond-test
Cc: new-NeWS@bigmac

In case you're keeping track of this for util.ps, here's the final version:

/XYZZY {
    exec { { exec null exit } } { { pop /XYZZY } } ifelse
} bind def

/cond {			% args array => args
    //XYZZY			% args a nextproc
    exch {			% args nextproc ai
	exch exec		% args newnextproc
    } forall
    pop
} bind def

//XYZZY 2 get 0 get 1 //XYZZY put    %  replace placeholder by a recursion

currentdict /XYZZY undef

Note that the self-referential 'put' has to happen *after* a bind --
the bind will try to recurse infinitely otherwise.

Timings:

1.27991 ms. to execute {{'true' {1 'pop'}} cond}
1.24054 ms. to execute {{'true' {1 'pop'}} cond}
2.05994 ms. to execute {{'false' badness 'true' {1 'pop'}} cond}
2.02057 ms. to execute {{'false' badness 'true' {1 'pop'}} cond}
2.69989 ms. to execute {{'false' badness 'false' badness 'true' {1 'pop'}} cond}
2.74017 ms. to execute {{'false' badness 'false' badness 'true' {1 'pop'}} cond}


