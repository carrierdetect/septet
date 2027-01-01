# psap2-lpp/CMakeLists.txt - libpsap2-lpp.a, presentation services over TCP/IP
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# RFC 1085, contributed by The Wollongong Group: the same presentation API as
# libpsap2.a over TCP or UDP instead of a full session and transport stack.
# ps2tcp.c and ps2udp.c are the two network mappings.
#
# This is a *replacement* for libpsap2.a, not an addition, and ISODE treats it
# as a separate configuration: Makefile:263 lists LPP as h, compat, psap,
# pepsy, pepy, acsap, rosap, ronot, rosy and psap2-lpp, with support and imisc
# built in an LPP variant. Note what is absent from that list -- tsap, ssap,
# psap2, rtsap -- because skipping the OSI lower layers is the whole point.
#
# Here both libraries are built in one tree, which the makefiles cannot do.
# They can coexist because only their names collide at link time, not at
# compile time, and nothing links both: a program takes libpsap2.a or
# libpsap2-lpp.a and the choice is the program's.
#
# Its ps.py is not psap2's. Both compile to PS_tables.c and PS-types.h, each
# into its own binary directory, and the two differ by 726 lines of diff --
# one is X.216's presentation protocol, the other RFC 1085's.
#
# Five sources come from other directories, as CFILES says. They are compiled
# again here rather than taken from the libraries that already hold them,
# because in this directory they see this ps.py's PS-types.h. psap2error.c in
# particular is a different object in the two archives for exactly that
# reason.
#
# Two of the five need -DLPP, and nothing but the Makefile's own rules says
# so: psap2-lpp/Makefile:100 for tsaplisten.c and :121 for acsapstub.c. It is
# not decoration. tsaplisten.c:1337 puts the whole TPDU path behind
# #ifndef LPP -- fd2tpkt, tpktlose, struct tsapblk -- so without the macro
# this archive drags in libtsap, whose ts2tcp.c defines the same tcpopen,
# tcpsave and tcprestore that ps2tcp.c does here. The macro is what makes the
# LPP closure closed.

add_compile_definitions(PEPYPATH)

septet_pepsy(PS INPUT ps.py)

# The target cannot be called psap2-lpp, though cmake would accept it: the
# version stamp turns the module name into an identifier, and
# "char *psap2-lppversion" does not compile. ISODE hits the same wall and
# steps round it the same way -- its archive is libpsap2-lpp.a but the stamp
# object inside is psap2vrsn.o. So the target is psap2lpp and OUTPUT_NAME
# carries the real name, which also leaves the two archives' version symbols
# distinct -- psap2version and psap2lppversion -- where ISODE has one name
# twice in libraries it never links together and this tree builds both.
septet_library(psap2lpp
	LINK pepsy psap compat
	SOURCES
		psaprovider.c psaplose.c psaprespond.c psapinitiate.c
		psapabort.c psaprelease1.c psaprelease2.c psapselect.c
		ps2tcp.c ps2udp.c
		"${PROJECT_SOURCE_DIR}/psap2/psap2error.c"
		"${PROJECT_SOURCE_DIR}/tsap/tsaplisten.c"
		"${PROJECT_SOURCE_DIR}/tsap/tsaperror.c"
		"${PROJECT_SOURCE_DIR}/tsap/tsaplose.c"
		"${PROJECT_SOURCE_DIR}/acsap/acsapstub.c"
		"${CMAKE_CURRENT_BINARY_DIR}/PS_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/PS-types.h")

set_target_properties(psap2lpp PROPERTIES OUTPUT_NAME psap2-lpp)

# ISODE compiles acsapstub.c with -DLPP and then renames the object:
#
#   $(CC) $(CFLAGS) -DLPP -c $(TOPDIR)acsap/acsapstub.c
#   mv acsapstub.o acsapstublpp.o
#
# which is how the merge that builds libisode-lpp.a can "rm -f acsapstub.o"
# after extracting each library and remove acsap's copy while leaving this
# one. Nothing here needs the rename, since the two objects are in different
# archives and never in one directory.
set_source_files_properties(
	"${PROJECT_SOURCE_DIR}/tsap/tsaplisten.c"
	"${PROJECT_SOURCE_DIR}/acsap/acsapstub.c"
	PROPERTIES COMPILE_DEFINITIONS LPP)

septet_man(libpsap2-lpp.3n)
