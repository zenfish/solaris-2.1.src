#ident "@(#)Xio.c	1.20 92/01/27 LIBX11SERVER SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * Xio.c
 *
 *	X input/output buffer manipulation
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <NeWS/psio.h>
#include <palloc/palloc.h>
#include <X11/X.h>
#define NEED_EVENTS
#include <X11/Xproto.h>
#include <X11server/dixstruct.h>
#include <nucleus/account.h>

/* 
 * BufferSize - the default i/o buffer size in palloc pages.  Note
 *	that this must be at least as big as sizeof(ConnectionBuffer)
 *	[not that you would EVER want to make it that small].
 * BufferSizeWaterMark - if a buffer grows bigger than this (in pages),
 *	it will be freed rather than putting it on the free list when
 *	we are done with it.
 * MaxFreeBufferCount - the maximum number of free buffers to hang on to.
 * MAXBUFSIZE - the biggest buffer allowable in long words.  The X11 protocol
 *	hardwires this to a maximum of 32K.
 */
#define BufferSize		1
#define BufferSizeWaterMark	2
#define MaxFreeBufferCount	4
#define MAXBUFSIZE		0xFFFF		/* max CARD16 */


/*
 * Free buffer list
 */
static ConnectionBufferPtr FreeBuffers = (ConnectionBufferPtr) NULL;
static int FreeBufferCount;


/*
 * The basic idea with all of this code is to minimize the number
 * of IO buffers.  IO buffers rarely stay full for very long, and
 * can almost always be shared between clients.  This code also doesn't
 * distinguish between input and output buffers.
 *
 * When the client is using the shared memory transport, the IO buffers
 * are still used for socket IO and overflow handling.
 */




/***********************************************
 * Generic Buffer Mgmt.
 ***********************************************/

/*
 * Note that we put the ConnectionBuffer struct, and the buffer memory
 * on the same page.  They are in contiguous memory.
 */

/*
 * Allocate a new buffer, and ConnectionBuffer struct.
 */
static ConnectionBufferPtr
AllocateBuffer(client)
    ClientPtr client;
{
    ConnectionBufferPtr buf;

    if (buf = FreeBuffers) {
	FreeBuffers = buf->next;
	FreeBufferCount--;
    } else {
	buf = (ConnectionBufferPtr) page_alloc(BufferSize);
	if (!buf)
	    return (ConnectionBufferPtr) NULL;
	buf->buf = (unsigned char *) buf + sizeof(ConnectionBuffer);
	buf->size = BufferSize * PAGE_SIZE - sizeof(ConnectionBuffer);
	MA_create(interpreter_family, x_io_buffer, (BufferSize * PAGE_SIZE));
    }
    return buf;
}



/*
 * Free the buffers that a client is currently using.  If this buffer
 * is bigger than the useful buffer size (BufferSizeWaterMark), or we
 * already have too many unused buffers, just free it.
 */

static void
FreeBuffer(buf, f)
    ConnectionBufferPtr *buf;
    PSFILE *f;
{
    ConnectionBufferPtr o;

    assert(!f || (*buf)->buf == psio_buffer(f));

    /*
     * Zero the clients ConnectionBuffer pointer (input or output) and
     * set the psio buffer pointer to NULL.
     */
    o = *buf;
    *buf = (ConnectionBufferPtr) NULL;
  
    if (f)
	psio_setbuffer(f, (char *) NULL, 0);
    
    /*
     * If we already have too many spare buffers, free this one, OR
     * if this buffer is too big, free it.
     */
    if ((FreeBufferCount >= MaxFreeBufferCount)
	|| ((o->size + sizeof(ConnectionBuffer))
		> (BufferSizeWaterMark * PAGE_SIZE))) {
	MA_destroy(interpreter_family, x_io_buffer,
		o->size + sizeof(ConnectionBuffer));
	page_free(btod(o));
    } else {
	FreeBufferCount++;
	o->next = FreeBuffers;
	FreeBuffers = o;
    }
    return;
}


/*
 * Expand the buffer to at least 'newsize' bytes.  Also adjusts all the
 * psio fields in the PSFILE struct.
 */
