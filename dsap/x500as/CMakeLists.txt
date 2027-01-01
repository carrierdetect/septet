# dsap/x500as/CMakeLists.txt - the X.500 abstract syntax, compiled by xpepsy
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Eight ASN.1 modules, which between them are X.500(1988):
#
#   if.py   IF     X.501 Information Framework: Name, RDN, Attribute
#   th.py   Thorn  THORN/pilot extensions: mailbox, DSA and data quality
#   af.py   AF     X.509 Authentication Framework: certificates, CRLs
#   do.py   DO     X.518 Directory Operations -- the DSP chained operations
#   das.py  DAS    X.511 Directory Abstract Service -- the eight DAP operations
#   qu.py   Quipu  QUIPU's own extensions: ACLs, EDB blocks, knowledge
#   sa.py   SA     X.520 Selected Attributes: postal address, telex, guide
#   nrs.py  NRS    UK Name Registration Scheme addressing
#
# The declared version is v1988 (das.py line 213 offers no other), so this is
# the 1988 series throughout. See doc/x500.md for what a later edition would
# need, which is a great deal more than new ASN.1.
#
# These are not pure ASN.1. Each type carries a [[P struct ... *]] binding to a
# hand-written C structure and, in places, C fragments that run during encode
# or decode. The structures are declared in the -cdefs.h headers beside them,
# which is what xpepsy's -i names.

# ---------------------------------------------------------------------------
# What the 1992 Makefile could not resolve
# ---------------------------------------------------------------------------
#
# ISODE's Makefile carries this, above the generation rules:
#
#   # Eek do.py needs DAS.ph, but das.py needs DO.ph
#   # Need to resolve this somehow
#
# There is nothing to resolve. Generating in either order, or with neither
# .ph present, produces byte-identical output for all sixteen files; the only
# difference is which of the two modules prints "Can't find file DAS.ph" or
# "DO.ph". Measured, not assumed: both orders were run and diffed.
#
# DAS is still made to follow DO, so that the one warning the build prints is
# always the same one the 1992 build printed, rather than depending on how
# cmake happened to schedule two independent commands.
#
# UNIV.ph is copied in from pepsy's build directory for the same reason: it
# silences "Can't find file UNIV.ph failed" in five of the eight. It changes
# no output either -- also diffed -- but a build log that says "failed" when
# nothing failed is a log nobody reads twice.
#
# ISODE's rule also links acsap's DSE.ph in here. Nothing needs it: generation
# without it is byte-identical and silent. Left out.

add_custom_command(
	OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/UNIV.ph"
	COMMAND "${CMAKE_COMMAND}" -E copy_if_different
		"${PROJECT_BINARY_DIR}/pepsy/UNIV.ph"
		"${CMAKE_CURRENT_BINARY_DIR}/UNIV.ph"
	DEPENDS pepsy "${PROJECT_BINARY_DIR}/pepsy/UNIV.ph"
	COMMENT "Copying UNIV.ph for the X.500 modules"
	VERBATIM)

# module base | input | header for xpepsy's -i. Bar-separated because a
# semicolon-separated triple is just three list elements to foreach.
set(SEPTET_X500AS_MODULES
	"IF|if.py|if-cdefs.h"
	"Thorn|th.py|if-cdefs.h"
	"AF|af.py|af-cdefs.h"
	"DO|do.py|do-cdefs.h"
	"DAS|das.py|das-cdefs.h"
	"Quipu|qu.py|qu-cdefs.h"
	"SA|sa.py|if-cdefs.h"
	"NRS|nrs.py|nrs-cdefs.h")

set(x500as_generated "")
set(x500as_headers "")

