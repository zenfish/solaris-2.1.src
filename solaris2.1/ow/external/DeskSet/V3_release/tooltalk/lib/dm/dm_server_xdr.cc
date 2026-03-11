/*
 * Tool Talk Database Server - dm_server_xdr.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 *  This file contains xdr functions for the db server's rpc procedures.
 */

#include <dm/dm.h>
#include <dm/dm_server.h>

#if _TT_DBSERVER

bool_t
xdr_keypart(XDR *xdrs, keypart *objp)
{
	if (!xdr_short(xdrs, &objp->kp_start)) {
		return (FALSE);
	}
	if (!xdr_short(xdrs, &objp->kp_leng)) {
		return (FALSE);
	}
	if (!xdr_short(xdrs, &objp->kp_type)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr_keydesc(XDR *xdrs, keydesc *objp)
{
	if (!xdr_short(xdrs, &objp->k_flags)) {
		return (FALSE);
	}
	if (!xdr_short(xdrs, &objp->k_nparts)) {
		return (FALSE);
	}
	if (!xdr_vector(xdrs, (char *)objp->k_part, 8, sizeof(keypart),
			(xdrproc_t) xdr_keypart)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isam_results(XDR *xdrs, _Tt_isam_results *objp)
{
	if (!xdr_int(xdrs, &objp->result)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->iserrno)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isaddindex_args(XDR *xdrs, _Tt_isaddindex_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_pointer(xdrs, (char **)&objp->key, sizeof(keydesc),
			 (xdrproc_t) xdr_keydesc)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isbuild_args(XDR *xdrs, _Tt_isbuild_args *objp)
{
	if (!xdr_string(xdrs, &objp->path, 1024)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->reclen)) {
		return (FALSE);
	}
	if (!xdr_pointer(xdrs, (char **)&objp->key, sizeof(keydesc),
			 (xdrproc_t) xdr_keydesc)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->mode)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->isreclen)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_iscntl_args(XDR *xdrs, _Tt_iscntl_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->func)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->arg.arg_val, (u_int *)&objp->arg.arg_len, ISAPPLMAGICLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_iscntl_results(XDR *xdrs, _Tt_iscntl_results *objp)
{
	if (!xdr_int(xdrs, &objp->result)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->iserrno)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->arg.arg_val, (u_int *)&objp->arg.arg_len, ISAPPLMAGICLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}

bool_t
xdr__Tt_isdelrec_args(XDR *xdrs, _Tt_isdelrec_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->recnum)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, 8192, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}



bool_t
xdr__Tt_isopen_args(XDR *xdrs, _Tt_isopen_args *objp)
{
	if (!xdr_string(xdrs, &objp->path, 1024)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->mode)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isread_args(XDR *xdrs, _Tt_isread_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t) xdr_char)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->mode)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->isrecnum)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isread_results(XDR *xdrs, _Tt_isread_results *objp)
{
	if (!xdr__Tt_isam_results(xdrs, &objp->isresult)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t) xdr_char)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->isreclen)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->isrecnum)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isrewrec_args(XDR *xdrs, _Tt_isrewrec_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->recnum)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_isstart_args(XDR *xdrs, _Tt_isstart_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_pointer(xdrs, (char **)&objp->key, sizeof(keydesc),
			 (xdrproc_t)
			 xdr_keydesc)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->key_len)) {
		return (FALSE);
	}
	if (DM_DEBUG(5)) {
		printf("xdr__Ttisstart_args: BEFORE xdr_array - rec_len = %d\n", objp->rec.rec_len);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (DM_DEBUG(5)) {
		printf("xdr__Ttisstart_args: AFTER xdr_array - rec_len = %d\n", objp->rec.rec_len);
	}
	if (!xdr_int(xdrs, &objp->mode)) {
		return (FALSE);
	}
	return (TRUE);
}


bool_t
xdr__Tt_test_and_set_args(XDR *xdrs, _Tt_test_and_set_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_pointer(xdrs, (char **)&objp->key, sizeof(keydesc),
			 (xdrproc_t)xdr_keydesc)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->key_len)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}



