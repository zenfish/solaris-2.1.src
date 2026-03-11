/*
 *  Tool Talk Message Passer (MP) - mp_session.cc
 *
 *  Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *  Implementation of the _Tt_session class.
 */
#include <util/tt_global_env.h>
#include <util/tt_host.h>
#include <mp/mp_global.h>
#include <mp/mp_message.h>
#include <mp/mp_mp.h>
#include <mp/mp_pattern.h>
#include <mp/mp_rpc.h>
#include <mp/mp_rpc_implement.h>
#include <mp/mp_session.h>
#include <mp/mp_desktop.h>
#include <mp/mp_xdr_functions.h>
#include <sysent.h>

#ifdef OPT_UNIX_SOCKET_RPC
#	include <sys/socket.h>
#	include <sys/un.h>
#endif // OPT_UNIX_SOCKET_RPC

/* 
 * Initializes some fields in the object. The "init" method must be
 * called prior to using any of the objects.
 */
_Tt_session::
_Tt_session()
{
	_env = _TT_ENV_LAST;
	_is_server = 0;		// default server mode
	_auth_level = _TT_AUTH_UNIX;
	_rpc_version = 0;
}


/* 
 * Destroys a session object by unadvertising it's id and then setting
 * all the pointer fields to 0 to allow reference counting to free any
 * unused storage.
 * 
 */
_Tt_session::
~_Tt_session()
{
	if (! _desktop.is_null()) {
		if (_is_server && _env == _TT_ENV_X11 && (_id.len() > 0)) {
			_desktop->close();
		}
	}
#ifdef OPT_UNIX_SOCKET_RPC
	if (_is_server && _socket_name.len()) {
		(void)unlink((char *)_socket_name);
	}
#endif
}



#ifdef OPT_UNIX_SOCKET_RPC
char * _Tt_session::
local_socket_name()
{
#define SPRFX "/tmp/.TT"

	if (_socket_name.len() == 0) {
		char *sname = (char *)malloc(_id.len() + strlen(SPRFX) + 1); 
		char *sc;

		sprintf(sname,"%s%s", SPRFX, (char *)_id);
		sc = sname;
		while (*sc) {
			if (*sc == ' ') {
				*sc = '_';
			}
			sc++;
		}
		_socket_name = sname;
		free(sname);
	}
	
	return((char *)_socket_name);
}


int
c_open_unix_socket(char *socket_name)
{
	int			sock;
	struct sockaddr_un	server_addr;

	sock = socket(AF_UNIX, SOCK_STREAM, 0);
	if (sock < 0) {
		return(-1);
	}
	server_addr.sun_family = AF_UNIX;
	strcpy(server_addr.sun_path, socket_name);
	if (connect(sock, (sockaddr *)&server_addr, sizeof(sockaddr_un)) < 0) {
		return(-1);
	}

	return(sock);
}

#endif // OPT_UNIX_SOCKET_RPC


/* 
 * Initializes a session. This causes the session procid to be advertised
 * (if in server mode) or if in client mode the session procid of the
 * current mp server will be found. Depending on the server mode, this
 * method will then set up the appropiate RPC environment to make the
 * session object useable.
 */
