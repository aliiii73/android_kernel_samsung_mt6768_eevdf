# AI Handoff — Samsung Galaxy A32 EEVDF Kernel

Last updated: 2026-12-22
Repository: https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf
Active integration branch: `eevdf/lineage-23.2`
Reference branch: `cfs/lineage-23.2`
Device: Samsung Galaxy A32 4G, SM-A325F, codename `a32`, MediaTek MT6768
ROM target: LineageOS 23.2
Kernel baseline in this repository: Linux 4.14.357 (`EXTRAVERSION=-openela`)

## Mission and non-negotiable constraints

Port a complete, internally consistent EEVDF fair scheduler to this exact Linux 4.14.357 MT6768 tree. The user wants EEVDF to replace CFS task selection, not a sysfs toggle or a cosmetic counter. Preserve vendor MTK scheduling, HMP, EAS-related behavior, WALT interfaces, BORE where configured, group scheduling, PELT/load tracking, migration, bandwidth throttling, and scheduler accounting unless an incompatibility is demonstrated and documented.

Do not claim a successful port based only on the existence of `pick_eevdf()`, EEVDF fields, a successful compile, or a counter. Validate accounting and all enqueue/dequeue/wakeup/preemption/migration/group-scheduling paths. Build success is not boot success. A bootloop has already occurred with the current AnyKernel3 package; do not tell the user to flash another test ZIP until the boot-image packaging and kernel changes have been reviewed and the previous boot image can be restored.

Do not replace the target kernel with a 4.19 tree. Do not copy the source patch blindly: its stated target is Linux 4.19.325, while this repository is Linux 4.14.357.

## Current repository state

- Active branch: `eevdf/lineage-23.2`.
- Last known workflow change commit: `f1d03c0a7666da54a6d05bb809db47700d102f85` (added the freshly built MT6768 DTB to the AnyKernel3 package).
- Previous package/build run: [Actions run 51063084203](https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf/actions/runs/51063084203), completed successfully at the CI level. This does **not** mean the resulting ZIP boots; the user reported a bootloop.
- A later run was observed in progress: [Actions run 51111139363](https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf/actions/runs/51111139363). Check its current status before relying on it.
- Build workflow: `.github/workflows/a32-eevdf.yml`. It builds `Image.gz` and DTBs with Clang 14 / LLD 14, then packages an OrangeFox/AnyKernel3 ZIP. Packaging must be treated as unvalidated on-device.
- Device tree facts previously inspected: product/device `lineage_a32` / `a32`, model SM-A325F; MT6768 DTB is `arch/arm64/boot/dts/mediatek/mt6768.dtb`. The current workflow packages that DTB as `dtb`; this has not yet been proven to fix the bootloop.
- Device boot image previously examined was reported as Android boot header v2, page size 2048, XZ ramdisk. Re-verify from the user's exact currently installed boot image before making packaging assumptions.

## Existing scheduler and kernel work in this branch

### EEVDF work already present (experimental; not yet certified correct)

- `struct sched_entity` has EEVDF-related state: `deadline`, `min_deadline`, `vlag`, and `slice`.
- `struct cfs_rq` has weighted virtual-time accumulators `avg_vruntime` and `avg_load`, plus `eevdf_pick_count`.
- `kernel/sched/fair.c` contains weighted average virtual-time accounting, eligibility checks, deadline ordering/augmentation, an EEVDF selection routine (`__pick_eevdf()` / `pick_eevdf()`), request placement/deadline calculation, lag update logic, and EEVDF selection through the fair-class pick path.
- `kernel/sched/debug.c` prints `eevdf_pick_count` in `/proc/sched_debug`.
- Counter test (root shell):
  ```sh
  su -c 'grep -E "cpu#|eevdf_pick_count" /proc/sched_debug'
  su -c 'grep eevdf_pick_count /proc/sched_debug; sleep 5; grep eevdf_pick_count /proc/sched_debug'
  ```
  A rising counter only proves the selection function ran; it does not prove scheduler correctness or performance.

### Vendor/platform behavior that must be preserved and audited

- MTK platform: MT6768 vendor kernel, 4.14.357.
- HMP is enabled in `a32_defconfig` (`CONFIG_SCHED_HMP=y`, `CONFIG_SCHED_HMP_PLUS=y`, `CONFIG_SCHED_HMP_PRIO_FILTER=y`).
- MTK EAS power support is enabled (`CONFIG_MTK_SCHED_EAS_POWER_SUPPORT=y`); fair scheduler includes vendor EAS Plus/HMP/WALT headers and hooks.
- MTK performance tracker is enabled (`CONFIG_MTK_PERF_TRACKER=y`); a previous build failure in `drivers/misc/mediatek/perf/perf_tracker_trace.h` was fixed by changing the trace event to pass a struct pointer and guarding the struct declaration. Preserve that fix.
- `CONFIG_SCHED_WALT` is **disabled** in the current `a32_defconfig`. WALT source/hooks exist in the tree, but do not claim WALT is active in this config or enable it without an explicit compatibility review.
- BORE-related code is present in `fair.c`; verify the actual config symbol and active configuration before claiming BORE is enabled.
- Preserve MTK HMP/EAS, vendor wakeup hints, CPU capacity and frequency/load accounting, task groups, cgroup scheduling, PELT, CFS bandwidth, RT/DL/stop/idle class interfaces, and Android vendor hooks.

