# compat/CMakeLists.txt - libcompat.a, the UNIX compatibility library
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# The source list is the one in Makefile's CFILES and must stay identical to
# it; util/gen-legacy-objs.py regenerates that file's OBJS line from this one
# and CI fails if the two have drifted.
#
# Note that almost nothing here is conditional, which looks wasteful and is
# not. ISODE's habit, set by ultrix25.c and hpuxx25.c long before this fork,
# is to compile every platform's file everywhere and let its own guard empty
# it out. Off-platform each of these contributes an archive member with no
# global symbols at all, so the linker never pulls it in. Guarding the list
# instead would mean teaching two build systems the same conditions.

septet_library(compat
	SOURCES
		general.c logger.c select.c signals.c
		asprintf.c explode.c implode.c isofiles.c isohost.c
			sel2str.c serror.c sprintb.c str2elem.c str2sel.c
			str2vec.c tailor.c
		baduser.c chkpassword.c getpassword.c putenv.c
		chrcnv.c cmd_srch.c lexequ.c lexnequ.c log_tai.c nochrcnv.c
			rcmd_srch.c smalloc.c sstr2arg.c strdup.c
		isoservent.c servbyname.c servbyport.c servbysel.c
		isoaddrs.c str2saddr.c str2taddr.c saddr2str.c taddr2str.c
			na2norm.c norm2na.c na2str.c pa2str.c nsapcmp.c
		internet.c internet_tli.c
		dgram.c
		camtec.c sunlink.c ubcx25.c
		ccurx25.c hpuxx25.c ultrix25.c x25addr.c
		isonsapsnpa.c char2bcd.c bcd2char.c
		ecvt.c insque.c sigmask.c syslog.c
		plan9.c plan9yydebug.c)

# tailor.c alone is compiled with the install paths. Makefile gives it its own
# rule for the same reason. The two version strings ride along with them: they
# are the same kind of thing -- a build-time constant the library reports at
# run time -- and putting them here means no new object file, so ISODE's
# module manifest and util/check-objs.py still agree about what libcompat.a
# holds.
set_source_files_properties(tailor.c PROPERTIES COMPILE_DEFINITIONS
	"BINPATH=\"${SEPTET_BINPATH}\";SBINPATH=\"${SEPTET_SBINPATH}\";ETCPATH=\"${SEPTET_ETCPATH}\";LOGPATH=\"${SEPTET_LOGPATH}\";SEPTET_VERSION=\"${SEPTET_VERSION}\";SEPTET_ISODE_VERSION=\"${SEPTET_ISODE_VERSION}\"")

# libicompat(3), which is ISODE's name for this library: its makefile builds
# libicompat.a where cmake builds libcompat.a, the target being named for the
# directory as every other module's is. The page keeps ISODE's name, since
# that is what the manual set and the other pages call it.
septet_man(libicompat.3)
