#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
"""Check that a build produced everything it was supposed to.

An exit status is not a pass signal in this tree. ISODE's own `make
everything` prints "build succeeded" and returns 0 with a source file
uncompiled, because config/CONFIG.make passes -k; that is measured, not
theoretical, and it is written up in AGENTS.md. The cmake build does fail
honestly, so for tier 1 the status can be believed -- but a check that names
the missing artefact is more useful than one that only says "something went
wrong", and it costs nothing to keep the habit on the build that does not
need it, against the day CI grows a job for the build that does.

    cmake -B build && cmake --build build
    python3 util/check-build.py build

Adding a library or a program means adding it here. That is deliberate: the
alternative is deriving the list from the build itself, which cannot fail,
and so cannot notice a target that silently stopped being built.

Tier 1 tooling: this runs in CI, not on Plan 9 or Solaris. See plan.md.

Exit 0 if everything expected is present, 1 if anything is missing, 2 if the
build directory cannot be read.
"""
import os
import sys

# The 14 libraries, in the order CMakeLists.txt adds their directories.
LIBRARIES = [
    'libcompat.a', 'libdirent.a', 'libtsap.a', 'libssap.a', 'libpsap.a',
    'libpepsy.a', 'libpepy.a', 'libpsap2.a', 'libacsap.a', 'librosap.a',
    'librtsap.a', 'libronot.a', 'librosy.a',
    # RFC 1085 presentation services over TCP: a replacement for libpsap2.a
    # rather than an addition, and not merged into libisode.a for that reason
    'libpsap2-lpp.a',
    # ISO 8571, the file service. Not in libisode.a either: ISODE keeps it a
    # library of its own and links it ahead of libisode.a where it is wanted
    'libftam.a',
    # the virtual terminal. ISODE's libvt.a holds only the ten pepy outputs;
    # this one holds the nine hand-written objects too, which comes to the
    # same closure once each program links it
    'libvt.a',
    # and the merged archive built from the thirteen above
    'libisode.a',
    # the X.500 directory: the three parts, their merged archive, and the
    # command library dish and the other DUAs are built from
    'libx500as.a', 'libdsapcommon.a', 'libdsapnet.a', 'libdsap.a',
    'libdish.a',
]

# The 13 programs. The three ASN.1 compilers are built to run during the
# build itself, so their absence breaks everything downstream; the daemons
# and test drivers are what the suite is for.
PROGRAMS = [
    'xpepsy', 'xpepy', 'xposy', 'xrosy',   # ASN.1 compilers
    'pepytest', 'pp', 'acsaptest',         # test drivers
    'psaptest', 'hex2pe', 'dec2pe',
    # FTAM: the responder, the user agent (built as xftam, since libftam.a
    # has the name ftam), and the two gateways
    'ftamd', 'xftam', 'ftamd-ftp', 'ftpd-ftam',
    # ISO 9040/9041: the daemon and the client, the latter built as xvt for
    # the same reason xftam is
    'vtd', 'xvt',        # presentation-element tools
    'tsapd', 'isod', 'isoc', 'isore',      # transport daemon and friends
    'iaed',                                # the same listener, via X.500
    'imisc', 'imiscd',                     # IMISC client and server
    'quipu', 'dish',                       # the DSA and its user agent
    'unittests',                           # the Unity tests, run by ctest
]


def find(root, name):
    for dirpath, _, filenames in os.walk(root):
        if name in filenames:
            return os.path.join(dirpath, name)
    return None


def main():
    if len(sys.argv) != 2:
        print(f'usage: {sys.argv[0]} <build-directory>', file=sys.stderr)
        return 2
    root = sys.argv[1]
    if not os.path.isdir(root):
        print(f'not a directory: {root}', file=sys.stderr)
        return 2

    missing = []
    for kind, names in (('library', LIBRARIES), ('program', PROGRAMS)):
        for name in names:
            path = find(root, name)
            if path is None:
                missing.append((kind, name))
            elif kind == 'program' and not os.access(path, os.X_OK):
                missing.append((kind, name + ' (present but not executable)'))

    if missing:
        print(f'{len(missing)} expected artefact(s) missing from {root}:')
        for kind, name in missing:
            print(f'  {kind}: {name}')
        print('\nEither the build did not finish, or a target stopped being')
        print('built and nothing else noticed. If a target was removed on')
        print('purpose, remove it from this file in the same commit.')
        return 1

    print(f'build complete: {len(LIBRARIES)} libraries, {len(PROGRAMS)} '
          f'programs, all present in {root}')
    return 0


if __name__ == '__main__':
    sys.exit(main())
