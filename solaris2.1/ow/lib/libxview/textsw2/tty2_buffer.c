#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_buffer.c 1.10 92/02/24";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * tty2_buffer.c  -- handles all the buffer create/destroy needs for the pty
 * based buffers.
 * 
 * this module is intended to provide the logic needed to manage the buffers
 * that are used for the pty interaction. the buffer scheme is standard
 * circular buffering. the last valid buffer points to the first buffer in
 * the chain. (this may be an overdone scheme for the needs of the pty
 * driver, but better safe than sorry in the future, IMHO.)
 * 
 * the read buffer pointer always points to the next available char.
 * 
 */

#include <xview_private/txt2_impl.h>

extern int      errno;

/*
 * the two routines below are used to create and destroy buffers. they don't
 * have understanding of the linking of the buffers.
 */
static int
tty2_buffer_create(bufptrptr, bufsize)
    Tty_pty_buf   **bufptrptr;
    int             bufsize;
{
    Tty_pty_buf    *pbuf;
    char           *buffer;

    /* see if we can allocate space needed and initialize it */
    pbuf = txt2_alloc(Tty_pty_buf);

    if (pbuf == NULL)
	return TTY_ERR_NO_MEMORY;

    buffer = (char *) txt2_calloc(1, bufsize);

    if (buffer == NULL) {
	xv_free(pbuf);
	return TTY_ERR_NO_MEMORY;
    }
    /* we have the memory, link it up and initialize buffer struct  */
    /* (note that calloc() has cleared up most of what we need)	 */
    pbuf->is_active = FALSE;
    pbuf->max_buf_size = bufsize - 1;	/* playing it safe.. */
    pbuf->cur_char = &buffer[0];
    pbuf->last_char = &buffer[bufsize - 1];
    pbuf->buffer = buffer;

    /* return the package to the customer */
    *bufptrptr = pbuf;

    return TTY_SUCCESS;
}

static void
tty2_buffer_destroy(bufptr)
    Tty_pty_buf    *bufptr;
{
    /* do a little error checking.. (very little) */
    if (bufptr != NULL) {

	/* free the allocation of space */
	xv_free(bufptr->buffer);
	xv_free(bufptr);
    }
}




/*
 * the following routines are used to the global buffer creation and
 * destruction for the needs of the ttysw code. the creation code uses
 * default values that are found in the include file <xview/txt2_impl.h>.
 */

Pkg_private int
tty2_buffer_init(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *tbuf, *lbuf;
    int             count;
    int             status;

    /* create the read buffers (backward) */
    for (count = 0; count < DEF_PTY_R_BUFS; count++) {

	status = tty2_buffer_create(&tbuf, DEF_PTY_R_SIZE);

	/* this is the one time I condone use of gotos! */
	if (status != TTY_SUCCESS)
	    goto error_clean;

	tbuf->next_buffer = ttysw->first_read;
	ttysw->first_read = tbuf;
    }

    /** init the first buffer that we can get to */
    ttysw->cur_read = ttysw->first_read;

    /** forward number and link the buffers */
    for (tbuf = ttysw->first_read, count = 1;
	 tbuf != NULL;
	 tbuf = tbuf->next_buffer, count++) {
	tbuf->buf_number = count;
	lbuf = tbuf;
    }

    /* close the loop of the buffers */
    lbuf->next_buffer = ttysw->first_read;


    /* create the write buffers (backward) */
    for (count = 0; count < DEF_PTY_W_BUFS; count++) {

	status = tty2_buffer_create(&tbuf, DEF_PTY_W_SIZE);

	/* this is the one time I condone use of gotos! */
	if (status != TTY_SUCCESS)
	    goto error_clean;

	tbuf->next_buffer = ttysw->first_write;
	ttysw->first_write = tbuf;
    }

    /** init the first buffer that we can get to */
    ttysw->cur_write = ttysw->first_write;

    /** forward number and link the buffers */
    for (tbuf = ttysw->first_write, count = 1;
	 tbuf != NULL;
	 tbuf = tbuf->next_buffer, count++) {
	tbuf->buf_number = count;
	lbuf = tbuf;
    }

    /* close the loop of the buffers */
    lbuf->next_buffer = ttysw->first_write;

error_clean:

    /* kill off anything that is partial completion of job */
    if (status != TTY_SUCCESS)
	tty2_buffer_terminate(ttysw);

    return status;		/* note that there is *still* one return! */
}

/*
 * terminate any buffers that we have accumulated
 */
