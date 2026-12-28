/* isore.c - help out ISODE TSAP programs */

/*
 *				  NOTICE
 *
 *    Acquisition, use, and distribution of this module and related
 *    materials are subject to the restrictions of a license agreement.
 *    Consult the Preface in the User's Manual for the full terms of
 *    this agreement.
 *
 */


#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include "general.h"
#include "manifest.h"
#include "compat.h"

static SFD	EMTser (int sig);

int main (int argc, char **argv, char **envp) {
	int	    fd,
			mask,
			nfds,
			ppid;
	fd_set  ifds,
			rfds;

	if (argc != 4)
		exit (1);
	if ((nfds = atoi (argv[1])) < 0
			|| sscanf (argv[2], "0x%x", &mask) != 1
			|| (ppid = atoi (argv[3])) < 0)
		exit (2);

	FD_ZERO (&rfds);
	for (fd = 0; fd < nfds; fd++)
		if (mask & (1 << fd))
			FD_SET (fd, &rfds);
#ifndef BSDSIGS
	signal (SIGEMT, EMTser);
#endif

	for (;;) {
		ifds = rfds;
		switch (xselect (nfds, &ifds, NULLFD, NULLFD, NOTOK)) {
		case NOTOK:
			fprintf (stderr, "NOTOK\n");
			break;

		case OK:
			fprintf (stderr, "OK\n");
			break;

		default:
#ifndef BSDSIGS
			kill (ppid, SIGEMT);
#endif
			pause();
			break;
		}
	}
}

/* SIGNALS */

/*
 * Was two definitions: an SVR4 one taking (sig), and a 4.3BSD one taking
 * (sig, code, struct sigcontext *) -- the signature a BSD handler had before
 * POSIX settled on void(int). Two things had gone wrong with it.
 *
 * The ANSIfication rewrote the BSD arm's signature and left the old K&R
 * parameter declarations behind as three lines of whitespace, which is why
 * they appear blank in a diff and vanish in a review.
 *
 * And `struct sigcontext` is not portable: Linux declares it in <signal.h>,
 * NetBSD replaced it with ucontext_t and declares nothing of the name. The
 * struct was therefore declared inside each parameter list, making the
 * prototype and the definition two unrelated incomplete types -- a
 * conflicting-types error, not a warning.
 *
 * The body only ever used `sig`, and the handler is installed with signal(3),
 * whose argument is void(int). One definition, that signature, no #ifdef.
 */
static  SFD EMTser (int sig)
{
#ifndef	BSDSIGS
	signal (SIGEMT, EMTser);
#endif
}