bool_t
xdr__Tt_test_and_set_results(XDR *xdrs, _Tt_test_and_set_results *objp)
{
	if (!xdr__Tt_isam_results(xdrs, &objp->isresult)) {
		return (FALSE);
	}
	if (DM_DEBUG(5)) {
		printf("xdr__Tt_test_and_set_results: BEFORE xdr_array - rec_len = %d, rec_val = 0x%X\n", objp->rec.rec_len, objp->rec.rec_val);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->isreclen)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->isrecnum)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_trans_record_list(XDR *xdrs, _Tt_trans_record_list *objp)
{
	if (!xdr_pointer(xdrs, (char **)objp, sizeof(struct _Tt_trans_record),
			 (xdrproc_t)xdr__Tt_trans_record)) {
		return (FALSE);
	}
	return (TRUE);
}




bool_t
xdr__Tt_trans_record(XDR *xdrs, _Tt_trans_record *objp)
{
	if (!xdr_int(xdrs, &objp->newp)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->recnum)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (!xdr__Tt_trans_record_list(xdrs, &objp->next)) {
		return (FALSE);
	}
	return (TRUE);
}

bool_t
xdr__Tt_transaction_args(XDR *xdrs, _Tt_transaction_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr__Tt_trans_record_list(xdrs, &objp->recs)) {
		return (FALSE);
	}
	return (TRUE);
}



bool_t
xdr__Tt_iswrite_args(XDR *xdrs,	_Tt_iswrite_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->rec.rec_val, (u_int *)&objp->rec.rec_len, ISMAXRECLEN, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}


bool_t
xdr__Tt_oidaccess_args(XDR *xdrs, _Tt_oidaccess_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->key.key_val, (u_int *)&objp->key.key_len, OID_KEY_LENGTH, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (!xdr_short(xdrs, (short *)&objp->value)) {
		return (FALSE);
	}
	return (TRUE);
}

bool_t
xdr__Tt_oidaccess_results(XDR *xdrs, _Tt_oidaccess_results *objp)
{
	if (!xdr_short(xdrs, (short *)&objp->uid)) {
		return (FALSE);
	}
	if (!xdr_short(xdrs, (short *)&objp->group)) {
		return (FALSE);
	}
	if (!xdr_short(xdrs, (short *)&objp->mode)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->result)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->iserrno)) {
		return (FALSE);
	}
	return (TRUE);
}

bool_t
xdr__Tt_prop(XDR *xdrs, _Tt_prop *objp)
{
	if (!xdr_array(xdrs, (char **)&objp->propname.propname_val, (u_int *)&objp->propname.propname_len, ~0, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (!xdr_long(xdrs, &objp->recnum)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->value.value_val, (u_int *)&objp->value.value_len, 8192, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}

bool_t
xdr__Tt_spec_props(XDR *xdrs, _Tt_spec_props *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_pointer(xdrs, (char **)&objp->key, sizeof(keydesc), (xdrproc_t)xdr_keydesc)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->key_len)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->oidkey.oidkey_val, (u_int *)&objp->oidkey.oidkey_len, OID_KEY_LENGTH, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->props.props_val, (u_int *)&objp->props.props_len, ~0, sizeof(_Tt_prop), (xdrproc_t)xdr__Tt_prop)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->result)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->iserrno)) {
		return (FALSE);
	}
	return (TRUE);
}

bool_t
xdr__Tt_session_args(XDR *xdrs, _Tt_session_args *objp)
{
	if (!xdr_int(xdrs, &objp->isfd)) {
		return (FALSE);
	}
	if (!xdr_pointer(xdrs, (char **)&objp->key, sizeof(keydesc), (xdrproc_t)xdr_keydesc)) {
		return (FALSE);
	}
	if (!xdr_int(xdrs, &objp->key_len)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->oidkey.oidkey_val, (u_int *)&objp->oidkey.oidkey_len, OID_KEY_LENGTH, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	if (!xdr_array(xdrs, (char **)&objp->session.session_val, (u_int *)&objp->session.session_len, ~0, sizeof(char), (xdrproc_t)xdr_char)) {
		return (FALSE);
	}
	return (TRUE);
}

#endif /* _TT_DBSERVER */