Tt_status _Tt_session::
c_init()
{
	_Tt_string	start_ttcmd;
	_Tt_string	prop;
	int		start = 2;
	Tt_status	status;
	int		fork_ok;

	if (env() == _TT_ENV_X11) {
		if (_displayname.len() == 0) {
			_displayname = _tt_global->xdisplayname;
		}
		_desktop = new _Tt_desktop();
		if (! _desktop->init(_displayname, _TT_DESKTOP_X11)) {
			return(TT_ERR_SESSION);
		}
		// SUN_TTSESSION_CMD provides a way of overriding the
		// standard options specified when tools auto-start
		// ttsession. For example, to switch from Classing
		// Engine format to xdr format for auto-start set
		// SUN_TTSESSION_CMD to "ttsession -X".

		if (getenv("SUN_TTSESSION_CMD")) {
			start_ttcmd = getenv("SUN_TTSESSION_CMD");
			start_ttcmd = start_ttcmd.cat(" -d ");
		} else {
			start_ttcmd = "ttsession -s -d ";
		}
		start_ttcmd = start_ttcmd.cat(_displayname);
	}
	prop = TT_XATOM_NAME;
	while (start > -6) {
		status = find_advertised_address(_address_string);
		if (status == TT_OK) {
			status = client_session_init();
		}
		// we try to ping the session twice to
		// give it reasonable time to start up.
		if (status == TT_OK) {
			status = ping();
			if (status == TT_ERR_NO_MATCH) {
				// means we got a version mismatch with the
				// ttsession
				return TT_ERR_NOMP;
			}
			if (status == TT_ERR_NOMP) {
				status = ping();
				if (status == TT_ERR_NO_MATCH) {
					return TT_ERR_NOMP;
				}
			}
			if (status == TT_OK ||
			    status == TT_ERR_INVALID) {
				if (env() == _TT_ENV_X11) {
					_desktop->close();
				}
				return(status);
			}
		}
		if (env() != _TT_ENV_X11) {
			// can't auto-start anything other
			// than an X tooltalk session
			return(TT_ERR_NOMP);
		}
		// attempt to start a new server
		fork_ok = (start >= 0);

		// We get two attemps to fork ttsession,
		// (start=2,start=0). In the first attempt, we check
		// for _SUN_TTSESSION being locked. However, since the
		// FCS OpenWindows 3.0 sometimes leaves the selections
		// locked, we don't check for locked selections the
		// second time.
		if (fork_ok && start > 0) {
			fork_ok = (! _desktop->prop_is_locked(prop));
		}
		sleep(1);
		if (fork_ok) {
			switch (system((char *)start_ttcmd)) {
			      case 0:
			      case 2:
				start = -1;
				continue;
			      default:
				_desktop->close();
				return(TT_ERR_NOMP);
			}
		} else {
			start--;
			if (start < -6) {
				// failed to contact or start a server
				_desktop->close();
				return(TT_ERR_NOMP);
			}
			sleep(2);
		}
	}

	return(TT_ERR_NOMP);
}


void _Tt_session::
desktop_event_callback()
{
	if (! _desktop->process_event()) {
		exit(0);
	}
}



Tt_status _Tt_session::
client_session_init_byid(_Tt_string id)
{
	Tt_status	st;
	
	
	if ((st = set_id(id)) != TT_OK) {
		return(st);
	}
	
	return(client_session_init());
}	

Tt_status _Tt_session::
client_session_init()
{		
	// this is a client of this session. Note that since this
	// function may be called in the server, we can't use
	// _tt_mp->in_server().
	//
	Tt_status err;
	int			rpc_init_done = 0;
	_Tt_host_ptr		lh;


	_is_server = 0;
	if (env() == _TT_ENV_X11 && _desktop.is_null()) {
		_desktop = new _Tt_desktop();
		if (! _desktop->init(_displayname, _TT_DESKTOP_X11)) {
			return(TT_ERR_NOMP);
		}
	}
	if (_address_string.len() == 0) {
		if (find_advertised_address(_address_string) != TT_OK) {
			return(TT_ERR_NOMP);
		}
	}
	if ((err = parsed_address(_address_string)) != TT_OK) {
		_address_string = (char *)0;
		return(err);
	}
	if (! _tt_global->find_host(_hostaddr, _host, 1)) {
		return(TT_ERR_NOMP);
	}

	if (_id.len() == 0) {
		(void)set_id();
	}

#ifdef OPT_UNIX_SOCKET_RPC
	if (_tt_global->get_local_host(lh)) {
		if (lh->stringaddr() == _host->stringaddr()) {
			_u_sock = c_open_unix_socket(local_socket_name());
			if (_u_sock != -1) {
				_rpc_client = new _Tt_rpc_client(_u_sock);
				if (_rpc_client->init(lh, _rpc_program,
						      _rpc_version,
						      _server_uid,
						      _auth_level)) {
					rpc_init_done = 1;
				}
			}
		}
	}
#endif	// OPT_UNIX_SOCKET_RPC
	if (! rpc_init_done) {
		_rpc_client = new _Tt_rpc_client();
		if (! _rpc_client->init(_host, _rpc_program, _rpc_version,
					_server_uid, _auth_level)) {
			return(TT_ERR_NOMP);
		}
	}

	return(TT_OK);
}


