#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2026 Andrew Back <andrew@carrierdetect.com>
"""Check that the two builds agree on what each library is made of.

h/config.h is one of the two places tier 1 and tiers 2 and 3 meet; the object
lists are the other, and the riskier one. A module names its objects twice --
in CFILES in its Makefile, and in its CMakeLists.txt -- and nothing in either
build would notice them drifting, because each builds perfectly well from its
own copy. The first sign would be a function missing on Plan 9 that is
present on Linux, months later and nowhere near the change that caused it.

This reads the manifest cmake writes at configure time, which is what cmake
actually used rather than a guess at what its files say, so a list built from
a variable or a loop is still seen correctly. Generate it by configuring:

    cmake -B build && python3 util/check-objs.py build/septet-objects.txt

Tier 1 tooling: this runs in CI, not on Plan 9 or Solaris. See plan.md.

Exit 0 if the lists agree, 1 if any module's do not, 2 if the inputs cannot
be read.
"""
import os
import re
import sys

CFILES = re.compile(r'^CFILES\s*=\s*(.*)$', re.M)
VARIABLE = re.compile(r'^\$\((.*)\)$')
# Make's own assignments, for the one round of expansion in makefile_cfiles.
# ISODE's variable names include hyphens, as in HAND-C.
ASSIGN = re.compile(r'^([A-Za-z0-9_-]+)\s*=\s*(.*)$', re.M)


# A cmake target whose name is not the name of the directory it is built
# from. The three X.500 libraries are subdirectories of dsap/, which is itself
# only an archive of them, and dish is a subdirectory of quipu/.
SUBDIRS = {
    'x500as': 'dsap/x500as',
    'dsapcommon': 'dsap/common',
    'dsapnet': 'dsap/net',
    'dish': 'quipu/dish',
    'psap2lpp': 'psap2-lpp',
}


def read_manifest(path):
    """module -> {'source': [...], 'generated': [...]}"""
    modules = {}
    with open(path, encoding='utf-8') as fh:
        for line in fh:
            if line.startswith('#') or not line.strip():
                continue
            parts = line.rstrip('\n').split('\t')
            if len(parts) != 3:
                raise ValueError('bad manifest line: %r' % line)
            module, kind, files = parts
            modules.setdefault(module, {})[kind] = files.split()
    return modules


def makefile_cfiles(path):
    """CFILES as (sources, variables), or None if there is no CFILES line."""
    with open(path, encoding='latin1') as fh:
        text = fh.read()
    # A continued line is one line; join before matching, or the list stops
    # at the first backslash.
    text = text.replace('\\\n', ' ')
    m = CFILES.search(text)
    if not m:
        return None
    items = m.group(1).split()
    # One round of expansion against assignments in the same Makefile, so that
    # a CFILES written entirely in variables still names its sources.
    # dsap/x500as is the case that needs it: its CFILES is $(HAND-C) and
    # $(PESPY-C), the hand-written source and the generated tables. A variable
    # that is not assigned here stays unexpanded and is reported as such,
    # which is what the build-wide ones like $(CTSAP) want.
    assigned = dict(ASSIGN.findall(text))
    expanded = []
    for item in items:
        name = VARIABLE.match(item)
        if name and name.group(1) in assigned:
            expanded.extend(assigned[name.group(1)].split())
        else:
            expanded.append(item)
    sources, variables = [], []
    for item in expanded:
        (variables if VARIABLE.match(item) else sources).append(item)
    return sources, variables


