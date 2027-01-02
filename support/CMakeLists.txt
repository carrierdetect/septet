# support/CMakeLists.txt - libisode.a, the daemons, and the tables they read
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Where the stack comes together. Nothing new is compiled here beyond four
# small programs; what this directory produces is the single library everything
# outside the tree links against, and the five tables ISODE reads at run time
# to turn names into addresses.

add_compile_definitions(PEPYPATH)

# ---------------------------------------------------------------------------
# libisode.a
# ---------------------------------------------------------------------------
#
# The thirteen module libraries in one archive, in ISODE's own order. Not an
# interface library: a program outside this tree is documented to link
# -lisode and nothing else, and an interface library would publish thirteen
# names instead of one. See cmake/SeptetMergeLib.cmake for how, and why not
# by extracting.

set(SEPTET_ISODE_PARTS
	rosy ronot rosap rtsap acsap psap2
	pepy pepsy psap ssap tsap dirent compat)

septet_version_stamp(isode stamp ${SEPTET_ISODE_PARTS})

add_library(isode STATIC "${stamp}")
target_link_libraries(isode PRIVATE septet_common)
add_dependencies(isode ${SEPTET_ISODE_PARTS})

# PRIVATE above, so that nothing linking isode also links the thirteen: the
# merged archive already holds every member, and pulling the parts in beside
# it would offer the linker two copies of each. The include directories the
# parts carry are re-stated here instead, since those are still wanted.
#
# SEPTET_NETISO_INCLUDE_DIRS is among them, and for the same reason: under
# BSD_TP4, h/tp4.h includes <netiso/iso.h>, and tsapd.c, isod.c and isoc.c
# include h/tp4.h through isode rather than through septet_common. Empty
# unless pkg-config found a supplier, which is the usual case -- see
# cmake/SeptetConfigure.cmake.
target_include_directories(isode INTERFACE
	"${PROJECT_BINARY_DIR}/h"
	"${PROJECT_SOURCE_DIR}/h"
	"${PROJECT_BINARY_DIR}/pepsy"
	"${PROJECT_BINARY_DIR}/acsap"
	${SEPTET_NETISO_INCLUDE_DIRS})

set(isode_parts_files "")
foreach(part IN LISTS SEPTET_ISODE_PARTS)
	list(APPEND isode_parts_files "$<TARGET_FILE:${part}>")
endforeach()

add_custom_command(TARGET isode POST_BUILD
	COMMAND "${CMAKE_COMMAND}"
		"-DSEPTET_AR=${CMAKE_AR}"
		"-DSEPTET_RANLIB=${CMAKE_RANLIB}"
		"-DSEPTET_OUTPUT=$<TARGET_FILE:isode>"
		"-DSEPTET_INPUTS=${isode_parts_files}"
		-P "${PROJECT_SOURCE_DIR}/cmake/SeptetMergeLib.cmake"
	COMMENT "Merging thirteen libraries into libisode.a"
	VERBATIM)

# ---------------------------------------------------------------------------
# The programs
# ---------------------------------------------------------------------------
#
# ISODE calls the built binary x<name> and copies it to <name>; only the copy
# is installed. Here the target is simply the installed name.
#
# isore links libcompat alone -- it reads the entities table and resolves a
# name, and needs nothing above the compatibility layer. The other three link
# the whole of libisode.
#
# iaed is tsapd under another name: "OSI transport listener (using the
# Directory)", the same listener resolving services through X.500 instead of
# a local table, which is why it needs libdsap. ISODE builds it by linking
# tsapd.c to iaed.c, compiling that with -DIAE and deleting the link again;
# cmake compiles the one source twice instead, which is the same thing without
# the temporary file. 31 conditionals in tsapd.c turn on IAE.
#
# It links dsap before isode, as its makefile rule does, and the forward
# reference is deliberate: dsap is added after support in the top-level file,
# since libisode must exist before quipu, and cmake resolves target names at
# generate time rather than where they are written. The makefile also names
# $(LIBGDBM) here, which no config defines, so it has always expanded to
# nothing.

add_executable(isore isore.c)
target_link_libraries(isore PRIVATE compat m)

foreach(prog tsapd isod isoc)
	add_executable(${prog} ${prog}.c)
	target_link_libraries(${prog} PRIVATE isode m)
endforeach()

add_executable(iaed tsapd.c)
target_compile_definitions(iaed PRIVATE IAE)
target_link_libraries(iaed PRIVATE dsap isode m)

# ---------------------------------------------------------------------------
# The run-time tables
# ---------------------------------------------------------------------------
#
# Each is a concatenation: the prefix ISODE ships, then the site's local
# additions, then the database proper. Keeping them in three files is what
# lets a site edit the middle one without merge conflicts on upgrade.
#
# The .local files are not in this directory, and that is not an oversight on
# anyone's part: ISODE's generation procedure has the installer copy them in
# by hand from config/, one cp per table (doc/isode-gen.8.md, under ALIASES
# DATABASE). Until that is done, "make all" in this directory stops at the
# first table -- which the legacy build hides, because its own MAKE line
# carries -k and keeps going. Verified here: a tier 2 build of this directory
# fails on aliases.local exactly as this one first did.
#
# So the default is taken from config/ automatically, and a file of the same
# name in this directory still wins. A site that wants its own table drops it
# here, as the manual says; everyone else gets a build that works unattended.
# .gitignore already ignores *.local, so a local copy stays local.

