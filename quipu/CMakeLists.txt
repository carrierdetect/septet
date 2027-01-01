# quipu/CMakeLists.txt - the QUIPU DSA and the dish user agent
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# QUIPU is ISODE's X.500(1988) directory: a DSA, and dish, the shell-like DUA
# that drives it. Neither has been in the cmake build until now, so neither
# has been compiled by a modern toolchain in this tree -- the signature bug
# fixed in malloc.c, found by reading rather than by building, is a fair
# sample of what sixty uncompiled files can hold.
#
# What the DSA is, in one paragraph, because the file names do not say it:
# conn*.c is the DSA-to-DSA association state machine, task*.c and oper*.c the
# two halves of an operation in flight (a task is work this DSA was asked to
# do, an operation is work it asked another DSA for), ds_*.c the eight DAP
# operations, dsa_chain.c and referral.c the two ways a request leaves here,
# turbo_*.c the on-disk index, and entry_load.c/entry_dump.c the EDB file
# format that is both QUIPU's database and its replication mechanism.
#
# Deliberately not built, as in ISODE's own "all":
#
#   malloc_test.c, testedb.c   test drivers
#   turbo/                     edb2dbm and friends, offline index tools
#
# malloc.c is built, and it is not the debugging aid an earlier version of this
# comment called it: it defines malloc, free, realloc, calloc and cfree with no
# guard around them, so linking it into this program replaces the C library's
# allocator for the whole DSA. ISODE made that a choice -- "Remove these two
# definitions if you do not want the QUIPU optimised malloc", quipu/Makefile:24
# -- but the default was to link it, and it is the default here. There is no
# qmalloc() in the file; the legacy Makefile compiles malloc.c a second time as
# qmalloc.o with -DMALLOC_TEST, for the test driver.

add_executable(quipu
	sys_init.c sys_tai.c tai_args.c tai_init.c control.c acl_info.c
	eis_select.c parse2.c schema.c dsp_cache.c entry_dump.c entry_load.c
	ds_read.c ds_add.c ds_compare.c ds_modify.c ds_modifyrdn.c ds_list.c
	ds_remove.c ds_search.c ds_abandon.c ds_bind.c get_dsa_info.c
	update.c find_entry.c referral.c ds_init.c net_init.c dsa.c conn.c
	task_act.c oper_act.c di_block.c task_select.c dsa_work.c dsa_chain.c
	dsa_wait.c conn_disp.c conn_init.c conn_release.c conn_request.c
	conn_retry.c conn_finish.c conn_abort.c task_invoke.c task_result.c
	task_error.c task_ureject.c oper_invoke.c oper_result.c oper_error.c
	oper_preject.c oper_ureject.c pseudo.c shadow.c turbo_disk.c
	turbo_debug.c turbo_search.c checkacl.c malloc.c)

# Compiling an allocator needs -fno-builtin, and this one had been compiled
# without it. gcc and clang recognise "malloc, then zero the whole block" and
# rewrite it as a call to calloc -- and calloc in malloc.c:811 is exactly that
# shape, so the rewrite lands inside calloc itself and it calls itself until
# the stack runs out. Measured here at -O2 before the flags below: "call
# <calloc>" in calloc's own disassembly, and ros.quipu died with SIGSEGV on
# the first calloc in the process, the argv copy at dsa.c:203, before it had
# printed a thing. At -O0 the transform does not fire, which is the only
# reason a Debug CI build ever saw a working DSA.
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
	set_source_files_properties(malloc.c PROPERTIES COMPILE_OPTIONS
		"-fno-builtin-malloc;-fno-builtin-calloc;-fno-builtin-realloc;-fno-builtin-free")
endif()

# This stamp goes on the wire, which no other one does. ds_init.c:113 writes
# quipuversion into the DSA's own Directory entry as the version attribute, so
# a peer reads it -- and quipu_version_7() in get_dsa_info.c parses a peer's
# copy to decide whether to shadow to it (shadow.c:74), whether to chain or
# look up through it (find_entry.c:112 and :136) and whether a read needs a
# pseudo-DSA (ds_read.c:318).
#
# The parse is atoi-crude: it takes the text up to the first space, requires it
# to be exactly "quipu", and wants major*10+minor >= 68. Run against the real
# function, compiled out of this file:
#
#   TRUE    quipu 6.8 #69 (trellis) of Thu Nov 15 ... 1990
#   TRUE    quipu 8.0 #1 (ctrl1) of Fri 1 Jan ... 2027
#   TRUE    quipu 2027.1 #1 (ctrl1) of Fri 1 Jan ... 2027
#   FALSE   quipu(septet) 8.0 #1 (ctrl1) of Fri 1 Jan ... 2027
#   FALSE   septet 2027.1 #1 (ctrl1) of Fri 1 Jan ... 2027
#
# So the number here is free to change -- CalVer included -- and the name is
# not. Renaming the module in this stamp, or using version.sh's note field to
# mark the fork, turns the peer test off silently: no error, no log line, just
# a DSA that stops being shadowed to.
#
# Decided: the stamp keeps ISODE's own string, "quipu 8.0", both halves. The
# name because the parse demands it, and the number because 8.0 is what this
# DSA's replication behaviour actually is -- an upstream ISODE 8.0 peer is
# entitled to read it and believe it. version.major and version.minor here
# stay 8 and 0, deliberately not tied to the VERSION file: Septet's release
# number is what -V reports, and it has no business on the wire. The number
# is the lever held in reserve, for the day the non-standard replication
# changes and a peer needs telling. util/check-install.sh reads the stamp back
# out of the installed sbin/ros.quipu and fails if either half has drifted.
# See doc/versioning.md and doc/x500.md.
septet_version_stamp(quipu stamp)
target_sources(quipu PRIVATE "${stamp}")

# -ldsap then -lisode, as ISODE's link line has it. dsap carries PEPYPATH and
# the generated headers along the link.
target_link_libraries(quipu PRIVATE dsap isode m)
target_include_directories(quipu PRIVATE
	"${CMAKE_CURRENT_SOURCE_DIR}"
	"${CMAKE_CURRENT_BINARY_DIR}")

# dish is a module in its own right, with its own version.major and its own
# Makefile, so it is built from its own directory rather than from here. The
# version stamp is the reason it has to be: version.sh reads version.major
# from the module's source directory, and from here that is quipu's.
add_subdirectory(dish)

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
#
# ISODE installs the DSA as ros.quipu, not quipu: the ros. prefix is how
# tsapd and isod find a responder for an application context, so the name is
# part of the interface rather than decoration.

install(PROGRAMS "$<TARGET_FILE:quipu>"
	DESTINATION "${CMAKE_INSTALL_SBINDIR}" RENAME ros.quipu)

install(FILES quiputailor
	DESTINATION "${SEPTET_ETCDIR}")

septet_man(quipu.8c quiputailor.5)
