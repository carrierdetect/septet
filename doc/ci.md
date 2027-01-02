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
Whether hosted runners have KVM was left to a throwaway workflow rather than
settled by argument. They do, with a catch, and the measured boot times turn
out not to depend on it much -- see **What the probe found** below.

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
| **Linux, cmake, TP4 over netiso** | **hosted, native** -- added 2 January 2027 | the TP4 provider compiles in no other job, and nothing held the eight fixes that made it compile |
| **NetBSD** x86-64, i386 | **hosted, QEMU** | `cross-platform-actions/action` v1.9.0 |
| **NetBSD sparc64** | **hosted, QEMU, per commit** -- ~55 min, free now the repo is public `[seen]` | **big-endian**, and the thing this project most needs checked |
| **NetBSD vax** | **local**, SIMH -- it did not boot in time when hosted `[seen]` | VAX floating point is **not IEEE 754** |
| FreeBSD, OpenBSD | hosted, QEMU | same action; free extra cover for the same code paths |

Measured on `0d9ff9d0`, the three jobs that ran then: Linux under a minute,
NetBSD x86-64 two minutes, NetBSD sparc64 **56**. The TP4 job added on
2 January 2027 is a fourth, and not measured here yet; it is a second native
Linux build plus a two-second build of netiso, so expect it to sit beside the
first `[estimate]`. The sparc64 figure above
said ~35 until that run; it is emulated, so it tracks the size of the tree and
will keep drifting as directories are wired in. Treat it as the one job worth
waiting for rather than as a fixed cost, and re-measure it rather than trusting
this line -- a stale number here is what made a healthy 45-minute run look
stuck.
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

## What it costs `[check]`

Both `carrierdetect` and the personal account are on **GitHub Free**, which
includes **2,000 Actions minutes a month** for private repositories. An
organization's allowance is its own, separate from the owner's personal one,
so the two do not compete. Public repositories do not consume the allowance at
all on standard runners, and self-hosted runners never do at any visibility.
These figures want re-checking against the billing page: third-party sources
report a move to a dollar-denominated allowance in late 2026 that works out to
the same minutes, and the published docs have not caught up.

**Nothing here can produce a bill.** The default spending limit on a
monthly-billed account is $0, which blocks usage beyond the included amount
rather than charging for it. The failure mode is a halt, not an invoice --
with one wrinkle worth knowing: that limit is shared with GitHub Packages, and
exhausting it disables both.

### Billing rounds each job up to the nearest minute

This, not the emulation, is what shapes the bill. The probe run did 5m 51s of
real work across five jobs and cost **9 minutes**:

| Job | Real | Billed |
| --- | --- | --- |
| kvm check | 6s | 1 |
| x86-64 | 28s | 1 |
| i386 | 34s | 1 |
| sparc64 | 141s | 3 |
| vax | 142s | 3 |
| | 5m 51s | **9** |

So many small jobs cost more than their work, and splitting a cheap check into
its own job costs a minute every time.

**These are boot-and-probe times, and an earlier draft of this file read them
as though they were builds.** They are not. The probe booted each guest and
ran `uname`, `cc` on a twenty-line program and a link check; it never built
the tree. Building it is a different order of work, and the correction is
below under **What a build actually costs**. The per-commit arithmetic that
once said "Linux plus the three NetBSD guests, about 8 billed minutes" was
built on this mistake.

### Why the emulated guests stay hosted anyway

The intuition that emulation belongs on hardware we own does not survive the
measurements.

- **It would be slower.** The hosted runner is an AMD EPYC 7763; the Mele is
  an Intel N-series. TCG leans on single-core throughput, so a local SPARC
  guest takes longer than a hosted one -- measured now, not guessed: 35 minutes
  to build on an i3-8109U. That trades wall-clock, which is scarce, for
  minutes, which are free on a public repository.
- **It would lose fork cover.** A self-hosted runner cannot safely run fork
  pull requests -- the reason the whole hosted/local axis exists. Moving
  NetBSD local removes it from PR cover, which is most of its value.

**VAX is the exception, and goes local.** Its cost is unbounded: a boot window
long enough to be useful is burned in full whether the guest comes up or not,
so each attempt is about 1% of the month. It also gains nothing from being
hosted -- SIMH simulates a foreign architecture, so no host CPU feature helps
it, and the Mele's lack of any is irrelevant. Slow and free beats slow and
metered.