_Tt_string & _Tt_session::
id()
{
	return(_id);
}


/* 
 * Verifies that the server side of the session is alive and is a
 * ToolTalk session. Currently this is done by first invoking rpc
 * procedure 0 to see if the session is responding to rpc requests. If
 * that succeeds then we invoke rpc procedure TT_RPC_VRFY_SESSION which
 * is a reasonably large number. The reply to this procedure should be
 * the session id of the session we're talking to. This is a fairly good
 * (but not foolproof!) method of verifying that this is a ToolTalk
 * session. 
 *
 * The mp_version_error variable is an out-of-band way of finding out if
 * the failure was due to a version mismatch.
 */
static int mp_version_error;
Tt_status _Tt_session::
ping()
{
	Tt_status	is_live;
	_Tt_string	sid;
	
	mp_version_error = 0;
	is_live = call((int)TT_RPC_NULLPROC,
		       (xdrproc_t)xdr_void, 0,
		       (xdrproc_t)xdr_void, 0);
	if (is_live==TT_OK &&
	    (is_live = call((int)TT_RPC_VRFY_SESSION,
			    (xdrproc_t)xdr_void, 0,
			    (xdrproc_t)tt_xdr_string,
			    (char *)&sid))==TT_OK) {
		if (has_id(sid)) {
			return(TT_OK);
		} else {
			return(TT_ERR_NOMP);
		}
	}
	if (is_live == TT_ERR_NOMP && mp_version_error) {
		is_live = TT_ERR_NO_MATCH;
	}
	return(is_live);
}



Tt_status _Tt_session::
call(int rpc_proc,
     xdrproc_t xdr_arg_fn, char *arg,
     xdrproc_t xdr_res_fn, char *res,
     int timeout, int rebind)
{
	clnt_stat		rpc_status;
	int			retry;
	int			tmout;

	if (_rpc_client.is_null()) {
		return(TT_ERR_INTERNAL);
	}
	retry = 0;

	if (timeout == -1) {
		switch (rpc_proc) {
		      case TT_RPC_HDISPATCH:
		      case TT_RPC_HUPDATE_MSG:
			rebind = 1;
			/* fall through */
		      case TT_RPC_DISPATCH_2:
		      case TT_RPC_UPDATE_MSG_2:
		      case TT_RPC_MSGREAD_2:
			tmout = -1;
			break;
		      default:
			tmout = TT_RPC_TMOUT;
			break;
		}
	} else {
		tmout = timeout;
	}

	retry = 1;
	while (retry >= 0) {
		rpc_status = _rpc_client->call(rpc_proc, xdr_arg_fn, arg,
					       xdr_res_fn, res, tmout);
		switch (rpc_status) {
		      case RPC_SUCCESS:
			return TT_OK;
		      case RPC_CANTRECV:
			return TT_ERR_NOMP;
		      case RPC_VERSMISMATCH:
		      case RPC_PROGVERSMISMATCH:
			// the fn ping wants to know about this error
			mp_version_error = 1;
			return TT_ERR_NOMP;
		      case RPC_TIMEDOUT:
			if (tmout == 0 || tmout == -1) {
				// rpc always returns a timeout error if we're
				// in message-passing mode
				return TT_OK;
			} else {
				// network errors
				return TT_ERR_NOMP;
			}
		      case RPC_CANTSEND:
			if (!rebind) {
				return(TT_ERR_NOMP);
			}
			retry--;
			if (retry < 0) {
				return(TT_ERR_NOMP);
			}
			// try to rebind _rpc_client and try again
			if (! _rpc_client->init(_host, _rpc_program,
						_rpc_version,
						_server_uid,
						_auth_level)) {
				return(TT_ERR_NOMP);
			}
			continue;
		      case RPC_PROCUNAVAIL:
			return TT_ERR_NO_MATCH;
		      case RPC_AUTHERROR:
			return TT_ERR_INVALID;
		      default:
			return TT_ERR_INTERNAL;
		}
	}

	return(TT_ERR_NOMP);
}


