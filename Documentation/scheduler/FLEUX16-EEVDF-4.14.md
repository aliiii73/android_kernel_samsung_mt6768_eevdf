# Fleux 16 EEVDF → A32 Linux 4.14 port notes

## Source identity

The selected reference is the patch `MEYS-Fleux16-EEVDF-Backport.patch` in `mmm13921/fleur-overclock`, pinned at source commit `401654b2b4cf5a95d5ba78e103d76a7720319733` (blob `498898e665da3944a43d981f48bc593abfd956c3`). Its own header says Linux 6.18 EEVDF backported to Fleux 16 / Linux 4.19.325.

Target: Samsung Galaxy A32 4G (SM-A325F, `a32`, MT6768), LineageOS 23.2, Linux 4.14.357-openela.

## Porting constraint

This is not a same-version cherry-pick. The reference patch changes 13 scheduler files and assumes a newer scheduler API. In particular, its lifecycle work changes dequeue/deactivate return semantics, adds delayed-dequeue flags/state, changes PSI and uclamp accounting, adds EEVDF fields and scheduler tunables, and substantially rewrites fair scheduling. The 4.14 target has different declarations and call sites.

A simple copy of `fair.c` is prohibited. Keep the 4.14 implementation as the base and port the algorithm in dependency order:
1. `sched_entity` and `cfs_rq` state/initialization.
2. weighted average virtual time and entity lag/eligibility.
3. virtual deadline and slice lifecycle (enqueue, current execution, tick/replenish, dequeue).
4. deadline-ordered eligible selection and RB-tree augmentation compatible with 4.14's rbtree API.
5. wakeup preemption, migration normalization, fork/exit, task-group hierarchy/reweight.
6. interactions with PSI, uclamp (if present), WALT, HMP, EAS Plus, BORE, CPU hotplug and vendor hooks.
7. sysctl/debug interfaces and regression counters.

Do not remove 4.14 CFS tunables until all in-tree and out-of-tree/vendor references are audited. If the newer patch's delayed dequeue cannot be implemented coherently in 4.14, first port the core EEVDF algorithm without delayed dequeue and document that feature as deferred; do not half-implement its lifecycle.

## Current branch state

Branch: `eevdf/fleux16-4.14-port`, created from `cfs/lineage-23.2` to avoid inheriting the old experimental scheduler implementation.

The following non-scheduler compile fixes from the previous work were preserved on this branch:
- bounded UDI and WLAN `sscanf` writes,
- MediaTek performance trace payload passed by struct pointer,
- mount namespace pointer-layout compatibility in `fs/namespace.c`.

The first strict preflight run (51137543005) verified the patch's pinned blob identity and demonstrated that the raw 4.19 patch does not apply cleanly to the 4.14 source. Rejects were generated in 11 files; `fair.c` and `core.c` contain the largest incompatible sections. The audit artifact is 17581371639. The diagnostic partial-application run (51137932474) failed on missing `sched_delayed`, `DEQUEUE_DELAYED`, `h_nr_queued`, and the 4.14 void-vs-4.19 bool dequeue callback contract. The current workflow does not partially apply the raw patch; it verifies the pinned blob and compiles the adapted branch source directly.

## Boot and packaging are separate

The earlier 4.14 EEVDF experiment produced successful CI compile/package runs but the user reported a bootloop after flashing the AnyKernel3 ZIP. The cause is unknown. This new workflow deliberately emits raw kernel/DTB artifacts first. Do not restore automatic flashable ZIP packaging until the exact device boot image format, MTK header handling, DTB placement and OrangeFox install behavior are confirmed.

## Acceptance criteria

A successful `make` is only compile evidence. A valid port additionally requires:
- source audit showing CFS entity selection is no longer the active fair-class policy;
- eligibility/lag and deadline arithmetic are correct for signed wraparound and entity weights;
- all scheduler lifecycle paths are covered;
- no lost WALT/HMP/EAS Plus/BORE/vendor accounting;
- runtime debug counter increases during normal fair workload;
- device boots with a known rollback image available;
- basic UI, multitasking, idle, suspend/resume and task-group tests;
- CFS-vs-EEVDF benchmark evidence before making performance claims.

## Current implementation state (branch eevdf/fleux16-4.14-port)

The branch now contains an adapted 4.14 EEVDF implementation, using the existing 4.14 scheduler-class interfaces rather than applying the Fleux 4.19 patch verbatim. It retains the 4.14 RB-tree vruntime ordering for compatibility with the EAS Plus iterator, augments nodes with minimum virtual deadline and minimum request slice, and performs eligible-earliest-deadline selection. Fleux-style lag placement, relative deadline restoration during reweight, deadline renewal, vprot/run-to-parity protection, short-slice wakeup preemption, initial deadline placement and a 700-us request slice are present in the branch.

To preserve the 4.14 unsigned-int sysctl_sched_features (32-bit) mask and existing vendor feature indices, the five new Fleux SCHED_FEAT knobs are not added; the EEVDF policy behavior is fixed in code instead.

The following reference features remain deliberately deferred:
- Delayed dequeue and all associated scheduler core/class ABI changes (sched_delayed, delayed enqueue/dequeue flags, queued-vs-runnable hierarchy accounting, PSI/uclamp/wakeup integration).
- Public custom-slice scheduling via sched_attr.sched_runtime.
- Replacing all legacy CFS sysctls with Fleux's new base-slice sysctl.

This is a compatibility-first port of the core EEVDF policy, not a byte-for-byte import of Fleux's Linux 4.19 patch and not yet a full feature-parity port of every Fleux addition. The current CI must build the repository source directly and must not run git apply --reject on the patch. Latest source commit is `b33493d868221400a3fc3fd6ab49ec1563e808da`; direct-source CI run 51141880420 has reached the kernel build step. The compile result is not yet confirmed. Full source review and device boot testing are still required. No flashable ZIP is produced.

