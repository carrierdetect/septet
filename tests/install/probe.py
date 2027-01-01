-- probe.py - an ASN.1 module that only an installed Septet can compile
--
-- SPDX-License-Identifier: BSD-3-Clause
-- Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
--
-- util/check-install.sh runs the installed pepsy over this and then compiles
-- what comes out. It uses UTCTime deliberately: that is a UNIV type, so
-- pepsy has to find UNIV.ph along PEPSYPATH to compile the module without
-- complaint, which is the whole reason the .ph files are installed.
--
-- Not run with the m flag. That is the "MOBY HACK" in open_ph_file(), which
-- ignores PEPSYPATH and looks in the current directory, ../pepy and
-- ../../pepy instead. Right for building ISODE in its own tree, wrong
-- everywhere else.
--
-- No comment line here may contain a second pair of dashes: ASN.1 ends a
-- comment at one, and the rest of the line is then parsed as ASN.1.

PROBE { iso org(3) dod(6) internet(1) private(4) enterprises(1) septet(99999) }
	DEFINITIONS ::=

BEGIN

Greeting ::= SEQUENCE {
	who	PrintableString,
	stamp	UTCTime
}

END