/* 
 * Tries to find the procid of the current session and sets it to be the
 * default session id. If a procid is not found then an error is
 * returned. 
 */
Tt_status _Tt_session::
find_advertised_address(_Tt_string &session_addr)
{
	switch (env()) {
	      case _TT_ENV_NSE:
		return(TT_ERR_UNIMP);
	      case _TT_ENV_X11:
		if (! _desktop->get_prop(TT_XATOM_NAME, session_addr)) {
			return(TT_ERR_NOMP);
		}
		return(TT_OK);
	      case _TT_ENV_PROCESS_TREE:
		if (_address_string.len() == 0) {
			session_addr = getenv(TT_XATOM_NAME);
		} else {
			session_addr = _address_string;
		}
		return(TT_OK);		
	      case _TT_ENV_LAST:
	      default:
		return(TT_ERR_NOMP);
	}
}


/* 
 * Returns a number indicating what type of session we're in.
 */
_Tt_env _Tt_session::
env()
{
	if (_tt_mp->in_server()) {
		if (_env == _TT_ENV_LAST && getenv("DISPLAY")) {
			_env = _TT_ENV_X11;
		}
		return(_env);
	} else if (_env != _TT_ENV_LAST) {
		return(_env);
	} else {
		if (getenv(TT_XATOM_NAME)) {
			return(_env = _TT_ENV_PROCESS_TREE);
		} else if (getenv("DISPLAY")) {
			return(_env = _TT_ENV_X11);
		} else {
			return(_TT_ENV_LAST);
		}
	}
}


/* 
 * Sets the advertising environment for the session. This affects how the
 * session id is advertised to potential clients.
 */
void _Tt_session::
set_env(_Tt_env session_env, _Tt_string arg)
{
	_env = session_env;
	switch (_env) {
	      case _TT_ENV_X11:
		_displayname = arg;
		break;
	      default:
		break;
	}
}


/* 
 * Registers a process with the MP server. If there were any pattern
 * registrations or ptype declarations made before joining the session
 * then all these requests are processed. If the procid that is
 * registering has the same RPC program (and host) as another one
 * currently registered then the currently registered one is unregistered
 */
Tt_status _Tt_session::
c_join(_Tt_procid_ptr &procid)
{
	Tt_status		status;
	Tt_status		rstatus;

	rstatus = call(TT_RPC_JOIN_SESSION,
		       (xdrproc_t)tt_xdr_procid,
		       (char *)&procid,
		       (xdrproc_t)xdr_int,
		       (char *)&status);
	return((rstatus == TT_OK) ? status : rstatus);
}




/* 
 * Removes this session's id from procid's session-scoped patterns. This
 * prevents this procid from receiving any further messages in this
 * session (unless it joins the session again).
 */
Tt_status _Tt_session::
c_quit(_Tt_procid_ptr &procid)
{
	Tt_status		status;
	Tt_status		rstatus;
		
	rstatus = call(TT_RPC_QUIT_SESSION,
		       (xdrproc_t)tt_xdr_procid, (char *)&procid,
		       (xdrproc_t)xdr_int, (char *)&status);
	return((rstatus == TT_OK) ? status : rstatus);
}



