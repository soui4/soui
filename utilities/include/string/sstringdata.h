#ifndef __SSTRINGDATA__H__
#define __SSTRINGDATA__H__
#include "utilities-def.h"

SNSBEGIN

struct TStringData
{
	int nRefs;            // Reference count: negative == locked
	int nDataLength;    // Length of currently used data in XCHARs (not including terminating null)
	int nAllocLength;    // Length of allocated data in XCHARs (not including terminating null)
	// Thread that created/owns this buffer. SStringW/SStringA use copy-on-write
	// with a non-atomic refcount, so a copy on another thread must deep-copy
	// instead of sharing this buffer. As with SString objects themselves, a
	// buffer must never be shared by two threads concurrently: moving an
	// object across threads is only safe when it holds the sole reference.
	tid_t tid;

	void* data() const;

	void AddRef();
	void Release();
	bool IsShared() const;
	bool IsLocked() const;

	void Lock();
	void Unlock();

	static TStringData* InitDataNil();
	static const void*  InitPszNil();
};

SNSEND
#endif // __SSTRINGDATA__H__