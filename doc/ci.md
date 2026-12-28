# CI topology `[proposed]`

Nothing here is built yet. This is the shape phase 6 should aim at, and the
reasoning for it, so that the reasoning can be argued with before any of it is
wired up.

## The constraint that fixes the shape

There is no GitHub Actions runner for any tier 2 or tier 3 target. GitHub
ships runner binaries for Linux (x64, ARM64, ARM32), macOS and Windows only.
Plan 9, Solaris and NetBSD cannot host one at all.

So a vintage target can never *be* a runner. It can only be a guest that a
runner drives from outside. That is not a workaround -- it is the better
arrangement anyway, because a guest then needs no CI agent, no toolchain for
one, and no network identity. `tests/cotp_probe.py` was written for exactly
this: an RFC 1006 client that needs no compiler on the machine under test and
no ISODE on the machine running it.

The corollary is the one that shapes everything below, and it is easy to miss:
**the runner doing the driving need not be local.** A GitHub-hosted runner can
boot a QEMU guest as readily as a machine in the house can -- that is what
`cross-platform-actions/action` does, and it has supported NetBSD since 0.3.0.
Hosted runners probably lack KVM, so the guest runs under TCG and is slow; for
a tree this size that is a nuisance, not a blocker. Settle it with `test -c
/dev/kvm` in a throwaway workflow rather than by argument -- GitHub's larger
runners gained hardware-accelerated nested virtualisation in 2023, and the
standard runner's position is not clearly documented.

## The split that matters most

The axis is **not** tier. An earlier draft of this file split the work tier 1
hosted / tiers 2-3 self-hosted, which was wrong, and wrong in a way that would
have put hardware in the loop for no reason. The right question for each
target is:

> Can this target be reconstructed from nothing, inside an ephemeral runner,
> from material we are allowed to redistribute?

Where the answer is yes, it belongs on a GitHub-hosted runner, whatever its
tier, because a hosted runner is disposable, costs no hardware, and can be
exposed to fork pull requests without risk. Where the answer is no, and only
there, it needs the local machine.

| Target | Where | Why |
| --- | --- | --- |
| Linux, cmake | hosted, native | tier 1 |
| **NetBSD** x86-64, i386 | **hosted, QEMU** | `cross-platform-actions/action` v1.9.0 |
| **NetBSD sparc64** | **hosted, QEMU** | **big-endian**, and the thing this project most needs checked |
| **NetBSD vax** | **hosted, QEMU** | VAX floating point is **not IEEE 754** |
| FreeBSD, OpenBSD | hosted, QEMU | same action; free extra cover for the same code paths |
| Solaris 2.x, SunOS 4.x | **local** | no action supports it, and the media is not ours to redistribute |
| Plan 9 4e | **local, for now** | MIT-licensed and redistributable; what is missing is something to drive it, there being no sshd for the run-steps-in-a-VM pattern to attach to |
| SPARC, big-endian | **local** | TCG either way; a weekly emulated build is cheaper in wall-clock on hardware we own than in hosted minutes |
| real vintage iron | **local** | the endgame, and nothing hosted can do it |

The consequence is that NetBSD -- called the most valuable target after Plan 9,
because it exercises the generic `BSD42` branches that 23 config headers select
and that phase 4d found broken -- turns out to need the local machine least of
all. It can run per commit, on GitHub's hardware, reachable by fork pull
requests, for nothing.

**And it goes further than that.** The action builds NetBSD 11.0 and 11.1 for
`sparc64` and `vax` as well as `x86-64`, `arm64` and `i386`. Two of those are
worth more to this tree than any amount of additional x86 coverage:

- **`sparc64` is big-endian.** An earlier draft of this file argued that the
  local Solaris SPARC guest was the most valuable target it had, because every
  byte-order assumption in a 1992 protocol stack is otherwise unverified. That
  argument was right about the need and wrong about where to meet it: a hosted
  runner will do it, per commit, for nothing. What the local Solaris SPARC
  guest still uniquely covers is *Solaris* on big-endian -- the `SYS5`
  branches -- which is a real but much narrower claim.
- **`vax` has no IEEE 754.** VAX `F`, `D` and `G` floating point are not IEEE,
  which makes it the only available test of ISODE's ASN.1 REAL handling:
  `psap/prim2real.c`, and the `ecvt` that `pepsy`, `posy` and `rosy` all dump
  REALs through, including the `compat/ecvt.c` added in phase 4b. Nothing else
  on this list would notice if that code were wrong. VAX is, incidentally,
  little-endian, so it tests float format and not byte order.