/* 
 * Returns the ToolTalk session id for the X session named by xdisp. Note
 * that no actual contact is attempted.
 */
_Tt_string _Tt_session::
Xid(_Tt_string xdisp)
{
	_Tt_string	id;
	_Tt_string	dtop_id;
	
	dtop_id = _desktop->session_name(xdisp);
	if (dtop_id.len() == 0) {
		return (char *)0;
	}
	id = id.cat(dtop_id);
	
	return(id);
}




void _Tt_session::
print(FILE *fs) const
{
	fprintf(fs,"_Tt_session::\n");
}


/* 
 * Used to set or get the address string of a session as well as set
 * appropiately the _rpc_version field of the session. If addr_string is
 * null, then parsed_address will set the address string of the session.
 * In this case, it sets _rpc_version to the default TT_RPC_VERSION. If
 * addr_string is not null then parsed_address will attempt to parse the
 * string and extract the information in it. In this case, if the
 * addr_string happens to be an fcs1 version of session addresses then
 * _rpc_version is set to 1, otherwise it is set to TT_RPC_VERSION.
 */
Tt_status _Tt_session::
parsed_address(_Tt_string &addr_string)
{
	char		session_host[16];
	char		strid[255];
	int		junk_version = 1;
	const char 	*fcs1_addr_format = "%d %d %d %d %u %s";
	const char 	*addr_format = "%d %d %d %d %u %s %d";
	
	//
	// Note: the fcs 1.0 version of tooltalk uses the first 6
	// fields in addr_format. Changing these first 6 fields
	// compromises binary compatibility with the 1.0 version.
	// Additional fields can be added at the end of addr_format as
	// long as if the parsing fails then the old format
	// (fcs1_addr_format) is tried.
	//
	_server_rpc_version = _rpc_version = TT_RPC_VERSION;
	if (addr_string.len() == 0) {
		// set address string
		if (_host.is_null()) {
			return(TT_ERR_NOMP);
		}
		if (_host->stringaddr().len() == 0) {
			return(TT_ERR_NOMP);
		}
		// put version number for format first (this is so we
		// can change the format later)
		sprintf(strid, "%02d ", _TT_XATOM_VERSION);
		sprintf(strid+3, addr_format,
			_pid,
			_rpc_program,
			junk_version,
			(int)_auth_level,
			_server_uid,
			(char *)_host->stringaddr(),
			_rpc_version);
		
		addr_string = strid;
	} else {
		// get (parse) address string
		
#ifdef SVR4
		// XXX: svr4 sscanf is weird if there isn't a space at the
		// end, it seems to return erroneous values for the
		// number of arguments it parsed. May be a bug that
		// needs to get investigated.
		char *str = (char *)(addr_string.cat(" "));
#else
		char *str = (char *)addr_string;
#endif
		// check version number of format first

		// XXX: note that if _TT_XATOM_VERSION is ever changed
		// then backward compatibility is seriously
		// compromised. 

		if (atoi(str) != _TT_XATOM_VERSION) {
			return TT_ERR_NOMP;
		}
/* 		
 * 	      XXX: Originally, the fcs1_addr_format put in a field
 * 	      describing the rpc version of the server. However, the
 * 	      fcs1 version of client_session_init erroneously
 * 	      initialized the rpc connection with the *server* rpc
 * 	      version rather than its own. Thus we can't use the rpc
 * 	      version field in fcs1_addr_format because then old
 * 	      fcs1.0 clients would mistakenly initialize themselves as
 * 	      version 1+ clients. Thus (sigh) we have to add a field
 * 	      at the end of fcs1_addr_format that is the real rpc
 * 	      version of the server. This is the reason that the first
 * 	      rpc version parsed from addr_format is thrown away.
 */
		if (7 != sscanf(str+3, addr_format,
				&_pid,
				&_rpc_program,
				&junk_version, /* always 1 ... */
				&_auth_level,
				&_server_uid,
				session_host,
				&_server_rpc_version)) {

			// new format scan failed. Try to parse the
			// string for the old format

			if (6 != sscanf(str+3, fcs1_addr_format,
					&_pid,
					&_rpc_program,
					&_rpc_version,
					&_auth_level,
					&_server_uid,
					session_host)) {
				return(TT_ERR_NOMP);
			} else {
				_server_rpc_version = _rpc_version = 1;
			}
		}
		_hostaddr = session_host;
	}

	//
	// set the default xdr format version based on the rpc
	// version of the server.
	//
	_tt_global->set_default_xdr_version(_rpc_version);	

	return(TT_OK);
}


