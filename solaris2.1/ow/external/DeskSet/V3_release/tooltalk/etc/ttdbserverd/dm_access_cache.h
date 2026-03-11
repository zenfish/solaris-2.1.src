/*
 *  Tool Talk Database Manager - dm_access_cache.h
 *
 *  Copyright (c) 1989 Sun Microsystems, Inc.
 *
 *  This file contains class declarations for the oid access info cache.
 *
 */

#if !defined(_DM_ACCESS_CACHE_H)
#define _DM_ACCESS_CACHE_H

#include <util/tt_object.h>
#include <tt_const.h>
#include <sys/param.h>

#if defined(SVR4)
#include <limits.h>
#if !defined(NGROUPS)
#define NGROUPS	NGROUPS_MAX
#endif
#endif /* SVR4 */

#define DM_OID_ACCESS_BUCKETS 97
#define DM_MAX_ACCESS_ELEMS  (5 * DM_OID_ACCESS_BUCKETS)

/*
 *  OID keys' access info cache
 */

class _Tt_oid_access : public _Tt_object {
      public:
	_Tt_oid_access() {}
	_Tt_oid_access(const char *key, uid_t user, gid_t group, mode_t mode);
	_Tt_oid_access(char *ku);
	~_Tt_oid_access();
	const char	*key() const { return _key; }
	uid_t		user() const { return _user; }
	gid_t		group() const { return _group; }
	mode_t		mode() const { return _mode; }
	void		set_user(uid_t user) { _user = user; }
	void		set_group(gid_t group) { _group = group; }
	void		set_mode(mode_t mode) { _mode = mode; }
	int		reclen() const { return OID_KEY_LENGTH +
					 sizeof(uid_t) + sizeof(gid_t) +
					 sizeof(mode_t); }
	char		*rec();
	void		print(FILE *fs = stdout) const;
      private:
	char		_key[OID_KEY_LENGTH];
	uid_t		_user;
	gid_t		_group;
	mode_t		_mode;
};

declare_ptr_to(_Tt_oid_access)

class _Tt_oid_access_elem;
declare_ptr_to(_Tt_oid_access_elem)

class _Tt_oid_access_elem : public _Tt_object {
      public:
	_Tt_oid_access_elem() {}
	_Tt_oid_access_elem(_Tt_oid_access_ptr oa, _Tt_oid_access_elem_ptr next);
	_Tt_oid_access_ptr	oa() { return _oa; }
	_Tt_oid_access_elem_ptr	next() { return _next; }
	void			set_next(_Tt_oid_access_elem_ptr next)
	{ _next = next; }
	void			print(FILE *fs = stdout) const;
      private:
	_Tt_oid_access_ptr	_oa;
	_Tt_oid_access_elem_ptr	_next;
};

class _Tt_oid_access_queue : public _Tt_object {
      public:
	_Tt_oid_access_queue();
	~_Tt_oid_access_queue();
	void			enqueue(_Tt_oid_access_ptr oa);
	_Tt_oid_access_ptr	lookup(const char *key);
	void			remove(_Tt_oid_access_ptr oa);
	void			promote(_Tt_oid_access_ptr oa);
	void			print(FILE *fs = stdout) const;
      private:
	void			dequeue();
	int			hash(const char *key);

	_Tt_oid_access_elem_ptr	_head;
	_Tt_oid_access_elem_ptr	_tail;
	int			_len;
	_Tt_oid_access_elem_ptr	_table[DM_OID_ACCESS_BUCKETS];
};

declare_ptr_to(_Tt_oid_access_queue)


/*
 *  LINK keys' access info cache
 */

class _Tt_link_access : public _Tt_object {
      public:
	_Tt_link_access() {}
	_Tt_link_access(const char *key, uid_t user, gid_t group, mode_t mode);
	_Tt_link_access(char *ku);
	~_Tt_link_access();
	const char	*key() const { return _key; }
	uid_t		user() const { return _user; }
	gid_t		group() const { return _group; }
	mode_t		mode() const { return _mode; }
	void		set_user(uid_t user) { _user = user; }
	void		set_group(gid_t group) { _group = group; }
	void		set_mode(mode_t mode) { _mode = mode; }
	int		reclen() const { return OID_KEY_LENGTH +
					 sizeof(uid_t) + sizeof(gid_t) +
					 sizeof(mode_t); }
	char		*rec();
	void		print(FILE *fs = stdout) const;
      private:
	char		_key[OID_KEY_LENGTH];
	uid_t		_user;
	gid_t		_group;
	mode_t		_mode;
};

declare_ptr_to(_Tt_link_access)

class _Tt_link_access_elem;
declare_ptr_to(_Tt_link_access_elem)

class _Tt_link_access_elem : public _Tt_object {
      public:
	_Tt_link_access_elem() {}
	_Tt_link_access_elem(_Tt_link_access_ptr oa, _Tt_link_access_elem_ptr next);
	_Tt_link_access_ptr	oa() { return _oa; }
	_Tt_link_access_elem_ptr	next() { return _next; }
	void			set_next(_Tt_link_access_elem_ptr next)
	{ _next = next; }
	void			print(FILE *fs = stdout) const;
      private:
	_Tt_link_access_ptr	_oa;
	_Tt_link_access_elem_ptr	_next;
};

class _Tt_link_access_queue : public _Tt_object {
      public:
	_Tt_link_access_queue();
	~_Tt_link_access_queue();
	void			enqueue(_Tt_link_access_ptr oa);
	_Tt_link_access_ptr	lookup(const char *key);
	void			remove(_Tt_link_access_ptr oa);
	void			promote(_Tt_link_access_ptr oa);
	void			print(FILE *fs = stdout) const;
      private:
	void			dequeue();
	int			hash(const char *key);

	_Tt_link_access_elem_ptr	_head;
	_Tt_link_access_elem_ptr	_tail;
	int				_len;
	_Tt_link_access_elem_ptr	_table[DM_OID_ACCESS_BUCKETS];
};

declare_ptr_to(_Tt_link_access_queue)

#endif /* _DM_ACCESS_CACHE_H */