static int
ExpandBuffer(buf, f, newsize)
    ConnectionBufferPtr *buf;
    PSFILE *f;
    int newsize;
{
    int offset;
    int expand;
    int numpages;
	    
    assert(psio_bufsize(f) == (*buf)->size);
    assert(psio_buffer(f) == (*buf)->buf);

    numpages = ((newsize + sizeof(ConnectionBuffer)) + PAGE_SIZE - 1)/PAGE_SIZE;
    newsize = numpages * PAGE_SIZE - sizeof(ConnectionBuffer);
    expand = newsize - (*buf)->size;
    assert(expand > 0);

    (*buf) = (ConnectionBufferPtr) page_realloc(btod(*buf), numpages);
    if (!(*buf)) {
	return -1;
    }
    (*buf)->buf = (unsigned char *) (*buf) + sizeof(ConnectionBuffer);
    (*buf)->size = newsize;

    offset = psio_bufptr(f) - psio_buffer(f);
    assert(offset >= 0);

    if (psio_writefile(f)) {
	psio_availoutputbytes(f) += expand;
    }
    psio_bufsize(f) = (*buf)->size;
    psio_buffer(f) = (*buf)->buf;
    psio_bufptr(f) = psio_buffer(f) + offset;

    MA_adjust(interpreter_family, x_io_buffer, expand);
    return 0;
}



/***********************************************
 * Output Handling
 ***********************************************/

int padlength[4] = {0, 3, 2, 1};



static int
OutputSpaceNeeded(client, len)
    ClientPtr client;
    int len;
{
    PSFILE *outf;

    outf = client->outfile;

    /*
     * If we don't have enough room in the buffer, try flushing
     * it, and if that doesn't make enough room, expand it.
     */
    if (psio_availoutputbytes(outf) < len) {
	psio_clearblockok(outf);
	psio_flush(outf);
	if (psio_error(outf)) {
	    MarkClientException(client);
	    return(-1);
	}

	/*
	 * last resort - expand buffer to be big enough to hold
	 * everything that is in it, plus the new data
	 */
	if (psio_availoutputbytes(outf) < len) {
	    if (ExpandBuffer(&client->output, outf,
			len + psio_bytesoutput(outf)) < 0) {
		return (-1);
	    }
	}
    }
    return 0;
}



/*
 * Write data to a client's normal display connection
 *
 * Uses, creates, and grows buffers as needed.
 */
int
WriteToClient(client, count, buf)
    ClientPtr client;
    unsigned int count;
    unsigned char *buf;
{
    int plen = padlength[count & 3];
    long pad = 0;
    PSFILE *outf;
    int ret = 0;

    assert(client->clientXInitDone);
    outf = client->outfile;

    if (!outf) {
	MarkClientException(client);
	return(-1);
    }

    if (EnsureOutputBuffer(client))
	return -1;
    assert(client->output);

    if (OutputSpaceNeeded(client, count + plen)) {
	MarkClientException(client);
	return -1;
    }

    /* sanity checks */
    assert(client->output->buf == psio_buffer(outf));
    assert(client->output->size == psio_bufsize(outf));

    /* write data */
    if ((ret = psio_write(buf, count, 1, outf)) <= 0) {
	MarkClientException(client);
	return (-1);
    }
    if (plen && !psio_write((unsigned char *)&pad, plen, 1, outf)) {
	MarkClientException(client);
	return (-1);
    }
    return ret;
}


/*
 * All events and error go through this routine.  Even when we are
 * using shared memory xlib, we write them on the display connection
 * like usual.
 */
void
WriteEventsToClient(pClient, count, events)
    ClientPtr	pClient;
    int		count;
    xEvent	*events;
{
    extern void (* EventSwapVector[]) ();

    if(pClient->swapped) {
	int	i;
	xEvent	eventTo, *eventFrom;

	for(i = 0; i < count; i++) {
	    eventFrom = &events[i];
	    /* Remember to strip off the leading bit of type in case
	       this event was sent with "SendEvent." */
	    (*EventSwapVector[eventFrom->u.u.type & 0177])
			(eventFrom, &eventTo);
	    WriteToClient(pClient, sizeof(xEvent), (char *)&eventTo);
	}
    } else {
	WriteToClient(pClient, count * sizeof(xEvent), (char *) events);
    }
}




/*
 * Flush this client's output buffers.  Free the buffer if it is now
 * empty.
 */
int
FlushClientOutput(client)
    ClientPtr client;
{
    PSFILE *outf;
    int res=0;

    outf = client->outfile;
    if (psio_writeable(outf) && psio_needsflush(outf) && !psio_error(outf)) {
	psio_clearblockok(outf);
	res = psio_flush(outf);
	if (!res) {
	    FreeBuffer(&client->output, outf);
	}
    }
    return res;
}





