# AI handoff — Samsung Galaxy A32 / MT6768 kernel

> Read this file before changing scheduler code or starting a build. It is the durable project state for a future assistant/session whose chat memory may be empty.

## Project identity

- Repository: https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf
- Device: Samsung Galaxy A32 4G, model SM-A325F, device codename `a32`
- SoC: MediaTek MT6768
- ROM target: LineageOS 23.2
- Kernel source baseline: Linux `4.14.357-openela` (Makefile: VERSION=4, PATCHLEVEL=14, SUBLEVEL=357, EXTRAVERSION=-openela)
- Recovery mentioned by the user: OrangeFox 12
- Primary objective: a real EEVDF fair scheduler replacing CFS entity selection, not a sysfs toggle or a cosmetic counter. Preserve Android/MediaTek scheduling integrations.

## Branch map and safety

- `cfs/lineage-23.2`: CFS reference branch. Keep it as the rollback/comparison baseline.
- `eevdf/lineage-23.2`: previous 4.14 EEVDF experiment. It compiled and generated a ZIP, but the user reported a bootloop after flashing. Do not treat it as device-validated and do not use its old AnyKernel3 ZIP again.
- `eevdf/fleux16-4.14-port`: new work branch created from `cfs/lineage-23.2` specifically to re-port EEVDF using the Fleux 16 patch as the implementation reference. The prior partial EEVDF scheduler code is intentionally not inherited.

Keep CFS and experimental EEVDF separate. Never overwrite the CFS branch. A successful CI compile is not proof of bootability or runtime correctness.

## Requested EEVDF reference

User-specified source:
https://github.com/mmm13921/fleur-overclock/tree/main/Fleux%2016%20Patch

Pinned patch file:
https://raw.githubusercontent.com/mmm13921/fleur-overclock/401654b2b4cf5a95d5ba78e103d76a7720319733/Fleux%2016%20Patch/MEYS-Fleux16-EEVDF-Backport.patch

- Source commit: `401654b2b4cf5a95d5ba78e103d76a7720319733`
- Git blob SHA-1 for patch file: `498898e665da3944a43d981f48bc593abfd956c3`
- Patch header describes a Linux 6.18 EEVDF backport for Fleux 16 / Linux 4.19.325.
- Patch changes 13 files, including `fair.c`, `core.c`, `sched.h`, `include/linux/sched.h`, sysctl, PSI and scheduler-class files.
- Important incompatibility: the A32 target is Linux 4.14.357, not the patch's 4.19.325 baseline. Do not apply it blindly or replace whole scheduler files. Adapt the EEVDF algorithm and lifecycle logic to the 4.14 APIs and preserve MTK/vendor hooks.

The workflow fetches this immutable patch and verifies the Git blob SHA-1. The first strict preflight run (51137543005) proved that it does **not** apply cleanly to the 4.14 baseline: reject files were produced for 11 files, with the largest mismatch in `fair.c` and `core.c`. Its audit artifact is 17581371639. A later diagnostic workflow revision applies only matching hunks in the disposable CI workspace and attempts a compile to expose API/compiler errors. Any output from that partial application is diagnostic only, never a complete port and never flashable. Rejected hunks still require deliberate manual adaptation.

## Existing work preserved on the new branch

The previous build branch exposed several unrelated 4.14/Clang compatibility problems. Their fixes have been copied to the new branch, without copying its experimental EEVDF scheduler implementation:

1. MediaTek UDI input parsing: bounded `sscanf` string widths (`%511s`) to match destination buffers.
2. MediaTek WLAN MAC override parsing: bounded `sscanf` width (`%17s`) for the MAC buffer.
3. MediaTek performance tracker: adapted the long `perf_index_l` trace payload to pass a struct pointer, avoiding 4.14 trace macro argument-count/compiler errors.
4. Mount namespace compatibility: retained the conditional access for the kernel's mount pointer/member layout in `fs/namespace.c`.

These are build/compatibility fixes, not EEVDF features.

## Previous EEVDF experiment — reference only

The old `eevdf/lineage-23.2` branch contains a separate 4.14 scheduler experiment:
- `sched_entity` fields for virtual deadline, subtree minimum deadline, virtual lag and request slice.
- `cfs_rq` weighted virtual-runtime accounting and an `eevdf_pick_count` counter.
- Deadline-augmented RB-tree selection of eligible entities in `fair.c`.
- Enqueue/dequeue, current entity, migration, reweighting, BORE, wakeup-preemption and tick/hrtick integration paths.
- `/proc/sched_debug` exposes `eevdf_pick_count`.