Neither was in the first draft of this file, which assumed a QEMU guest on a
hosted runner meant x86. Both are in `.github/workflows/runner-probe.yml`.

What is left for the local runner is a short list, and it is short for reasons
that survive scrutiny rather than for convenience: one licence problem, one
driving problem, one cost problem, and eventually real hardware.

## Why fork pull requests still decide the arrangement

`carrierdetect/septet` is private today, so the fork threat is currently nil.
The arrangement still matters, because it costs nothing to adopt now and is
expensive to retrofit later, and because the repository is meant to be public.

GitHub's own guidance is "we recommend that you do not use self-hosted runners
with public repositories". Anyone may fork a public repository and open a pull
request that edits its workflow files, and `pull_request` checks out and runs
the merged result. On self-hosted hardware that is arbitrary code execution by
strangers, on a machine in someone's house.

So: **no self-hosted job is ever reachable from a pull request.** Hosted jobs
answer pull requests; the local machine answers `schedule`,
`workflow_dispatch` and push to `main`. That removes the path rather than
mitigating it. Approval gates ("require approval for all outside
collaborators") should be set regardless, but an approval governs only who
starts a run, and reviewing a weekly diff for malice is a job nobody should
take on.

Note how little this costs once the axis above is right: the targets that a
stranger's pull request would most plausibly want to reach -- Linux and the
BSDs -- are exactly the ones already on hosted runners.

## Is a DMZ right?

Segmenting it: yes. Calling it a DMZ: not quite, and the difference changes
the rules you would write.

A DMZ exists to expose inbound services safely. A runner needs **no inbound
access at all** -- it makes an outbound HTTPS connection to GitHub on 443 and
long-polls for work, so no port need ever be forwarded to it. Build a DMZ in
the classical sense and the port-forwarding apparatus is the one part you do
not need.

The exposure runs the other way. The runner is where untrusted or very old
code executes, so the question is not what may reach it but **what it may
reach**. That makes the control an egress-filtered, laterally-isolated
segment: a build VLAN whose rules are mostly about outbound traffic and about
denying it any path to the rest of the house.

    Internet
        │   443 out, allowlisted; nothing in
    ┌───┴──────────────────────────────────────────┐
    │ router / firewall                            │
    └───┬───────────────────────────────┬──────────┘
        │                               │
        │  default deny, both ways      │
        │  (no lateral path at all)     │
    ┌───┴──────────┐            ┌───────┴──────────────────────────┐
    │ house LAN    │            │ build segment (its own VLAN)     │
    │ workstations │            │                                  │
    │ NAS, printer │            │  ┌────────────────────────────┐  │
    │ ...          │            │  │ runner host (Linux x64)    │  │
    └──────────────┘            │  │                            │  │
                                │  │  actions runner            │  │
                                │  │   unprivileged user        │  │
                                │  │   --ephemeral, one job     │  │
                                │  │                            │  │
                                │  │  qemu guests, each on      │  │
                                │  │  user-mode net with        │  │
                                │  │  restrict=on and hostfwd   │  │
                                │  │  bound to 127.0.0.1 only   │  │
                                │  │                            │  │
                                │  │   ┌──────┐ ┌──────┐        │  │
                                │  │   │plan9 │ │netbsd│  ...   │  │
                                │  │   └──────┘ └──────┘        │  │
                                │  └────────────────────────────┘  │
                                └──────────────────────────────────┘

Egress allowlist for the runner host: `github.com`, `api.github.com`,
`*.actions.githubusercontent.com` for the runner's own operation, plus
`*.githubusercontent.com` and whatever distribution mirror the host needs.
GitHub publishes the authoritative set machine-readably at `GET /meta`, under
`actions_inbound`, which is worth tracking rather than copying. Some firewalls
need CNAMEs followed recursively.

The guests need no egress once their images exist, and should be given none.

## Why the guests are not on the VLAN either

Each guest runs under QEMU user-mode networking with `restrict=on`, which
denies it the host network entirely while still honouring `hostfwd`. Its
only reachable face is a port on the runner host's loopback -- the arrangement
the Plan 9 guest already uses, as `hostfwd_add tcp:127.0.0.1:17102-:102`.

The probe then runs on the runner host and connects to `127.0.0.1`. So the
guest has no address on any network, cannot initiate anything, and still gets
fully exercised end to end. This is a second containment layer underneath the
VLAN, and it is free.

## Keeping state from accumulating

A self-hosted runner does not reset between jobs; files, caches and
credentials persist unless something clears them. Two measures:

- **Ephemeral registration.** Register with `--ephemeral` so the runner takes
  one job and deregisters. Pair it with a fresh working copy per job.
- **Golden image plus overlay.** Each guest is a read-only base image with a
  per-run `qcow2` overlay that is discarded afterwards. A vintage guest is
  then never maintained, only reset -- which is the only way a 1992 userland
  stays reproducible for years.

Neither is optional if the repository is ever public and anything
fork-reachable ever lands on this hardware. With the tier split above, nothing
fork-reachable does.

## Secrets

The vintage path should carry none. No deploy keys, no package-registry
tokens, no signing material on the runner host. If something must be
published, a tier 1 job on a hosted runner publishes it. Scheduled workflows
run only from the default branch, which conveniently limits what a scheduled
job can be made to do.

## Nightly, but only after a push

`schedule:` cron plus a guard step that exits early unless a commit landed
since the last run. Two caveats to design around: scheduled workflows run only
from the default branch, and GitHub disables them after 60 days of repository
inactivity, so a quiet patch will silently stop testing itself.

## The local machine's guests

Only the targets the table above leaves here. Everything else is hosted.

| Guest | Emulation | What it asserts | Risk |
| --- | --- | --- | --- |
| Plan 9 4e, i386 | `qemu-system-i386`, KVM | tier 3: APE build, `xtsapd` answers a CR | already working by hand, on 17102 |
| Solaris x86 2.x | `qemu-system-i386`, KVM | tier 2: the `SYS5` path, `ar rl`, `lex`/`yacc` | **highest.** 2.x on x86 is particular about disk and CPU settings |
| Solaris SPARC | `qemu-system-sparc`, TCG | tier 2: `SYS5` *on big-endian*. Plain big-endian cover is now hosted, via NetBSD/sparc64 | slow, and no host CPU helps: SPARC is a different architecture, so KVM is irrelevant |

Solaris SPARC was the most valuable thing on this list until NetBSD/sparc64
turned out to be available on a hosted runner. It is still worth having -- it
is the only place the `SYS5` branches meet big-endian -- but the general
byte-order question is answered elsewhere now, cheaply and per commit, and
this guest drops down the queue accordingly.

Plan 9 is the one that might yet move to a hosted runner, and the reason given
in an earlier draft of this file was wrong. It said nothing existed to drive a
Plan 9 guest, there being no sshd in a stock install, leaving the serial
console as the only option. That overlooked the obvious: the Plan 9-native
answer is not ssh at all, it is **rcpu**, driven from Unix by **drawterm**.

And someone has just built it. `cross-platform-actions/9front-builder`
produces a 9front image configured as a standalone cpu and auth server,
serving rcpu on TCP 17019 with the auth server on 567, and the action has a
`9front` branch to match. The pieces are real.

They are also not finished, and not quite ours:

- **Nothing is released.** The builder was created 30 November 2026, was last
  pushed 26 December, has no releases, and the action's 9front support sits on
  a branch rather than in a tag. Its most recent commits pin the action to
  particular commits to work around things found that week. There is nothing
  to depend on yet.
- **One version, one architecture.** 9front fqid 11952, `x86-64` only.
- **9front is not Plan 9 4th edition**, and the gap matters more here than it
  looks. The compilers share a lineage, so most of the traps in
  [plan9.md](plan9.md) would apply unchanged -- `pcc -s` eating the following
  `-o`, `8c` naming its output for the architecture, no `ln`, `/dev/sysname`.
  But 9front's APE has been extended since the fork, so the very thing that is
  most Plan 9-specific in this tree may not be exercised at all: if 9front
  supplies `ecvt`, `insque` or `syslog`, then a 9front build does not set
  `MISSING_ECVT` and friends, `compat/ecvt.c` compiles to an empty translation
  unit, and the code added in phase 4b is never reached. A 9front config would
  be a different config header giving different answers -- `config/9front.h`,
  honestly named, not `plan9.h` reused.

So the asymmetry is the thing to hold on to: **a failure on 9front would be a
real signal; a success would not prove 4e works.** That makes it a regression
canary rather than evidence of support, which is worth having -- but worth
having later, free, when it is released, rather than by adapting a
fast-moving unreleased builder now.

Adapting it to 4e specifically would mean a Packer template installing 4e
rather than 9front, and a drawterm that still speaks `p9sk1`; 9front's own
drawterm has moved to `dp9ik`. That is real work in somebody else's repository,
for a payoff the local guest already provides.

Plan 9 4e therefore stays local, as the authority. `[open]` Whether **9front
is a target in its own right** is a separate question, and a fair one -- it is
the living Plan 9, and this project is aimed at people who would run it. If it
is, the builder becomes directly useful rather than a proxy, and deserves
watching.

Solaris stays local for a reason no amount of effort changes: the media is not
ours to redistribute. An image cannot go into a public workflow, a container
registry, or an Actions cache without a licence that permits it.

### The licence is not what keeps 4e local

Worth stating plainly, because the axis above invites the assumption that it
is. **Plan 9 editions 1 through 4 are MIT-licensed**: Nokia transferred the
copyright to the Plan 9 Foundation in March 2021, and the Foundation
relicensed the historical editions under MIT `[seen]`. A few components keep
their own terms -- the fonts carry their own trademark and copyright, and
`bzip2` is under the bzip2 licence -- so an image would need those checked,
but a 4e image is redistributable in a way Solaris media is not. ISODE's own
licence is a separate matter and does not arise: a CI image carries Plan 9,
not Septet, and the source is fetched into it at build time.

So the thing that keeps 4e local is not permission but **driving it**: there
is no sshd for the run-steps-in-a-VM pattern to attach to, and the serial
console or rcpu route has to be built. Both are tractable, and both are work
in a repository other than this one. The order that follows is: get the
hosted cover first, keep 4e local meanwhile, and treat an image as a later
want rather than a blocked one.

### What a custom image would actually take

Two pieces, and only the second is hard.

1. **An image.** `cross-platform-actions` builds each guest with Packer into a
   qcow2 carrying an sshd and a known key, published as a GitHub release. A 4e
   equivalent is a Packer template -- or any reproducible recipe -- that
   installs 4e and configures whatever will drive it.
2. **Something to drive it.** The whole pattern rests on the host being able
   to say "run this and give me the output and the exit status". ssh does that
   and Plan 9 has no ssh. `rcpu` driven by `drawterm` does it, which
   `9front-builder` demonstrates, but 9front's drawterm speaks `dp9ik` and 4e
   wants `p9sk1`. The alternative needs no action at all: boot QEMU
   `-nographic` from a plain workflow step, have the image build on startup
   and write its results to a 9P or shared-directory mount, and read them
   back from the step. Less elegant, no new repository, and it answers the
   same question.

Nothing about this needs a self-hosted runner. **GitHub-hosted Ubuntu runners
have nested virtualisation**, which is what the `kvm` job in the probe
workflow was sent to confirm; QEMU with KVM acceleration runs there. A local
runner buys persistence and real hardware, not the ability to boot a guest.

## What CI can honestly assert per tier

Cadence follows from where a target runs, not from its tier -- which is the
whole point of getting the axis right.

- **Hosted, per commit**: Linux builds clean and the unit tests pass; NetBSD,
  and probably FreeBSD and OpenBSD, build clean too. Once the tree installs,
  `xtsapd` answers the probe on Linux. Pull requests included, forks included.
  This is the bulk of the cover, and none of it touches our hardware.
- **Local, nightly after a push**: Solaris x86 builds and answers the probe.
- **Local, weekly**: Solaris SPARC, the same, slowly -- and big-endian, which
  nothing else checks.
- **Local, on a human's say-so**: Plan 9. It has no package manager, so its
  image is a fixed artefact rather than something kept current. That makes its
  result a stable point of comparison, and also means a stale image will never
  announce itself.

Note what is *not* claimed: no tier runs a conformance suite, and the probe
checks one Connection Request. It is a smoke test with good provenance, not
proof of interoperability.

## Open questions

- **Runner hardware**: a Mele Quieter. The Quieter line is Intel N-series and
  Celeron, all of which carry VT-x, so KVM should be available for the x86
  guests -- confirm with `kvm-ok` from `cpu-checker`, and check `/dev/kvm`
  group permissions, which commonly block the runner's user even when the
  device exists. It will not help the SPARC guest, which is TCG regardless.
  RAM is the thing to check next: one guest at a time is comfortable, two is
  probably the limit.
- **Repository visibility**: private today. The hosted/local split is designed
  for public anyway, since it costs nothing now and is awkward to retrofit.
- **Does KVM exist on hosted runners?** Worth one throwaway workflow to find
  out, because it decides whether NetBSD runs per commit or nightly.
- Does a local guest build the tree itself over SSH, or does the runner
  cross-compile and copy in? Building in-guest is the honest test and is what
  these platforms are for.
- Plan 9 has no package manager, so its image is a fixed artefact rather than
  something kept current. That makes its results a stable point of comparison
  and also means a stale image will never tell you it is stale.
