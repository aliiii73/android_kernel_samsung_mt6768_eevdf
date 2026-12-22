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

The workflow fetches the immutable Fleux patch and verifies the Git blob SHA-1 for provenance only; it does not apply the 4.19 patch to the 4.14 working tree. The first strict preflight run (51137543005) proved that it does **not** apply cleanly to the 4.14 baseline: reject files were produced for 11 files, with the largest mismatch in `fair.c` and `core.c`. Its audit artifact is 17581371639. The diagnostic partial-application run (51137932474) failed at compile time because the rejected scheduler entity/runqueue/core declarations left `sched_delayed`, `DEQUEUE_DELAYED`, `h_nr_queued` undefined while partially patched `core.c` expected them, and changed `deactivate_task` from a void to a bool contract. This proved delayed dequeue is a cross-class/core ABI change. The current CI builds the manually adapted repository source directly.

## Existing work preserved on the new branch

The previous build branch exposed several unrelated 4.14/Clang compatibility problems. Their fixes have been copied to the new branch, without copying its experimental EEVDF scheduler implementation:

1. MediaTek UDI input parsing: bounded `sscanf` string widths (`%511s`) to match destination buffers.
2. MediaTek WLAN MAC override parsing: bounded `sscanf` width (`%17s`) for the MAC buffer.
3. MediaTek performance tracker: adapted the long `perf_index_l` trace payload to pass a struct pointer, avoiding 4.14 trace macro argument-count/compiler errors.
4. Mount namespace compatibility: retained the conditional access for the kernel's mount pointer/member layout in `fs/namespace.c`.

These are build/compatibility fixes, not EEVDF features.

## Current Fleux-inspired EEVDF adaptation on the new port branch

The branch eevdf/fleux16-4.14-port now contains actual EEVDF scheduler code, not just documentation or a CI-only patch experiment. The initial implementation files were based on the separately compiled 4.14 EEVDF adaptation from eevdf/lineage-23.2, then extended toward the pinned Fleux 16 design while preserving the 4.14 scheduler-class ABI and MediaTek/EAS Plus hooks.

Current code-level items:
- EEVDF weighted virtual-time/average-load accounting, eligible-task selection by virtual deadline, and bounded virtual-lag restoration.
- 700,000 ns default EEVDF request slice.
- Augmented 4.14 RB tree retains the 4.14/EAS Plus vruntime-order iteration contract and maintains subtree minimum deadline; it now also tracks subtree minimum slice for slice protection. This differs structurally from Fleux 4.19's deadline-keyed tree + subtree minimum vruntime, but implements eligible-earliest-deadline selection without blindly transplanting the newer tree/API.
- Fleux-style vprot/saved-lag union, request-deadline renewal, run-to-parity protection, short-slice wakeup preemption, initial deadline placement, relative deadline restoration on reweight, and runtime eevdf_pick_count.
- Fleux placement, run-to-parity and short-slice policy are compiled as fixed EEVDF behavior rather than new SCHED_FEAT bits. The base kernel already uses a 32-bit sysctl_sched_features mask with 32 entries; adding five more would overflow/truncate feature bits and shift existing vendor scheduler feature indices. The five temporary feature entries were removed, while the 32 original feature slots and their ordering are preserved.
- /proc/sched_debug exposes the pick counter. The counter shows selections only; it is not a correctness/performance proof.

Explicitly deferred / not yet ported:
- Fleux delayed dequeue (sched_delayed, DEQUEUE_DELAYED, ENQUEUE_DELAYED, queued-vs-runnable counts and changed bool-return scheduler-class dequeue_task ABI). The raw patch's partial application broke 4.14 core.c exactly at these missing declarations. Do not half-port this feature.
- Public custom-slice SCHED_ATTR / sched_runtime integration and its userspace round-trip. custom_slice/relative-deadline storage is reserved in the entity layout but no supported userspace custom-slice interface is wired yet.
- Fleux's wholesale replacement of legacy scheduler tunables by a writable sched_base_slice sysctl. Legacy 4.14 tunables remain for vendor/userspace compatibility; the EEVDF request currently uses the 700-us compile-time default.