function(septet_table output)
	set(parts "")
	foreach(part IN LISTS ARGN)
		if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${part}")
			list(APPEND parts "${CMAKE_CURRENT_SOURCE_DIR}/${part}")
		elseif(EXISTS "${PROJECT_SOURCE_DIR}/config/${part}")
			list(APPEND parts "${PROJECT_SOURCE_DIR}/config/${part}")
		else()
			message(FATAL_ERROR
				"support/${output}: no ${part} in support/ or "
				"in config/.")
		endif()
	endforeach()
	add_custom_command(
		OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${output}"
		COMMAND "${CMAKE_COMMAND}" -E cat ${parts}
			> "${CMAKE_CURRENT_BINARY_DIR}/${output}"
		DEPENDS ${parts}
		COMMENT "Building ${output}"
		VERBATIM)
endfunction()

septet_table(isoaliases   aliases.local aliases.db)
septet_table(isoentities  entities.prefix entities.local entities.db)
septet_table(isomacros    macros.prefix macros.local macros.db)
septet_table(isobjects    objects.local objects.db)
septet_table(isoservices  services.local services.db)

add_custom_target(septet_tables ALL DEPENDS
	"${CMAKE_CURRENT_BINARY_DIR}/isoaliases"
	"${CMAKE_CURRENT_BINARY_DIR}/isoentities"
	"${CMAKE_CURRENT_BINARY_DIR}/isomacros"
	"${CMAKE_CURRENT_BINARY_DIR}/isobjects"
	"${CMAKE_CURRENT_BINARY_DIR}/isoservices")

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
#
# Destinations follow ISODE's own: listeners in SBINDIR, user programs in
# BINDIR, run-time tables in ETCDIR. Those are not a matter of taste here --
# compat/tailor.c compiles BINPATH, SBINPATH and ETCPATH in, so a table
# installed anywhere else is a table the programs will not find.
#
# Nothing worked before this. tsapd, isod, isoc, iaed, imisc and imiscd all
# stopped at "internal error for community", which is macro2comm() in
# compat/tailor.c:632 failing for each built-in community because isomacros
# was not at ETCPATH to be read.

install(TARGETS tsapd iaed isore
	RUNTIME DESTINATION "${CMAKE_INSTALL_SBINDIR}")

install(TARGETS isoc
	RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

# isod dispatches on argv[0], so ISODE installs one binary as isod.tsap and
# links the other five names to it. Symbolic here where ISODE used $(LN):
# the effect is the same and a symlink survives being copied about.
install(PROGRAMS "$<TARGET_FILE:isod>"
	DESTINATION "${CMAKE_INSTALL_SBINDIR}" RENAME isod.tsap)

# CMAKE_INSTALL_SBINDIR is expanded here, at configure time, while DESTDIR,
# CMAKE_INSTALL_PREFIX and the loop variable are escaped so that they survive
# into the install script. Bracket syntax looked tidier and was wrong: it
# deferred all four, and only the latter three exist at install time, so
# SBINDIR came out empty and the five links landed at the top of the prefix
# instead of beside isod.tsap. Caught by installing to a scratch prefix and
# looking, which is worth doing for anything whose output is a directory tree.
install(CODE "
	foreach(layer ssap psap acsap rtsap rosap)
		set(dest
			\"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_SBINDIR}/isod.\${layer}\")
		file(CREATE_LINK \"isod.tsap\" \"\${dest}\" SYMBOLIC)
		message(STATUS \"Linking: \${dest} -> isod.tsap\")
	endforeach()
")

# The tailor file first, then the five tables built above.
install(FILES isotailor
	DESTINATION "${SEPTET_ETCDIR}")

install(FILES
		"${CMAKE_CURRENT_BINARY_DIR}/isoaliases"
		"${CMAKE_CURRENT_BINARY_DIR}/isoentities"
		"${CMAKE_CURRENT_BINARY_DIR}/isomacros"
		"${CMAKE_CURRENT_BINARY_DIR}/isobjects"
		"${CMAKE_CURRENT_BINARY_DIR}/isoservices"
	DESTINATION "${SEPTET_ETCDIR}")

# lppd is deliberately not built here. It cannot be linked -- not in this
# build and not in ISODE's either -- and the reason is in ISODE's own library
# lists rather than in anything cmake does. See issue #10, which carries the
# symbol trace.
#
# The short form: libisode-lpp.a is built by extracting every member of every
# library and deleting acsapstub.o and acsapdse.o before re-archiving, and
# lppd.o pulls acsapaddr.o directly, for aei2addr and _str2aei. acsapaddr.c:87
# then calls str2aei_dse and aei2addr_dse, which acsapdse.c defines and which
# the merge has just thrown away. The call sits behind the runtime test
# "if (ns_enabled)" and no macro at all, in 8.0 as here, so no configuration
# switches it off. Restoring acsapdse.o does not help either: it reaches
# aetdase.o, which needs ts_read, defined only in psap/ts2ps.c, which calls
# TReadRequest -- back in the libtsap this configuration exists to avoid.
#
# Making it link would mean giving acsapaddr.c a way to omit the DSE path,
# which is new code rather than a port, so it waits for a decision rather
# than being invented here. libpsap2-lpp.a itself builds and is checked.

# The programs above, and the seven pages describing the tables they read.
# support/lppd.8c is the one page in this directory that is left out, because
# lppd is not built -- see the note above and issue #10.
septet_man(
	isoc.1c
	iaed.8c isod.8c isore.8c tsapd.8c
	isoaliases.5 isobjects.5 isoentities.5 isomacros.5
	isonsapsnpa.5 isoservices.5 isotailor.5)