This was a separate implementation and is not the Fleux 16 / Linux 6.18 EEVDF port. The counter only proves the EEVDF pick path was entered; it does not prove correctness or better performance.

Useful inspection command on that old branch/build:
```sh
su -c 'grep -E "cpu#|eevdf_pick_count" /proc/sched_debug'
```

## Existing kernel subsystems to preserve

The base source already contains Android/MediaTek-specific scheduler paths. They are not all newly added by this project:
- WALT source/config integration
- HMP integration
- EAS Plus hooks
- BORE code
- MediaTek vendor performance-tracker hooks

Do not silently enable `CONFIG_SCHED_WALT`: the original A32 `a32_defconfig` had it disabled even though WALT source code exists. Preserve the defconfig unless a separate, reasoned change is requested. Audit every new EEVDF path for WALT, HMP, EAS Plus, BORE, group scheduling, migration, accounting, CPU hotplug and vendor-hook interactions.

## Build history and evidence

Toolchain used by the successful compile workflow:
- Clang 14 + LLD 14
- ARM64 build
- `a32_defconfig`
- targets `Image.gz dtbs`

Prior workflow runs on the old branch:
- https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf/actions/runs/51000532722 — compile/package workflow success.
- https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf/actions/runs/51063084203 — compile/package workflow success.
- https://github.com/aliiii73/android_kernel_samsung_mt6768_eevdf/actions/runs/51111139363 — compile/package workflow success, including packaging the DTB into AnyKernel3.

Despite those CI successes, the user reported a bootloop after flashing the generated ZIP. The actual bootloop cause has not been isolated: do not claim it was definitely scheduler code, DTB, MTK header handling, AVB, or AnyKernel3 without logs/boot image evidence.

## Flash-package warning

- The previous AnyKernel3 workflow produced an OrangeFox ZIP but that ZIP was not proven bootable; the user reported a bootloop.
- Do not recommend reflashing it.
- Do not equate ZIP creation or `unzip -t` with a valid MTK boot image.
- Device-tree reference inspection showed a related A32 BoardConfig with boot header v2, 2048-byte pages, and `BOARD_INCLUDE_DTB_IN_BOOTIMG := true`; verify the exact active LineageOS 23.2 device tree and the user's actual boot.img before designing a new installer.
- AnyKernel3's upstream tools used in the previous workflow did not include `mkmtkhdr`. Investigate MTK boot/kernel headers and DTB placement before creating another flashable ZIP.
- New Fleux16-port workflow initially uploads raw `Image.gz`, DTB and config only. Reintroduce a flashable ZIP only after the repack/flash layout is specifically verified.

## Required engineering workflow

1. Read this handoff and inspect branch heads before edits.
2. Keep the clean CFS baseline untouched.
3. Pin the upstream patch by commit/blob identity; never fetch a moving branch head.
4. Validate patch applicability against the exact 4.14.357 source. A raw 4.19 patch is not a valid port.
5. Manually adapt every rejected hunk, maintaining scheduler invariants and MediaTek integrations.
6. Build `a32_defconfig` with Clang 14/LLD 14; inspect the full first compiler failure and fix root causes, not symptoms.
7. Review final diffs for unintended changes outside scheduler/required compatibility files.
8. Keep compile, image packaging, device boot, and runtime validation as separate evidence levels.
9. Never call EEVDF "fully ported" until core entity selection, eligibility/lag, virtual deadline/slice accounting, wakeup/preemption, enqueue/dequeue, migration, fork/exit, task groups and debug observability are audited and boot-tested.
10. Do not claim a performance improvement without controlled CFS-vs-EEVDF measurements.

## User's scheduler requirements

- Replace CFS pick logic with EEVDF; no cosmetic toggle.
- Keep a separate CFS branch for rollback/comparison.
- Preserve WALT/HMP/EAS Plus, vendor hooks, BORE, task groups, load accounting and migration semantics where compatible.
- Add a reliable runtime counter/debug view, but label it as observability rather than proof of scheduler correctness.
- Main UX priority is day-to-day UI responsiveness, not just synthetic throughput or gaming scores.