The current source is at commit `b33493d868221400a3fc3fd6ab49ec1563e808da`; a direct-source Clang 14/LLD 14 CI build is running as Actions run 51141880420. This run's job reached `Build kernel Image and device trees`; the compiler result is not yet available. Earlier successful jobs used intermediate code or the old diagnostic workflow and do not validate this latest source. Do not flash any artifact from a diagnostic partial-patch run. Even a clean compile does not prove bootability; the earlier AnyKernel3 package bootloop cause remains unknown.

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

## Device/kernel capabilities inherited from the CFS baseline

These items are already present in the CFS base history and are inherited by the new port branch. They are not new EEVDF work. Confirm the relevant Kconfig option and runtime path before claiming any item is enabled/active on the user's exact ROM:

- **Touchscreen / AOD / DT2W:** SEC input handling has a DOZE guard; STM touchscreen code registers an SMCDSD notifier for DOZE/BLANK events, adjusts touch enable state across AOD/display transitions, and reports FOD press/release/out as multitouch input. The change is credited to `outlawloop` in commit `5bdeaf956d9257fc4127e2f9813d63cd9abc1993`.
- **Melfas FOD:** MSS100 FOD pressed sysfs support and configuration enablement (commits `51f4c2d1ffb7` and `305e2f780af7`).
- **Proximity:** SEC input physical proximity sensing range limiting (commit `d240caa7aeba`).
- **GPU driver:** MediaTek MT6768 Mali/Valhall R32 DDK port/fixups, including R32p1 import and device-specific glue (commits `cf90c45bd6ae`, `75a50e7a23b6`, `262fed480042`, `7b11bb387132`). This describes source integration; confirm the selected module/config and runtime driver before claiming active use.
- **CPU/CCI:** a CCI overclock/tuning adjustment exists in commit `14fa030e3573`; inspect the active frequency table before quoting any exact limit.
- **Filesystem / memory:** exFAT filesystem support was added and enabled (commits `c1a244f32a2f`, `524153853db3`); userfaultfd support was enabled by config (commit `c9769328e74a`).
- **Boot / config:** XZ ramdisk decompression was enabled (commit `f04d04fd14a6`); commonized config names and M22 support were added (commit `815fe6f015a5`).
- **SELinux:** enforcement paths were made consistent with `selinux_state` (commit `3298c52fbfc9`).
- **Compiler/build:** Clang 12 build fixups and warning/config cleanups exist (commits `d2e0b407fb7c`, `de79c8564c76`, `ddcb018b3686`).
- **Networking:** several upstream/backport changes cover netdev UMEM queue references, XFRM Layer-2 IPsec GSO/async callbacks, and shared packet transmit helpers (commits `59cec0376ee6`, `b27c180b9184`, `d507193f6ee1`, `dd2baf438d29`).

**Explicit non-feature:** a previous MT6768 GPU 1.3 GHz OC/max-index change was reverted in commit `592b141dc191`; do not claim that GPU OC is active from that reverted patch.

- **Additional peripheral source imports:** ET5xx fingerprint support and PN547 NFC/secure-element drivers (25ebfd1a25cb); Goodix GW3X fingerprint and Imagis ISG5320A grip-sensor drivers (fcb3ac5721df); Melfas A225F-derived touch source (f8c0d081d9a9); A22 device-tree/driver imports including NXP NFC P61 (20cb4815d1e2, 96922c493544, a06daf9e8ed8). These are repository-source imports; confirm Kconfig + DTS + runtime probe before claiming they are active on SM-A325F.
- **BPF/BTF / PSI:** BTF-ID resolution/build support and BPF tooling backports (a35c4706f12d, 43b5a71e8726, 115adb2036fd, e72b8360e4a8); per-cgroup PSI tracking backport/config (444e6fbccd48). CONFIG_DEBUG_INFO_BTF was added to a32_lineage_defconfig; do not assume all A32 defconfig variants enable it.
- **Device-family commonization:** A22/M22/M32/F22 common-source/configuration work (815fe6f015a5, 96922c493544, a06daf9e8ed8, 20cb4815d1e2). Not every device-specific driver, DTS node or config is enabled on A32.
**Config caveats:** `CONFIG_MTK_SCHED_EAS_POWER_SUPPORT` and `CONFIG_MTK_AEE_FEATURE` were disabled by a config commit (`ddcb018b3686`). The original `a32_defconfig` had `CONFIG_SCHED_WALT` disabled even though WALT source is present.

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
