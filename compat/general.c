/* general.c - general utilities for emulation of 4.2BSD */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include "general.h"
#include "manifest.h"

/*    Berkeley UNIX: 4.2 */

#ifdef	BSD42

/* Simply including "general.h" is sufficient. */

static int	_general_stub (void);
static int	_general_stub (void) {}

#endif

/*    non-Berkeley UNIX */

/*
 * insque(3)/remque(3) used to be supplied here, for a libc that was either
 * not Berkeley's or was 4.4BSD's. Both halves of that test have stopped
 * meaning anything useful.
 *
 * The replacement lives in compat/insque.c under MISSING_INSQUE, which cmake
 * sets by probing for the function and the vintage platforms set in their own
 * config header. That asks the question directly -- does this libc have it --
 * instead of inferring it from a personality, and it is the polarity the rest
 * of the tree now uses.
 *
 * Keeping this copy was actively harmful. Our NetBSD personality sets BSD44,
 * so the `|| defined(BSD44)` arm compiled it on a system whose libc has a
 * perfectly good insque(3) already -- and whose <search.h>, included right
 * here, declares it as insque(void *, void *). Four conflicting-type errors,
 * and the build stopped in compat, which is the first directory built.
 */

/* DUP2 */

#ifndef	BSD42
#ifdef	SYS5
#include <fcntl.h>
#endif

int     dup2 (int d1, int d2);
int     dup2 (int d1, int d2)
{
	int     d;

	if (d1 == d2)
		return OK;

	close (d2);
#ifdef	F_DUPFD
	if ((d = fcntl (d1, F_DUPFD, d2)) == NOTOK)
		return NOTOK;
#else
	if ((d = dup2_aux (d1, d2)) == NOTOK)
		return NOTOK;
#endif
	if (d == d2)
		return OK;

	errno = 0;
	return NOTOK;
}

#ifndef	F_DUPFD
static int dup2_aux (int d1, int d2);
static int dup2_aux (int d1, int d2)
{
	int fd, result;
	if ((fd = dup (d1)) == NOTOK || fd == d2)
		return fd;
	result = dup2_aux (d1, d2);
	close (fd);
	return result;
}
#endif
#endif

/* BYTEORDER */

#ifndef	SWABLIB

#include <stdint.h>

/* ROS and HP-UX don't seem to have these in libc.a */

#undef	ntohs
uint16_t	ntohs (uint16_t netshort)
{
	return netshort;
}

#undef	htons
uint16_t	htons (uint16_t hostshort)
{
	return hostshort;
}

#undef	ntohl
uint32_t	ntohl (uint32_t netlong)
{
	return netlong;
}

#undef	htonl
uint32_t	htonl (uint32_t hostlong)
{
	return hostlong;
}

#endif
