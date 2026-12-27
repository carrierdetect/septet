/* str2saddr.c - string value to SSAPaddr */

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

struct SSAPaddr *
str2saddr (char *str) {
	struct PSAPaddr *pa;

	if (pa = str2paddr (str))
		return (&pa -> pa_addr);

	return NULLSA;
}
