/* taddr2str.c - TSAPaddr to string value */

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

char *taddr2str (struct TSAPaddr *ta) {
	struct PSAPaddr pas;
	struct PSAPaddr *pa = &pas;

	if (!ta)
		return NULL;
	bzero ((char *) pa, sizeof *pa);
	pa -> pa_addr.sa_addr = *ta;	/* struct copy */

	return paddr2str (pa, NULLNA);
}
