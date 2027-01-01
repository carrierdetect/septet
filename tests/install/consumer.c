/* consumer.c - build something against an installed Septet, from outside it
 *
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
 *
 * This is not a unit test and it is not built by the tree's own build. It is
 * the other half of the install rules: a program that knows nothing about the
 * source tree, includes the headers the way an outside user must, and calls
 * into the archives. util/check-install.sh compiles, links and runs it.
 *
 * What it is checking is not that these functions work -- the unit tests and
 * the protocol probes do that -- but that the installed tree is complete and
 * self-consistent. Every include below has already failed once during this
 * file's own development, each for a different missing piece.
 */

#include <stdio.h>
#include <string.h>

#include <isode/psap.h>			/* the presentation element */
#include <isode/acsap.h>		/* the association control service */
#include <isode/rosy.h>			/* remote operations */
#include <isode/tsap.h>			/* the transport service */

/* fpkt.h opens with #include "FTAM-types.h", which is pepsy's output and
 * installs in the pepsy directory -- so including this one proves that
 * directory is on the include path and populated. */
#include <isode/fpkt.h>

/* And this one proves the X.500 headers are installed and that their
 * non-PEPYPATH branch resolves: syntaxes.h reaches for <isode/pepsy/
 * IF-types.h> and four more when PEPYPATH is not defined, which is the
 * case for every consumer outside this tree. */
#include <isode/quipu/syntaxes.h>

static int failures = 0;

static void check(int ok, const char *what)
{
	printf("%-40s %s\n", what, ok ? "ok" : "FAILED");
	if (!ok)
		failures++;
}

int main(void)
{
	OID oid;
	char *text;
	PE pe;

	/* An object identifier, out to text and back: psap, from libisode.a */
	oid = str2oid("1.3.6.1.4.1");
	check(oid != NULLOID, "str2oid");
	if (oid != NULLOID) {
		text = sprintoid(oid);
		check(text != NULL && strcmp(text, "1.3.6.1.4.1") == 0,
		      "sprintoid round trip");
	}

	/* A presentation element carrying an INTEGER, and back again. This is
	 * the encoder the whole stack is built on. */
	pe = num2prim((integer) 42, PE_CLASS_UNIV, PE_PRIM_INT);
	check(pe != NULLPE, "num2prim");
	if (pe != NULLPE) {
		check(prim2num(pe) == 42, "prim2num round trip");
		pe_free(pe);
	}

	/* One error string from each layer, which is the cheapest way to make
	 * the linker resolve a symbol from each archive the link line names. */
	check(TErrString(DR_NORMAL) != NULL, "TErrString (libisode.a)");
	check(AcErrString(ACS_ADDRESS) != NULL, "AcErrString (libisode.a)");
	check(FErrString(FS_GEN_NOREASON) != NULL, "FErrString (libftam.a)");

	if (failures) {
		printf("\n%d of the checks failed\n", failures);
		return 1;
	}

	printf("\nthe installed tree answered every call\n");
	return 0;
}