Pkg_private void
tty2_buffer_terminate(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *tbuf, *nbuf;

    /* Free the read buffers */
    if (ttysw->first_read) {
	tbuf = ttysw->first_read;
	do {
	    nbuf = tbuf->next_buffer;
	    tty2_buffer_destroy(tbuf);
	    tbuf = nbuf;
	} while (tbuf != NULL && tbuf != ttysw->first_read);
	ttysw->first_read = NULL;
    }
    ttysw->cur_read = NULL;	/* no dangling pointers, thank you! */

    /* Free the write buffers */
    if (ttysw->first_write) {
	tbuf = ttysw->first_write;
	do {
	    nbuf = tbuf->next_buffer;
	    tty2_buffer_destroy(tbuf);
	    tbuf = nbuf;
	} while (tbuf != NULL && tbuf != ttysw->first_write);
	ttysw->first_write = NULL;
    }
    ttysw->cur_write = NULL;	/* no dangling pointers, thank you! */
}


/*
 * these are the ones that deal with the reading and writting of the pty
 * connection. will expand as needed for current paridigm..
 * 
 * each of these returns status of success/failure (minimally)
 */

/*
 * stuff characters down the pty's throat
 */
Pkg_private int
tty2_write_bytes(ttysw, string, nbytes)
    Ttysw          *ttysw;
    char           *string;
    int             nbytes;
{
    int             status = TTY_SUCCESS;

    while (nbytes-- > 0 && status == TTY_SUCCESS)
	status = tty2_write_a_byte(ttysw, *string++);

    return (status <= SYSERR ? TTY_FAILURE : TTY_SUCCESS);
}

/*
 * read bytes back from the pty connection into the read buffers. this is
 * intended to be somewhat invisible to the external world.
 */
Pkg_private int
tty2_read_bytes(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *tbuf, *pbuf;
    short           done = FALSE;
    short           gotsome = FALSE;
    int             status = TTY_FAILURE;

    /* find the next unused buffer and start loading from pty */
    for (tbuf = ttysw->cur_read, pbuf = tbuf; tbuf->is_active;) {
	tbuf = tbuf->next_buffer;

	/* all buffers are used */
	if (tbuf == pbuf)
	    return TTY_ERR_NO_FREE_BUF;
    }

    /* load the buffers that we can until full or nothing more to read */
    do {
	/* clear then read the buffer */
	XV_BZERO(tbuf->buffer, tbuf->max_buf_size);

	status = read(ttysw->pfd, tbuf->buffer, tbuf->max_buf_size);

	if (status == SYSERR && errno == EWOULDBLOCK) {
	    /* nothing more out there */
	    done = TRUE;
	} else if ((status == SYSERR && errno == EIO) ||
		   tty2_exit_signalled == TRUE) {
	    /* end of file found, terminate */
	    ttysw->is_alive = FALSE;
	    status = TTY_ERR_PTY_EOF;
	    done = TRUE;
	} else if (status <= SYSERR) {	/* error in the read */
	    status = TTY_ERR_PTY_READ;
	    done = TRUE;
	} else {		/* we got something  */
	    tbuf->is_active = TRUE;
	    tbuf->num_used = status;
	    tbuf->cur_char = tbuf->buffer;
	    tbuf->last_char = tbuf->cur_char + tbuf->num_used;
	    gotsome = TRUE;
	    status = TTY_SUCCESS;
#ifdef DEBUG
	    printf("(tty2_read_bytes) read from pty: ");
	    txt2_debug_print_string(tbuf->buffer, tbuf->num_used);
#endif /* DEBUG */

	    /* setup for the next buffer, if there is more there */
	    tbuf = tbuf->next_buffer;

	    /* insure that this buffer is available */
	    if (tbuf->is_active)
		done = TRUE;
	}
    }
    while (status == TTY_SUCCESS && done == FALSE);

    return (gotsome ? TTY_SUCCESS : status);
}




/*
 * the following two routines are used to interact transparently with the
 * buffering mechanisms, a byte at a time.
 */
Pkg_private int
tty2_write_a_byte(ttysw, cchar)
    Ttysw          *ttysw;
    char            cchar;
{
    Tty_pty_buf    *tbuf = ttysw->cur_write;
    int             status = TTY_SUCCESS;

    *tbuf->cur_char = cchar;
    tbuf->is_active = TRUE;
    tbuf->num_used++;

    /* determine if we need to get another buffer */
    if (++tbuf->cur_char >= tbuf->last_char) {
	tbuf = tbuf->next_buffer;

	if (tbuf->is_active)
	    status = tty2_flush_write_buffers(ttysw);
    }
    return status;
}