That last phrase rests on self-hosted runners being free, which is true today
but less settled than it looks: GitHub announced a $0.002-a-minute platform
charge covering self-hosted usage on **private** repositories from 1 March
2026, then postponed it days later without naming a new date `[seen]`. Public
repositories were excluded from that charge, so going public protects this
argument as well as the hosted one. Worth re-reading before any decision leans
on it again.

## What CI can honestly assert per tier

Cadence follows from where a target runs, not from its tier -- which is the
whole point of getting the axis right.

- **Hosted, per commit**: Linux builds clean, the unit tests pass, and the
  four checks hold. **NetBSD x86-64 and sparc64** build clean, run the unit
  tests, and round-trip the test vectors `[seen]` -- the latter on a big-endian machine, which is
  the single most valuable thing CI asserts. FreeBSD and OpenBSD probably come
  free on the same action `[estimate]`. i386 is left out for now: another
  guest's minutes for one distinct property, an `off_t` wider than `long`, and
  no defect has yet come from it `[open]`. Linux installs the tree and
  `tsapd` answers the probe `[seen]`; NetBSD installs and starts the listener
  but does not probe it, because neither image carries python3 and pulling one
  in through pkgin to run a single script is not worth the minutes on an
  emulated guest. Pull requests included, forks included.
  Since 2 January 2027 a fourth hosted job builds the **TP4** configuration
  against netiso's headers, fetched from `carrierdetect/netiso` at `main`
  and found through `pkg-config`. It asserts that the provider compiles, that
  `ts2bsd.c` and not one of its three alternatives supplies the entry points,
  and nothing more: `BSD_TP4` is `socket(AF_ISO, ...)` and Linux has no such
  domain, so there is nothing to run until netiso's wrapper exists `[open]`.
  This is the bulk of the cover, and none of it touches our hardware.
- **Local, on a human's say-so**: NetBSD/vax, the only non-IEEE target there
  is, moved off hosted on cost grounds -- see **What it costs**. It needs a
  far longer boot window before it reports at all `[open]`.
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

## What the probe found `[seen]`

`.github/workflows/runner-probe.yml`, run 52287758131 on 2026-12-28, on
`ubuntu-26.04` hosted runners. Three questions, three answers, plus one it
did not get to.

### KVM is there, and the runner cannot open it

```
/dev/kvm EXISTS
crw-rw---- 1 root kvm 10, 232 Dec 28 11:39 /dev/kvm
but this user CANNOT open it -- group permissions
uid=1001(runner) gid=1001(runner) groups=1001(runner),4(adm),100(users),112(docker),999(systemd-journal)
svm
model name	: AMD EPYC 7763 64-Core Processor
INFO: /dev/kvm exists
KVM acceleration can be used
```

So the device node exists on a standard hosted runner, the host CPU is an AMD
EPYC 7763 with `svm`, and `kvm-ok` passes. `runner` is also **not in the `kvm`
group**, and this file read that as decisive: nothing could open the device
without a `sudo chmod 666 /dev/kvm` first.

**That inference was wrong, and the real jobs disproved it.** NetBSD/x86-64
boots in **16 seconds** and builds the tree in **20**, against three minutes
for the same build under TCG on a local machine `[seen]`. Nothing but hardware
virtualisation accounts for the difference. The action asks for
`accel=hvf:kvm:tcg` and QEMU takes the first that works, so whatever the group
listing implies, the process does get KVM -- a conclusion drawn from the
measured build, not from the permissions.

The lesson is about method rather than KVM. `kvm-ok` checks the CPU flags and
the device's existence, not whether a caller can open it; `id` says what
groups a shell has, not what a `sudo`-capable action can arrange. Neither
answers the question, and the probe asked both instead of simply timing a
build. **Time the work.**

Two vCPUs and 7.7 GiB of RAM, which bears on how many guests a job can run at
once: one, comfortably.

### It does not matter much, because TCG was fast enough

| Job | Boot | Commands | Total |
| --- | --- | --- | --- |
| NetBSD x86-64 | 21s | ~1s | 28s |
| NetBSD i386 | 27s | ~1s | 34s |
| NetBSD sparc64 | 114s | 22s | 141s |
| NetBSD vax | 136s, then gave up | -- | 142s (failed) |