/***********************************************
 * Input Handling
 ***********************************************/


/*
 *
 * ReadRequestFromClient
 *    Returns one request in client->requestBuffer.  Return status is:
 *
 *    > 0  if  successful, specifies length in bytes of the request
 *    = 0  if  entire request is not yet available
 *    < 0  if  client should be terminated
 *
 *    The request returned must be contiguous so that it can be
 *    cast in the dispatcher to the correct request type.  Because requests
 *    are variable length, ReadRequestFromClient() must look at the first 4
 *    bytes of a request to determine the length (the request length is
 *    always the 3rd and 4th bytes of the request).
 */

int
ReadRequestFromClient(client)
    ClientPtr client;
{
    PSFILE *inf;
    xReq *request;
    int gotnow, needed;
    ConnectionBufferPtr input;

    /*
     * The dispatch loop MUST call EnsureInputBuffer before
     * calling us.  We just assume that we have an input buffer.
     */
    inf = client->infile;
    input = client->input;
    assert(psio_bufptr(inf) && client->input);
    assert(client->input->buf == psio_buffer(inf));
    assert(client->input->size == psio_bufsize(inf));

    psio_bufptr(inf) += input->lenLastReq;
    psio_availinputbytes(inf) -= input->lenLastReq;

    gotnow = psio_availinputbytes(inf);
    request = (xReq *) psio_bufptr(inf);

    /*
     * If we don't have a complete request in the buffer, try
     * to read some more data.
     */
    if ((gotnow < sizeof(xReq)) ||
	(gotnow < (needed = request_length(request, client)))) {

	/*
	 * Make sure that gotnow actually has at least a full
	 * xReq in it.  If it doesn't, then needed is probably
	 * full of garbage.  So reset needed to sizeof(xReq)
	 * if we don't have a full xReq header in the buffer.
	 */
	input->lenLastReq = 0;
	if ((gotnow < sizeof(xReq)) || (needed == 0))
	    needed = sizeof(xReq);
	else if (needed > (MAXBUFSIZE * sizeof(unsigned long)))
	    return (-1);

	/*
	 * if we have less than an xReq in the buffer, we assume that
	 * we won't have to expand the buffer (i.e. we assume that the
	 * minimum buffer size is greater than sizeof(xReq).
	 */

	/*
	 * Check to see if we have data in the buffer at the moment.
	 * If we do, move it to the front of the buffer.  Then check
	 * to see if the buffer is big enough to hold the request.
	 * Expand it if it isn't
	 */
	psio_protected(inf) = 0;
	if (gotnow > 0) {
	    if (psio_bufptr(inf) != psio_buffer(inf)) {
		xnewscopy(psio_buffer(inf), psio_bufptr(inf), gotnow);
		psio_bufptr(inf) = psio_buffer(inf);
	    }

	    if (needed > psio_bufsize(inf)) {
		/*
		 * Note that we reset "input" here.  ExpandBuffer may
		 * have moved it.
		 */
		if (ExpandBuffer(&client->input, inf, needed) < 0) {
		    return -1;
		}
		input = client->input;
		request = (xReq *) psio_bufptr(inf);
	    }

	    psio_protected(inf) = gotnow;
	}
	assert(psio_protected(inf) + psio_inputbytes(inf) >= needed);

	/*
	 * Try to read some data
	 */
	psio_clearblockok(inf);
	if (psio_filbuf(inf) >= 0) {
	    /*
	     * psio_filbuf returns the first char, so we just shove
	     * it back into the buffer
	     */
	    psio_bufptr(inf)--;
	    psio_availinputbytes(inf)++;

	    if (psio_protected(inf) > 0) {
		/*
		 * if there was protected data, reset the avail byte
		 * count - psio always sets this to the amount of *new*
		 * data read, which is wrong!!  See psio.c for more info.
		 */
		psio_availinputbytes(inf) += psio_protected(inf);
		psio_bufptr(inf) = psio_buffer(inf);
		psio_protected(inf) = 0;
	    }
	    gotnow = psio_availinputbytes(inf);
	    request = (xReq *) psio_bufptr(inf);
	    /*
	     * Now look and see if we have enough.  If not, return
	     */
	    if ((gotnow < sizeof(xReq)) ||
		(gotnow < (needed = request_length(request, client)))) {
		return 0;
	    }
	} else {
	    if (psio_eof(inf) || psio_error(inf)) {
		return -1;
	    } else {
		/*
		 * If we got to this point, there is nothing to read.
		 *
		 * If there was data in the buffer (protected) when we
		 * read, clean up the pointers (psio_filbuf mangles
		 * things pretty badly).
		 */
		psio_availinputbytes(inf) = psio_protected(inf);
		psio_bufptr(inf) = psio_buffer(inf);
		psio_protected(inf) = 0;
		return 0;
	    }
	}

    }
    if (needed == 0)
	needed = sizeof(xReq);
    input->lenLastReq = needed;
    client->requestBuffer = (pointer) request;
    return needed;
}



