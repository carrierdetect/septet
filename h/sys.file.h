/* sys.file.h - system independent sys/file.h */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#ifndef _ISODE_SYS_FILE_H
#define _ISODE_SYS_FILE_H

#include "general.h"

/* Beware the ordering is important to avoid symbol clashes */

#ifndef SVR4_UCB
#include <sys/ioctl.h>
#endif

/*
 * This file is ISODE's own stand-in for the per-platform file headers, so the
 * Plan 9 case belongs here rather than in a <sys/file.h> of our own on the
 * include path, which would shadow the real one everywhere else. APE has
 * <fcntl.h> only, and none of the three lseek whences. [septet]
 */
#ifdef	PLAN9
#include <fcntl.h>
#ifndef	L_SET
#define	L_SET	0		/* lseek: absolute offset */
#define	L_INCR	1		/* lseek: relative to current */
#define	L_XTND	2		/* lseek: relative to end */
#endif
#else
#ifdef  BSD42
#include <sys/file.h>
#else
#ifdef  SYS5
#include <fcntl.h>
#else
#include <sys/fcntl.h>
#endif
#endif
#endif	/* PLAN9 */

#if	defined(SYS5)
#include <termio.h>
#endif
#include <termios.h>

#endif
