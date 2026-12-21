# EEVDF backport for the Samsung MT6768 4.14 kernel

This branch replaces the fair-class CFS entity-selection policy with EEVDF.
The original CFS base is retained on branch `cfs/lineage-23.2`, at the
parent commit of this branch.

## Implementation

- `sched_entity` tracks a virtual deadline, virtual lag, request slice, and
  subtree minimum deadline.
- Each `cfs_rq` tracks weighted virtual time relative to `min_vruntime`.
- The existing vruntime-ordered red-black tree is augmented with the minimum
  virtual deadline, allowing eligible-prefix deadline selection without an
  O(n) scan.
- Enqueue/dequeue, current-entity transitions, migration normalization,
  task-group entity reweighting, BORE priority changes, wakeup preemption,
  tick deadline renewal, and hrtick request timing are integrated.
- WALT/HMP/EAS Plus and BORE source paths are retained. The A32 defconfig's
  existing WALT setting is not silently changed by this scheduler port.

## Build

GitHub Actions builds `a32_defconfig` for ARM64 and produces `Image.gz`
and device-tree binaries. This is a compile check, not a substitute for
boot-testing on an SM-A325F device.

## Rollback / comparison

Use branch `cfs/lineage-23.2` for the untouched CFS baseline. The EEVDF
branch is based on the same upstream `lineage-23.2` commit.