/*
 * Read data from client connection into buffer.  This is used when we
 * need to read a block of data that isn't in the form of an X11 request.
 * Primary use is in connection setup.
 *
 * Returns:
 *    > 0  if  successful, specifies length in bytes of the request
 *    = 0  if  entire request is not yet available
 *    < 0  if  error occured
 */
int
ReadClientInput(client, b, needed, blockok)
    ClientPtr client;
    unsigned char *b;
    int needed;
    int blockok;
{
    PSFILE *inf;
    int gotnow;

    if (EnsureInputBuffer(client))
	return -1;

    inf = client->infile;
    gotnow = psio_availinputbytes(inf);

    if (gotnow < needed) {

	if (psio_bufptr(inf) != psio_buffer(inf)) {
	    xnewscopy(psio_buffer(inf), psio_bufptr(inf), gotnow);
	    psio_bufptr(inf) = psio_buffer(inf);
	}

	if (needed > client->input->size) {
	    if (ExpandBuffer(&client->input, inf, needed))
		return -1;
	}

	psio_protected(inf) = psio_availinputbytes(inf);

	if (blockok)
	    psio_setblockok(inf);
	else
	    psio_clearblockok(inf);

	if (psio_filbuf(inf) >= 0) {
	    psio_bufptr(inf)--;
	    psio_availinputbytes(inf)++;

	    if (psio_protected(inf) > 0) {
		psio_availinputbytes(inf) += psio_protected(inf);
		psio_bufptr(inf) = psio_buffer(inf);
		psio_protected(inf) = 0;
	    }

	    gotnow = psio_availinputbytes(inf);
	    if (gotnow < needed) {
		assert(!blockok);
		return 0;
	    }
	} else {
	    if (psio_eof(inf) || psio_error(inf)) {
		return -1;
	    } else {
		assert(!blockok);
		return 0;
	    }
	}
    }

    assert(gotnow >= needed);
    xnewscopy(b, psio_bufptr(inf), needed);
    psio_bufptr(inf) += needed;
    psio_availinputbytes(inf) -= needed;

    return needed;
}

/*
 * Check to see if this client has an input buffer, and if it doesn't,
 * assign it one.
 */
int
EnsureInputBuffer(client)
    ClientPtr client;
{
    PSFILE *inf;
    ConnectionBufferPtr input;

    inf = client->infile;
    if (!psio_bufptr(inf)) {
	assert(!client->input);
	if (!(input = AllocateBuffer(client))) {
	    return -1;
	}
	psio_setbuffer(inf, input->buf, input->size);
	input->lenLastReq = 0;
	client->input = input;
    }
    return 0;
}

/*
 * Check to see if this client's input buffer is empty, and therefore
 * available for other use.  Intended to be called from the interpreter
 * when a client is being suspended.
 */
void
DropInputBuffer(client)
    ClientPtr client;
{
    PSFILE *inf;

    inf = client->infile;
    if (psio_availinputbytes(inf) == 0 && client->input) {
	FreeBuffer(&client->input, inf);
    }
    return;
}


static int
EnsureOutputBuffer(client)
    ClientPtr client;
{
    PSFILE *outf;
    ConnectionBufferPtr output;

    outf = client->outfile;

    if (!psio_bufptr(outf)) {
	assert(!client->output);
	if (!(output = AllocateBuffer(client))) {
	    MarkClientException(client);
	    return -1;
	}
	psio_setbuffer(outf, output->buf, output->size);
	psio_availoutputbytes(outf) = output->size;
	client->output = output;
    }
    return 0;
}

/**********************************************************************
 * Buffer look-ahead code
 *	Used to snoop into the buffer to perform batching of requests.
 *
 **********************************************************************/