def main():
    if len(sys.argv) < 2:
        print(__doc__.strip(), file=sys.stderr)
        return 2
    manifest_path = sys.argv[1]
    root = sys.argv[2] if len(sys.argv) > 2 else os.path.dirname(
        os.path.dirname(os.path.abspath(__file__)))

    try:
        modules = read_manifest(manifest_path)
    except (OSError, ValueError) as exc:
        print('cannot read the manifest: %s' % exc, file=sys.stderr)
        return 2

    if not modules:
        print('the manifest names no modules; did cmake configure?',
              file=sys.stderr)
        return 2

    bad = 0
    checked = 0

    for module in sorted(modules):
        entry = modules[module]
        expected = entry.get('source', [])
        generated = set(entry.get('generated', []))
        excluded = set(entry.get('excluded', []))

        mk = os.path.join(root, SUBDIRS.get(module, module), 'Makefile')
        try:
            found = makefile_cfiles(mk)
        except OSError as exc:
            print('%s: cannot read its Makefile: %s' % (module, exc))
            bad = 1
            continue

        if found is None:
            print('%s: its Makefile has no CFILES line.' % module)
            bad = 1
            continue

        sources, variables = found

        # CFILES spells a source from another directory $(TOPDIR)x/y.c, and
        # the manifest records it x/y.c, so drop the variable and compare the
        # paths. Keeping the directory matters: psap2-lpp compiles
        # psap2/psap2error.c, and a bare psap2error.c would equally match one
        # of its own, which is the kind of drift this check exists to catch.
        sources = [s[len('$(TOPDIR)'):] if s.startswith('$(TOPDIR)') else s
                   for s in sources]

        # A generated source appears in the Makefile in a rule of its own,
        # not in CFILES -- except in ronot, which lists its tables there.
        # Accept either, by taking the generated names out of both sides.
        sources = [s for s in sources if s not in generated]

        # And drop what the module has declared is in CFILES but not in the
        # library. See NOT_IN_LIBRARY in cmake/SeptetLibrary.cmake.
        sources = [s for s in sources if s not in excluded]

        if sorted(sources) == sorted(expected):
            checked += 1
            notes = []
            if variables:
                notes.append('CFILES also has %s, empty in this tree'
                             % ' '.join(variables))
            if excluded:
                notes.append('%s in CFILES but not in the library'
                             % ' '.join(sorted(excluded)))
            if notes:
                print('%-8s ok (%d source%s; %s)'
                      % (module, len(expected),
                         '' if len(expected) == 1 else 's',
                         '; '.join(notes)))
            else:
                print('%-8s ok (%d source%s)'
                      % (module, len(expected),
                         '' if len(expected) == 1 else 's'))
            continue

        bad = 1
        only_mk = sorted(set(sources) - set(expected))
        only_cm = sorted(set(expected) - set(sources))
        print('%s: the two builds disagree.' % module)
        if only_mk:
            print('  in %s/Makefile only: %s' % (module, ' '.join(only_mk)))
        if only_cm:
            print('  in %s/CMakeLists.txt only: %s'
                  % (module, ' '.join(only_cm)))
        print('  -> if cmake is right, CFILES should read:')
        print('     CFILES\t=\t' + ' \\\n\t\t'.join(
            _wrap(expected + variables)))

    # Coverage, so that a module nobody has written a CMakeLists.txt for is
    # visible rather than simply absent. A directory with a Makefile that has
    # no CFILES builds no library and is not expected here; one that cmake
    # builds as programs rather than a library has no object list to compare.
    # Keyed by directory, not by module: a target's name need not be its
    # directory's. psap2lpp lives in psap2-lpp, because the version stamp
    # turns a module name into a C identifier and a hyphen does not survive
    # that, so without the mapping the directory looks uncovered and the
    # module it holds is reported as having no library of its own.
    covered = set(modules) | {SUBDIRS.get(m, m) for m in modules}

    missing, programs = [], []
    for name in sorted(os.listdir(root)):
        mk = os.path.join(root, name, 'Makefile')
        if name in covered or not os.path.isfile(mk):
            continue
        try:
            if not makefile_cfiles(mk):
                continue
        except OSError:
            continue
        if os.path.isfile(os.path.join(root, name, 'CMakeLists.txt')):
            programs.append(name)
        else:
            missing.append(name)

    print()
    print('%d module%s checked.' % (checked, '' if checked == 1 else 's'))
    if programs:
        print('%d built by cmake with no library of its own: %s'
              % (len(programs), ' '.join(programs)))
    if missing:
        print('%d not yet built by cmake: %s'
              % (len(missing), ' '.join(missing)))

    return 1 if bad else 0


def _wrap(items, width=60):
    """Group items into lines of about `width` characters."""
    lines, line = [], ''
    for item in items:
        if line and len(line) + 1 + len(item) > width:
            lines.append(line)
            line = item
        else:
            line = (line + ' ' + item) if line else item
    if line:
        lines.append(line)
    return lines


if __name__ == '__main__':
    sys.exit(main())