#ifdef NOTUSED
Pkg_private int
tty2_read_a_byte(ttysw, pchar)
    Ttysw          *ttysw;
    char           *pchar;
{
    Tty_pty_buf    *tbuf = ttysw->cur_read;
    int             status = TTY_SUCCESS;

    if (tbuf->is_active == FALSE)
	status = tty2_read_bytes(ttysw);

    if (status == TTY_SUCCESS) {

	*pchar = *tbuf->cur_char;

	/* determine if we need to forward to another buffer */
	if (++tbuf->cur_char >= tbuf->last_char) {
	    tbuf->is_active = FALSE;
	    ttysw->cur_read = tbuf->next_buffer;
	}
    }
    return status;
}
#endif /* NOTUSED */

/*
 * This routine is used when the caller is getting bytes more directly. It
 * determines what the current pointer has been set to and returns a pointer
 * to the next stream of characters that are available to the caller. NULL
 * pointer indicates that passed/returned value invalid.
 * 
 * The use of this routine affords us a shortcut to calling tty2_read_a_byte()
 * for each character. See tty_actions for the usage in live action!
 */
Pkg_private int
tty2_read_buffer_ptr(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *tbuf = ttysw->cur_read;
    int             status = TTY_SUCCESS;

    /* if the passed ptr points to NULL we need to get next available buf */
    if (ttysw->cur_read_char == NULL) {

	/* see if there is a buffer available and point caller to it */
	if (tbuf->is_active == FALSE)
	    status = tty2_read_bytes(ttysw);

	if (status == TTY_SUCCESS) {
	    tbuf = ttysw->cur_read;
	    ttysw->cur_read_char = tbuf->cur_char;
	}
    } else {
	/* current buffer used up, see if there is another available */
	tbuf->is_active = FALSE;
	ttysw->cur_read = tbuf->next_buffer;
	tbuf = ttysw->cur_read;

	if (tbuf->is_active == FALSE)
	    status = tty2_read_bytes(ttysw);

	if (status == TTY_SUCCESS) {
	    tbuf = ttysw->cur_read;
	    ttysw->cur_read_char = tbuf->cur_char;
	} else
	    ttysw->cur_read_char = NULL;
    }

    return status;
}

/*
 * this routine clears out the write buffers and resets them for use.
 */
Pkg_private int
tty2_flush_write_buffers(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *tbuf = ttysw->first_write;
    int             status;

    do {
	/* no action if no usage */
	if (tbuf->is_active) {

	    status = write(ttysw->pfd, tbuf->buffer,
			   tbuf->num_used);

	    /* see if there were bytes written, and free buffer */
	    if (status > 0) {
		status = TTY_SUCCESS;
		tbuf->is_active = FALSE;
		tbuf->cur_char = tbuf->buffer;
		tbuf->num_used = 0;
	    } else		/* fold sys error to `generic' error */
		status = TTY_ERR_PTY_WRITE;

	    tbuf = tbuf->next_buffer;
	}
    }
    while (status == TTY_SUCCESS && tbuf->is_active);

    return status;
}


#ifdef NOTUSED
/*
 * routines used for debugging and buffer management
 */
tty2_buffer_print_stats(ttysw)
    Ttysw          *ttysw;
{
    Tty_pty_buf    *pbuf;
    short           done;

    /* print out the stats for the read buffers */
    printf("\n** read buffer stats for %x **\n", (void *) ttysw);

    for (pbuf = ttysw->first_read, done = FALSE;
	 !done; pbuf = pbuf->next_buffer) {

	printf("\tbuf%d: size(%4d) used(%4d) %-10s %s\n",
	       pbuf->buf_number, pbuf->max_buf_size, pbuf->num_used,
	       (pbuf->is_active ? "*active*" : "<inactive>"),
	       (pbuf == ttysw->cur_read ? "-current-" : ""));

	done = (pbuf->next_buffer == ttysw->first_read);
    }

    printf("\n** write buffer stats for %x **\n", (void *) ttysw);

    for (pbuf = ttysw->first_write, done = FALSE;
	 !done; pbuf = pbuf->next_buffer) {

	printf("\tbuf%d: size(%4d) used(%4d) %-10s %s\n",
	       pbuf->buf_number, pbuf->max_buf_size, pbuf->num_used,
	       (pbuf->is_active ? "*active*" : "<inactive>"),
	       (pbuf == ttysw->cur_write ? "-current-" : ""));

	done = (pbuf->next_buffer == ttysw->first_write);
    }

}
#endif /* NOTUSED */