/*
 * PendingRequest -
 *	Return a pointer to the next request if it is off the correct
 *	type.  DO NOT commit to the processing of this request.  This
 *	routine is only used for snooping purposes.  Return NULL if
 *	there is no more data pending.
 */
xReq *
PendingRequest(client, reqType)
    ClientPtr client;
    CARD8 reqType;
{
    PSFILE *inf;
    xReq *r;
    int avail;

    inf = client->infile;
    r = NULL;
    avail = psio_availinputbytes(inf) - client->input->lenLastReq;
    if (avail >= sizeof(xReq)) {
	r = (xReq *) (psio_bufptr(inf) + client->input->lenLastReq);
    }

    if (r && r->reqType == reqType && avail >= (int) request_length(r, client))
	return r;
    else
	return NULL;
}

/*
 * CommitThisRequest -
 *	Commit to handling this request (as opposed to just snooping it).
 *	Assume that the caller will have called us only if PendingRequest()
 *	has returned True;
 */
void
CommitThisRequest(client, req)
    ClientPtr client;
    xReq *req;
{
    assert(req);
    client->input->lenLastReq = request_length(req, client);
    client->requestBuffer = (pointer) req;
}


/*
 * FinishThisRequest -
 *	Commit to the processing of the last request.  All this means
 * 	is that you can't call ResetCurrentRequest for this request.
 */
void
FinishThisRequest(client)
    ClientPtr client;
{
    PSFILE *inf;

    inf = client->infile;
    psio_bufptr(inf) += client->input->lenLastReq;
    psio_availinputbytes(inf) -= client->input->lenLastReq;
    client->input->lenLastReq = 0;
}



/*****************************************************************
 * ResetCurrentRequest
 *    Reset to reexecute the current request, and yield.
 *
 *****************************************************************/

ResetCurrentRequest(client)
    ClientPtr client;
{
    extern int time_to_yield;

    assert(client->clientXInitDone);
    assert(client->input);
    client->input->lenLastReq = 0;
    time_to_yield = 1;
}




/***************************************
 * Client Cleanup Code
 ***************************************/

/*
 * free all io buffers that this client may point too.
 * used to clean up the client before it goes dies.
 */
void
FreeClientBuffers(client)
    ClientPtr client;
{
    int ifd, ofd;
    struct object fobj;

    if (client->output) {
	FreeBuffer(&client->output, client->outfile);
    }
    if (client->input) {
	FreeBuffer(&client->input, client->infile);
    }

    if (!is_ref_zero(client->connection)) {
	set_object_from_ref(&fobj, client->connection);
	close_file_object(&fobj, FALSE);
    }

    client->infile = NULL;
    client->outfile = NULL;
    decref(client->connection);
    zero_ref(client->connection);
    return;
}


/*****************************************
 * Utilities used by other code
 *****************************************/

/*
 * Return the maximum buffer size in long words
 *
 * The X11 protocol says that that this has to fit in 16 bits.
 */
unsigned short
MaxRequestSize()
{
    return MAXBUFSIZE;
}



/*********************************************
 * Reply buffer PreAllocation code
 *********************************************/

/*
 * GetReply - allocate a reply buffer of the specified type, with the
 * specified data space.
 *
 * Return pointer if succesful.  Return NULL if there has been an error.
 *
 */
caddr_t
_GetReply(client, len)
    ClientPtr client;
    int len;
{
    int plen = padlength[len & 3];
    caddr_t buf;
    PSFILE *outf;

    len += plen;
    outf = client->outfile;

    if (EnsureOutputBuffer(client))
	return 0;

    if (OutputSpaceNeeded(client, len)) {
	MarkClientException(client);
	return 0;
    }
	
    buf = (caddr_t) psio_bufptr(outf);
    psio_bufptr(outf) += len;
    psio_availoutputbytes(outf) -= len;
    return buf;
}

void
_UngetReply(client, len)
    ClientPtr client;
    int len;
{
    int plen = padlength[len & 3];
    PSFILE *outf;

    len += plen;
    outf = client->outfile;

    /* make sure it is safe to back up */
    if (psio_bufptr(outf) - len < psio_buffer(outf)) {
	assert(/* HELP! */ 0);
	psio_bufptr(outf) = psio_buffer(outf);
	psio_availoutputbytes(outf) = psio_bufsize(outf);
    } else {
	psio_bufptr(outf) -= len;
	psio_availoutputbytes(outf) += len;
    }
}