foreach(entry IN LISTS SEPTET_X500AS_MODULES)
	string(REPLACE "|" ";" fields "${entry}")
	list(GET fields 0 base)
	list(GET fields 1 input)
	list(GET fields 2 cdefs)

	# DAS after DO; see above.
	set(order "")
	if(base STREQUAL "DAS")
		set(order "${CMAKE_CURRENT_BINARY_DIR}/DO_tables.c")
	endif()

	septet_pepsy(${base}
		INPUT "${input}"
		INCLUDE "${cdefs}"
		# -A -m, as ISODE's Makefile has it: no -f, no -h.
		FLAGS -A -m
		EXTRA_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/UNIV.ph" ${order})

	list(APPEND x500as_generated
		"${CMAKE_CURRENT_BINARY_DIR}/${base}_tables.c"
		"${CMAKE_CURRENT_BINARY_DIR}/${base}-types.h")

	# ISODE links each generated header into h/quipu/ so that the rest of
	# the tree can include it as "quipu/<base>-types.h", which is what 38
	# sources do. h/quipu/syntaxes.h picks that spelling over the
	# installed <isode/pepsy/...> on PEPYPATH, which is defined below.
	# Copying into the build tree's h/ keeps the source tree clean: it is
	# already first on every target's include path, carrying config.h.
	add_custom_command(
		OUTPUT "${PROJECT_BINARY_DIR}/h/quipu/${base}-types.h"
		COMMAND "${CMAKE_COMMAND}" -E copy_if_different
			"${CMAKE_CURRENT_BINARY_DIR}/${base}-types.h"
			"${PROJECT_BINARY_DIR}/h/quipu/${base}-types.h"
		DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/${base}-types.h"
		COMMENT "Publishing quipu/${base}-types.h"
		VERBATIM)
	list(APPEND x500as_headers
		"${PROJECT_BINARY_DIR}/h/quipu/${base}-types.h")
endforeach()

septet_library(x500as
	LINK pepsy
	SOURCES
		asn_ext.c
		${x500as_generated}
		${x500as_headers})

target_compile_definitions(x500as PUBLIC PEPYPATH)

# PUBLIC: dsap/common, dsap/net and quipu all include the generated headers
# by their bare names as well as through h/quipu, and the build tree's h/ has
# to be searched before the source tree's for the published copies to be
# found at all.
#
# The source directory is public too, which is less obvious. Every generated
# header ends with #include "<module>-cdefs.h" -- the structs its types are
# bound to -- so the hand-written -cdefs.h headers beside the ASN.1 are part
# of this library's interface, not private to it. ISODE reaches the same place
# by installing them into PEPSYDIR next to the generated ones.
target_include_directories(x500as PUBLIC
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${CMAKE_CURRENT_BINARY_DIR}"
	"${PROJECT_BINARY_DIR}/h")

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
#
# The eight modules' compiled interfaces and C structures, where the installed
# xpepsy searches. h/quipu/syntaxes.h reaches for exactly this directory when
# PEPYPATH is not defined, which is the case for anything built outside this
# tree: <isode/pepsy/IF-types.h> and four more.
#
# The six hand-written -cdefs.h go with them, and have to: each generated
# header ends with #include "<module>-cdefs.h", resolved against its own
# directory, so a pepsy directory without them is a pepsy directory whose
# headers do not compile. ISODE's x500as/Makefile installs the same fourteen
# files for the same reason.
#
# These six also exist, byte for byte, as h/quipu/*-cdefs.h -- two maintained
# copies since 1992, where they were two RCS directories holding the same
# file. h/ installs its copies of everything else in h/quipu but not these,
# so that the installed tree has one of each. See issue #11.
set(x500as_install_headers "")
foreach(entry IN LISTS SEPTET_X500AS_MODULES)
	string(REPLACE "|" ";" fields "${entry}")
	list(GET fields 0 base)
	list(APPEND x500as_install_headers
		"${CMAKE_CURRENT_BINARY_DIR}/${base}.ph"
		"${CMAKE_CURRENT_BINARY_DIR}/${base}-types.h")
endforeach()

install(FILES ${x500as_install_headers}
		af-cdefs.h das-cdefs.h do-cdefs.h
		if-cdefs.h nrs-cdefs.h qu-cdefs.h
	DESTINATION "${SEPTET_PEPSYDIR}")