Nothing in the log shows `cross-platform-actions` passing `-accel kvm`, and
given the group permissions it cannot have been using it. These are therefore
**TCG numbers**, and they are good enough: a half-minute for the x86 guests
and under two and a half minutes for big-endian SPARC. The earlier worry that
"the guest runs under TCG and is slow" was right about the mechanism and
wrong about the consequence. Chasing the `chmod` is an optimisation, not a
prerequisite -- **NetBSD x86-64, i386 and sparc64 can all run per commit.**

### The ABI, measured instead of assumed

All three guests are NetBSD 11.0, `cc (nb3 20260326) 12.5.0`, with `yacc` and
`lex` both present at `/usr/bin`.

| | byte order | short/int/long/ptr | off_t | size_t | double 1.0 |
| --- | --- | --- | --- | --- | --- |
| x86-64 | little | 2 4 8 8 | 8 | 8 | `000000000000f03f` IEEE 754 |
| i386 | little | 2 4 **4** 4 | **8** | **4** | `000000000000f03f` IEEE 754 |
| sparc64 | **BIG** | 2 4 8 8 | 8 | 8 | `3ff0000000000000` IEEE 754 |

The i386 row is the useful one: `off_t` is 8 bytes where `long` is 4. A tree
written in 1992 predates that split, and anywhere it passes a file offset
through a `long`, or an `int`, the top half goes missing. Hosted CI now
covers it per commit.

### `ecvt` is missing on every NetBSD architecture

