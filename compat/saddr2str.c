/* saddr2str.c - SSAPaddr to string value */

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
#include <strings.h>
#include "general.h"
#include "manifest.h"
#include "isoaddrs.h"

char *saddr2str (struct SSAPaddr *sa) {
	struct PSAPaddr pas;
	struct PSAPaddr *pa = &pas;

	if (!sa)
		return NULL;
	bzero ((char *) pa, sizeof *pa);
	pa -> pa_addr = *sa;		/* struct copy */

	return paddr2str (pa, NULLNA);
}