### Known build fixes already made

- UDI `sscanf` width corrected from `%512s` to `%511s` for a 512-byte buffer.
- Wi-Fi MAC parsing width corrected from `%18s` to `%17s` for an 18-byte buffer.
- `fs/namespace.c` member access adapted for the target kernel's `mnt` pointer/member layout.
- MTK perf tracker tracepoint adapted to the 4.14 trace macro argument limit by passing a struct pointer.
- Successful compile was previously observed in run 51000532722; later workflow packaging run 51063084203 also completed successfully. Neither establishes that the current ZIP boots.

## EEVDF reference patch requested by the user

Source:
https://github.com/mmm13921/fleur-overclock/tree/main/Fleux%2016%20Patch

Patch file:
`Fleux 16 Patch/MEYS-Fleux16-EEVDF-Backport.patch`

Pinned source blob SHA:
`498898e665da3944a43d981f48bc593abfd956c3`

The patch identifies itself as a Linux 6.18 EEVDF backport to **Linux 4.19.325** (Fleux 16 / MEYS-9.1), with reference base `ed68edda7029e1139325965581e3828fd7e2f612` and reference head `175a7deb17f758187d98eb5695e02d9d0d0f0beb`.

It touches:
- `include/linux/sched.h`
- `include/linux/sched/sysctl.h`
- `kernel/sched/core.c`
- `kernel/sched/deadline.c`
- `kernel/sched/debug.c`
- `kernel/sched/fair.c`
- `kernel/sched/features.h`
- `kernel/sched/idle.c`
- `kernel/sched/psi.c`
- `kernel/sched/rt.c`
- `kernel/sched/sched.h`
- `kernel/sched/stop_task.c`
- `kernel/sysctl.c`

Notable mechanisms in the reference include EEVDF entity state, base-slice sysctl, weighted virtual-time accounting, deadline-augmented RB-tree selection, delayed dequeue and reactivation, special dequeue handling, and scheduler-class dequeue callbacks returning `bool`. It explicitly includes delayed-dequeue integration across core, PSI, uclamp, RT/DL/idle/stop classes and CFS bandwidth paths. These cross-class changes are part of why this is not a fair.c-only cherry-pick.

## Porting plan for this repository

1. Keep the existing branch and working CFS reference branch intact. Perform the new port in an isolated branch based on the latest `eevdf/lineage-23.2` commit.
2. Establish the exact 4.14.357 baseline for every touched file. Compare the 4.19.325 patch hunk-by-hunk; do not force-apply or use a blind 3-way apply.
3. Build a 4.14 compatibility map for each reference file and each API/field/flag. In particular inspect:
   - `struct sched_entity`, `struct cfs_rq`, and RB-tree augmentation APIs;
   - `enqueue_task` / `dequeue_task` callback signatures and all scheduler-class implementations;
   - `activate_task`, `deactivate_task`, `wait_task_inactive`, `try_to_wake_up`, `ttwu_remote`, `__schedule`, priority changes, migration and fork initialization;
   - PSI and uclamp availability/implementation in this 4.14 vendor tree;
   - CFS bandwidth throttling, group scheduling and MTK hooks.
4. Reconcile the reference patch with the EEVDF code already present. Do not duplicate fields or replace vendor-specific implementation with upstream assumptions. Decide whether to replace the current implementation or complete it, and record every deviation.
5. Implement delayed dequeue only after all state/accounting invariants are mapped. A bool dequeue return changes the scheduler-class interface globally; every class and every callsite must be audited.
6. Add compile-time/API checks and a source audit. Build first with the existing defconfig/toolchain. Inspect the final .config and complete build logs.
7. Separately audit boot-image construction and recovery flashing. Do not assume upstream AnyKernel3 handles this MTK image format correctly merely because ZIP validation passes.
8. Only after a successful compile and packaging audit should a test ZIP be offered. Require the user to have a restorable stock/current ROM boot image. A successful build must never be described as a successful boot.

## Current truth / do not forget

The current branch contains an experimental EEVDF implementation and counter, but it has already produced a reported bootloop when packaged/flashed. The user's requested reference patch is for 4.19.325; the target is 4.14.357. A complete, safe 4.14 port has **not** been completed. Do not tell the user it has, and do not claim the reference patch can be applied directly. Continue from this file after context reset.