```
e.c:(.text+0x33): undefined reference to `ecvt'
```

The same on x86-64, i386 and sparc64. This was expected only of Plan 9, and it
means `MISSING_ECVT` -- and so the replacement written in phase 4b -- is
**exercised by hosted CI per commit**, not only on a machine somebody has to
switch on. That is a better outcome than the plan assumed, and it is the
strongest single argument for putting NetBSD in the per-commit set.

### What the jobs actually cost, measured in CI `[seen]`

Both NetBSD jobs green, on run 52381984447. These are the numbers to plan
with; the estimates everywhere above were made before them and two were wrong
in opposite directions.

| | Linux | NetBSD x86-64 | NetBSD sparc64 |
| --- | --- | --- | --- |
| Boot | -- | 16s | 160s |
| Install cmake | -- | 27s | 58s |
| Configure | 3s | 3s | 95s |
| **Build** | -- | **20s** | **1,880s** |
| Checks and smoke tests | -- | 1s | 18s |
| **Total** | **52s** | **1m 17s** | **37m 12s** |

Three things follow.

**x86-64 is nearly free**, and the estimate of about five billed minutes was
three times too pessimistic. The single largest cost in the job is installing
cmake from pkgsrc, not building ISODE. It can go per commit without a second
thought.

**sparc64 costs what the local build predicted**, 31 minutes of build against
35 locally -- the one place where emulation really is slow, because SPARC on
x86 gets no help from the host CPU. On a public repository that is free but
not fast, so the Linux job stays the signal a human waits for.

**The `-j` is 1 on sparc64 and cannot be otherwise**, since QEMU's `sun4u`
emulates a single CPU. Nothing in the job is parallelism-limited; it is
architecture-limited.

What sparc64 asserted, which is the whole reason it is here: 14 libraries, 13
programs, both vectors decoded, and **both round-trips agreeing at 43 lines**
-- the same 43 lines Linux produces, on a big-endian machine.

### sparc64, built -- and what a build actually costs `[seen]`

The boot measurements above said sparc64 could run per commit. Building it
locally says otherwise, and the figure is the point of having done it.

**It builds clean.** Zero errors, the same 14 libraries and 13 programs, and
the same **60 warnings** as NetBSD/x86-64 -- no big-endian defect at all,
once the four portability fixes from 6b were in. `pepytest` decodes both
vectors and both `pp` round-trips agree, 43 lines each, byte for byte what
Linux and x86-64 produce. That is the result worth having: BER is big-endian
on the wire, so ISODE's encoders were written for a machine like this, and
this is the first time in decades anything has confirmed it.

Verified big-endian rather than assumed, on the guest:

| | |
| --- | --- |
| byte order | **BIG-ENDIAN** |
| short / int / long / pointer | 2 / 4 / 8 / 8 |
| `double` 1.0 | `3ff0000000000000`, IEEE 754 |

The contract it resolves to is **identical to NetBSD/x86-64's** sixteen
macros, `BSD44` and `MISSING_ECVT` included. That is as expected: the probes
ask about libc, not about byte order.

**The build took 35 minutes.** Single-core, because QEMU's `sun4u` supports
exactly one CPU, on an i3-8109U. While the repository was private that ruled
out running it per commit -- even halved on a hosted EPYC it was around 18
billed minutes a commit against a 2,000-minute month, and the honest
recommendation was nightly.

**Making the repository public removed the constraint rather than easing it.**
Standard GitHub-hosted runners are free and unlimited for public repositories,
so sparc64 runs on every push and every pull request, forks included. The
minute arithmetic above is kept because it is the reason the decision went the
way it did, not because it still binds. What remains true is the wall-clock:
sparc64 reports in roughly half an hour, so the Linux job -- a minute, and
carrying all four checks -- stays the fast signal, with sparc64 the slow
confirmation behind it.

Wall-clock is also why `paths-ignore` excludes `**.md`, `doc/**` and
`LICENSE`. Free minutes make a wasted sparc64 run cheap but not harmless: with
`cancel-in-progress`, a docs commit followed by a code commit cancels the
first run, and without the filter the half hour would instead have gone on
proving that a Markdown file still compiles. A run is skipped only when every
changed path matches, so a commit touching both a `.md` and a `.c` builds as
usual. The caveat to remember is that these are not required status checks: if
they ever become required on pull requests, a skipped check reports nothing
rather than success, and a docs-only PR would wait indefinitely.

Three things about sparc64 differ from x86-64, none of them guessable from the
x86-64 setup, all of them in [netbsd.md](netbsd.md):

- It needs **the action's own QEMU**, from the `resources` release, not the
  distribution's. Their `sun4u` build fixes the sabre PCI bridge: upstream
  drops the IDE controller's interrupt when another PCI device raises one
  first, and the guest hangs under exactly the disk and network load a build
  produces. Their OpenBIOS image differs from Debian's too.
- The topology is different throughout -- IDE rather than virtio-scsi, the NIC
  only works on `bus=pciB`, `-boot c` because OpenBIOS will not boot the disk
  with `strict=off`, one CPU, and memory capped at 3 GiB because `sun4u`
  cannot address 4 GiB.
- Unlike x86-64 the archive ships **no kernel**; it boots through OpenBIOS off
  the disk's FCode boot block.

A note for whoever does this next, because it cost the better part of an hour:
the firmware prints to the serial console and then the kernel stops using it,
so a healthy boot looks identical to a hang. What distinguishes them is the
**overlay file growing** -- only writes do that. Watch its size, not the
console.

### VAX: boots, but not within the action's patience

NetBSD/vax does not run under QEMU here at all. The action drives **Open SIMH
V4.1-0** simulating a MicroVAX 3900, so KVM is irrelevant to it by
construction -- it is instruction-level simulation of a different
architecture.

It booted, and kept booting. The action polls `ssh` on the forwarded port and
gave up after 136 seconds of `connect to host cross_platform_actions_host port
2847: Connection refused`, then `SIGTERM`-ed the simulator at
`PC: 801B0CDF (MCOML R0,R1)` -- still in the kernel, nowhere near `login:`.

`[open]` So the one target that would answer the **non-IEEE floating point**
question is the one that did not report, and it is the question no other
target can answer: every guest above is IEEE 754. Worth one more throwaway
with a much longer boot window before concluding anything -- a MicroVAX 3900
simulated on a 2-vCPU runner is slow, not broken, and the action's default
wait is simply too short for it.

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
- ~~**Does KVM exist on hosted runners?**~~ Answered: yes, and the runner's
  user cannot open it. It did not decide the cadence, because TCG was fast
  enough. See **What the probe found** above.
- Does a local guest build the tree itself over SSH, or does the runner
  cross-compile and copy in? Building in-guest is the honest test and is what
  these platforms are for.
- Plan 9 has no package manager, so its image is a fixed artefact rather than
  something kept current. That makes its results a stable point of comparison
  and also means a stale image will never tell you it is stale.