/* 
 * Sets the id of a session. Note that addressing information (the rpc
 * number and version) are not part of the id. This makes it possible in
 * the future to provide server address rebinding.
 */
Tt_status _Tt_session::
set_id(char *id)
{
	char			host[64];
	char			dpname[125];
	int			svnum;
	char			*strid;
	char			*ssid;
	_Tt_string		h;
	
	if (id != (char *)0) {
		_id = id;
		switch (_id[0]) {
		      case 'X':
			// construct a suitable DISPLAY name from the id
			// which should have the format "X <host> <server_num>"
			if (sscanf((char *)id, "X %s %d", host, &svnum) != 2) {
				return(TT_ERR_SESSION);
			}
			sprintf(dpname, "%s:%d", host, svnum);
			_displayname = dpname;
			_server_num = svnum;
			_env = _TT_ENV_X11;
			break;
		      case 'P':
			// A process-tree session id is just an address string
			// preceded by "P ".
			_address_string = _id.mid(2, _id.len());
			_env = _TT_ENV_PROCESS_TREE;
			break;
		      default:
			return(TT_ERR_SESSION);
		}
		
	} else {
		// set the "id" which is the publicly visible *logical*
		// address of this session.
		ssid = getenv(TT_START_SID);
		if (ssid != (char *)0) {
			_id = ssid;
		} else {
			strid = (char *)malloc(255);
			switch (env()) {
			      case _TT_ENV_NSE:
				_type = "N";
				_server_num = _pid;
				h = _host->stringaddr();
				break;
			      case _TT_ENV_X11:
				_type = "X";
				if (! _displayname.len()) {
					_displayname = _tt_global->xdisplayname;
				}
				_id = Xid(_displayname);
				break;
			      case _TT_ENV_PROCESS_TREE:
				_type = "P";
				_server_num = _pid;
				h = _host->stringaddr();
				// we need to include the address string in
				// the id of a process-tree session because
				// there is no alternate means of finding the
				// address (ie. for X11 the id could be rid of
				// address info because the X server served as
				// the alternate way of finding the address).
				sprintf(strid,"%s %s",
					(char *)_type,
					(char *)_address_string);
				_id = strid;
				free(strid);
				break;
			      case _TT_ENV_LAST:
			      default:
				return(TT_ERR_INTERNAL);
			}
		}
	}
	
	return(TT_OK);
}


_Tt_string _Tt_session::
process_tree_id()
{
	_Tt_string	result = "P ";

	return(result.cat(_address_string));
}


bool_t _Tt_session::
xdr(XDR *xdrs)
{
	return(_id.xdr(xdrs) && _address_string.xdr(xdrs));
}


_Tt_string _Tt_session::
address_string()
{
	return(_address_string);
}

_Tt_string _Tt_session::
displayname()
{
	return(_displayname);
}


_Tt_string
_tt_session_id(_Tt_object_ptr &o)
{
	return ((_Tt_session *)o.c_pointer())->id();
}


int _Tt_session::
has_id(_Tt_string &id)
{
	if (id == _id) {
		return(1);
	}
	if (id[0] == 'P') {
		_Tt_string	addr = id.mid(2,id.len());

		return(addr == _address_string);
	}
	return(0);
}
