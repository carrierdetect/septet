/* str2taddr.c - string value to TSAPaddr */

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
#include "general.h"
#include "manifest.h"
#include "isoaddrs.h"

struct TSAPaddr *
str2taddr (char *str) {
	struct PSAPaddr *pa;

	if (pa = str2paddr (str))
		return (&pa -> pa_addr.sa_addr);

	return NULLTA;
}
