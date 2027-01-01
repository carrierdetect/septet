# ssap/CMakeLists.txt - libssap.a, the session service
#
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>

septet_library(ssap
	LINK compat
	SOURCES
		ssaprovider.c ssaperror.c
		str2spkt.c text2spkt.c tsdu2spkt.c
		ssapexec.c ssaprespond.c ssapinitiate.c
		ssapexpd.c ssaptyped.c
		ssapcapd1.c ssapcapd2.c
		ssaptoken.c ssapactivity.c
		ssapmajor1.c ssapmajor2.c
		ssapminor1.c ssapminor2.c
		ssapresync1.c ssapresync2.c
		ssapabort.c ssapreport.c
		ssaprelease1.c ssaprelease2.c
		ssapwrite.c ssapactchk.c ssapselect.c ssaplose.c)

septet_man(libssap.3n)
