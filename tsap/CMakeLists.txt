# tsap/CMakeLists.txt - libtsap.a, the transport service
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
#
# Makefile's CFILES ends with $(CTSAP), and OFILES with $(OTSAP) and
# $(OSTRINGS). No config fragment in this tree sets any of the three, so all
# are empty; they are not reproduced here. doc/macros.md tracks them with the
# other orphans.

septet_library(tsap
	LINK compat
	SOURCES
		tsaprovider.c tsaperror.c tsapstate.c
		fd2tpkt.c str2tpkt.c text2tpkt.c
		tsaprespond.c tsapinitiate.c tsaplose.c
		tsaplisten.c tsapmgmt.c tsapmisc.c
		tp0ts.c ts2tcp.c ts2x25.c
		ts2bsd.c ts2sunlink.c ts2tli.c ts2xti.c)

septet_man(libtsap.3n)
