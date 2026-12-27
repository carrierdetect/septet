/* sys52-rt.h - site configuration file for RT PC running AIX */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */

/*
 * Contributed by by Jacob Rekhter, T.J. Watson Research Center, IBM Corp.
 */

#ifndef	_CONFIG_
#define	_CONFIG_

#define	SYS5			/* AT&T UNIX */
#define	AIX			/*   with IBMs running AIX */
#define	RT			/*   on the RT/PC */

#define	VSPRINTF		/* has vprintf(3s) routines */

#define	TCP			/* has TCP/IP */
#define	SOCKETS			/*   provided by sockets */

#endif
