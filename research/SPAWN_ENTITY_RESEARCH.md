# FFXV Entity-Spawning Research

This file records confirmed native behavior separately from working hypotheses. Addresses are RVAs relative to `ffxv_s.exe` unless otherwise stated.

## Goal

Find the highest-level native function that can accept an entity definition (ID or CharacterEntry path), position, and rotation and then perform every engine-required step: resource loading, game-thread scheduling, actor creation and registration, grounding/physics, navigation, team/tactics, perception, battle activation, cleanup, and repeat spawning.

Calling several native functions remains an acceptable fallback, but only after the distinct high-level caller families have been checked in Ghidra.

## Abandoned hostile Garula path — do not reuse

**Status:** Removed from the trainer on 2026-09-21. This path could create a
fully functional hostile Garula, but it remained unreliable, caused severe hitches
when replacement requests overlapped, could select Mutant Garula during rapid
submission, and repeatedly crashed the game shortly after spawning. Single-flight
gating and initialization of the implicated singleton did not make the route safe
enough to retain. Do not call these functions or restore this pipeline in a future
build. Keep the information below only as a negative-result snapshot.

### Abandoned-path signature snapshot

- Remote-event manager pointer: `ffxv_s.exe+4F150D0`
- Remote-event submission: `ffxv_s.exe+24EC1C0`
- Event: `WM_G_CRTR_TEST_BATTLE_MULTI` / `0x01060D42`
- Argument: one `SequencePrimitiveInt`; index `0` selected regular Garula (M)
- Former game-thread hook site: `ffxv_s.exe+EE6C991`
- Hook-site AOB/original bytes:
  `F3 48 0F 2C C0 48 89 43 20 75 03 48 01 03`
- Hook-site opcodes:
  `cvttss2si rax,xmm0`; `mov [rbx+20],rax`; `jne +3`; `add [rbx],rax`
- Hook continuation/fall-through target: `ffxv_s.exe+EE6C99F`
- Repeated crash site: `ffxv_s.exe+651459A`
- Crash opcode: `44 0F B7 48 5C` — `movzx r9d,word ptr [rax+5C]`
- Containing function: `FUN_146514570` / `ffxv_s.exe+6514570`
- Getter returning the faulting pointer: `ffxv_s.exe+6F30440`
- Backing global: `ffxv_s.exe+45FE848`
- Experimental lazy initializer: `ffxv_s.exe+6F30470`
- Initializer constructor: `ffxv_s.exe+6F30820`
- Natural-spawn trace control only: `ffxv_s.exe+277B30`; it was never part of
  the callable route

The AOB above belongs to the TimeOfDay hook site, not to the remote-event
submission function. No verified version-independent AOB was recorded for
`+24EC1C0`; do not infer or invent one from this note.

### Historical result

The first successful hostile `garula_m` test was recovered exactly from Git blob
`f6499128595053c45cbee4a9ab334deaf754baa6`. It did not call the later
`SequenceActionSCActorCreate` functions directly. It submitted remote event
`WM_G_CRTR_TEST_BATTLE_MULTI` (`0x01060D42`) through:

- remote-event manager pointer: `ffxv_s.exe+4F150D0`
- remote-event submission: `ffxv_s.exe+24EC1C0`
- `SequencePrimitiveInt` argument: filtered enemy-list index `0`

Index `0` produced Garula (M), with the game's natural battle/perception behavior.
`ffxv_s.exe+277B30` was used only as a natural-spawn tracing control and is not
part of the callable spawn route. The removed trainer version queued the call for
the continuously running TimeOfDay hook instead of invoking it from the UI/render
thread or the intermittent PlayerCoordinates hook.

Runtime validation on 2026-09-21 confirmed that this restored route produces
fully functional enemies: movement, native proximity hostility, perception,
the HUD threat meter, and combat all work. Other valid integer indices also
select different enemies from the filtered debug-battle list. Rapid repeated
submissions can cause a short hitch while the currently created group is removed
and replaced.

The final removed version treated the Create/replace operation as single-flight
and held the Submitted state closed for a 15-second guard. That reduced button
spamming but did not stop the post-spawn crash, so it was not a sufficient fix.

### Crash at `+651459A`

Windows crash records repeatedly identified an access violation at `+651459A`
inside `FUN_146514570`. Ghidra shows that function calling `+6F30440` and then
unconditionally reading `word ptr [RAX+0x5C]`. `+6F30440` is only a getter for
global `+45FE848`, so a null global produces the exact observed fault. Native
`+6F30470` is the matching lazy initializer: it allocates `0x8840` bytes, calls
the constructor at `+6F30820`, and stores the result in `+45FE848`.

The final removed version checked the getter on the game thread and called
`+6F30470` only when the singleton was absent. The game still crashed after monster
creation in runtime testing. Therefore the null singleton was not the only unsafe
lifecycle condition in this debug-menu route.

### Create versus Add

`WM_G_CRTR_TEST_BATTLE_MULTI` is specifically the debug menu's **Create** route,
not its **Add** route. The extracted `debug_battle.xml` proves the distinction:

- the common dialog labels `selected1` as `Create` and `selected2` as `Add`;
- `selected1` enters node `[88]`, sets bool node `[90]` true, and triggers the
  reusable `use_dynamic_battle_fixid` template's `Remove` input (`triIn4`);
- `selected2` enters node `[178]` and continues directly through node `[52]`,
  bypassing the `Remove` input;
- remote event `WM_G_CRTR_TEST_BATTLE_MULTI` has only one integer argument and
  its successful output (`tray [174].triOut3`) is hard-wired to node `[88]`'s
  `true` input, so it necessarily follows Create/remove-before-spawn behavior.

Consequently, the event cannot be converted into Add with another index or an
unseen mode argument. The correct next target is the loaded graph's Add trigger
path (node `[178]` -> node `[52]`) or a higher wrapper that dispatches that path.
The validated Create event must remain available as a control while that route
is found.

The later recovered blob `326cfa41b09b972e3f84cc8db13c992fe2d26234`
added a call to `+6F30470` to initialize `+45FE848`. That was an experimental
post-success crash fix and is intentionally not included in the restored baseline.

Rinaul's plain `garula_m` debug-battle spawn uses this action lifecycle:

1. `+151AD10` — starts `Black.Sequence.Action.Actor.SceneControl.SequenceActionSCActorCreate`.
2. `+151B420` — waits for resource loading and applies team/tactics setup.
3. `+151BC20` — runs the spawn-stage update.
4. `+151C900` — performs post-spawn association.
5. `+151D3A0` — computes the grounded transform, including ray checking and rotation.
6. `+A1D0290` — drives the native actor task.
7. `+A1D0A70` — performs team association.
8. `+A9AEC60` — actor-create task state machine.
9. `+170DBF0` — regular asynchronous actor request.
10. `+61B54D0` — constructs the complete actor request.
11. `+5BA22E0` — submits the actor request.

`+1004D0` configures the loaded `ActorTeam`, not an individual `ActorCharacter`. This is a major structural difference between the hostile Garula pipeline and visible-but-inert direct actor tests: the SceneControl action creates/configures a team first, then creates and associates its character members.

## SceneControl graph inputs

`SequenceActionSCActorCreate` owns native position/rotation and the post-creation flow. Important offsets observed in its reflected metadata include:

- rotation input pin: `+0x6C0`
- position input pin: `+0x718`
- spawn-point input pin: `+0x770`
- spawn-sets input pin: `+0x7C8`
- spawn-point type: `+0x980`
- team name/type and IDs: `+0x998` through `+0x9C4`
- team AI path: `+0x9C8`
- auto-team merge: `+0x9DC`
- spawn weighting: `+0xA00` through `+0xA08`
- rotation mode and yaw range: `+0xA68` through `+0xA70`

The action consumes a `SequenceActionSCPersonalSetting` object as its SpawnSet. This object has:

- native factory: `+C1E9B60`
- constructor: `+A1DD8F0`
- serializer to the compact native spawn config: `+A1DE440`
- CharacterEntry resolver: `+A1DE6C0`
- fallback CharacterEntry string: `+0x150`
- `spawnSet_` output pin: `+0xF0`
- reflected `inCharEntryPath_` input pin: `+0x40`

In the live Garula graph, `inCharEntryPath_` is connected to a graph string variable containing:

`character/me/me00/entry/me00_000_garula.ebex`

## Upstream boundary of the Garula action

The caller chain above `+151AD10` becomes generic framework code:

- `+A1BB40` — generic graph-output dispatcher.
- `+A1DA80` — generic sequence scheduler/action dispatcher.
- `+7BE18F0` — higher generic sequence scheduling.

These functions do not accept a CharacterEntry, position, or rotation and do not themselves implement spawning. Therefore this is a dead end only for walking upward from the loaded `SCActorCreate` action. It is not the end of the broader standalone-wrapper search.

Calling `+151AD10` directly bypasses the Ebony graph scheduler and was the crash-prone form of the original test. The restored test resolves the connected output pin and calls its owner's virtual `+0x108` (`+A1BB40`). The dispatcher enters `+151AD10` normally and keeps later `+151B420`/`+151BC20`/`+151C900` state transitions scheduler-owned. This route still depends on a loaded debug-battle graph and is therefore a pipeline-validation path rather than the final standalone wrapper.

The live-action scanner must identify `SequenceActionSCActorCreate` structurally (vtable `+3495128`, connected typed PersonalSetting, and connected path variable). A nearby `debug_battle` literal and the action's `+17A` flag are not constructor invariants and must not be required; those filters caused valid and unloaded states to be reported indistinguishably as "not found."

Native constructor `+A1CDB00` initializes the complete `0xB50`-byte `SequenceActionSCActorCreate`, including graph pins, `NOTEAM`/`NOTYPE`, invalid request IDs, and internal vectors. If no live action exists, this is the correct foundation for an owned action object; zero-filled storage is unsafe.

## Other actor-request caller families

The shared backend has several unrelated callers that must be investigated independently.

### `+A9ABC90` family

Confirmed behavior:

- accepts a resolved actor/resource source plus explicit position and rotation;
- derives actor/request parameters from the source object;
- calls `+61B54D0` to construct the request;
- calls `+5BA22E0` to submit it.

Its caller `+A9AB780` obtains a transform from an actor and forwards it. The next caller, `+A9AAF00`, resolves graph inputs and emits success/failure graph events. This branch is another graph-owned actor-create action, not yet an ID/path standalone wrapper.

### `+6042BB0` family

Confirmed to derive actor type, construct a complete `0x150`-byte request through `+61B54D0`, set request flags/parameters, and submit through `+5BA22E0`. Its higher callers and post-completion behavior still need classification.

### `+6F447C0` family

Confirmed to resolve an actor resource, use stored position/rotation fields, construct a request through `+61B54D0`, apply additional request fields, and submit through `+5BA22E0`. Its higher callers and post-completion behavior still need classification.

## Rejected or incomplete routes

- `+5C55160` is a compact helper taking owner, CharacterEntry path, position, and rotation. Earlier tests produced visible but inert actors. A live `garula_m` capture showed that its request bytes `+0x6D`, `+0x6E`, and `+0x10` are all zero, matching this helper; request flags are therefore not the missing distinction. The first reconstructed post-create test incorrectly passed the raw `+5BA3B20` result directly to a runtime-type helper. The native flow first builds an actor reference with `+5DC4060` and resolves the canonical registered actor through the reference/`+5DC4140`.
- The runtime metadata proves `+7582E20` tests for `Black.Actor.ActorTeam` (type ID `0x80000CF2`), not a monster actor interface. Calling it on a spawned Goblin was therefore a category error and guaranteed to reject an ordinary character actor. `+62650E0` tests for `Black.Actor.ActorCharacter` (type ID `0x80000AC1`) and is the correct cast before the character battle setup at `+1004D0`. The current build uses `+62650E0`.
- Rinaul's captured Garula action serializes `teamName_ = NOTEAM`, `teamType_ = NOTYPE`, `teamNameId_ = NO_TEAM`, `teamTypeId_ = NO_TYPE`, `teamParamID_ = INVALID_ID`, and `tacticsID_ = TACTICS_NONE`. These are default sentinels in the working action, not proof that the spawned actor should be neutral. The executable separately registers `Black.Actor.ActorTeamMonster`, `Black.Actor.ActorTeamNifl`, and `Black.Actor.ActorTeamPlayer`; concrete team selection/association is resolved later by the actor/team pipeline.
- Direct CharacterEntry/native actor-manager creation can produce a visible actor but skips the SceneControl post-load team/tactics/perception path.
- `SequenceActionSCActorEmit` is a sibling action, not an upstream wrapper of the proven hostile Garula action.
- Generic dispatchers and schedulers are mandatory framework plumbing for graph actions but are not spawn wrappers themselves.

## Search strategy from here

For every caller family that reaches `+61B54D0` / `+5BA22E0`:

1. Walk callers upward in Ghidra.
2. Identify where the CharacterEntry ID/path and transform first coexist.
3. Determine whether the owner also handles asynchronous updates and completion.
4. Verify post-creation registration, grounding, navigation, team/tactics, perception, and battle activation.
5. Reject fixed-purpose creators and generic schedulers.
6. Dynamically test only candidates that genuinely move one meaningful abstraction level upward.

## Open questions

- Is there a non-graph world/encounter wrapper that accepts CharacterEntry plus transform and internally owns the full lifecycle?
- Which completion callback attaches battle/AI components for the `+6042BB0` and `+6F447C0` families?
- Can a fresh `SCActorCreate` plus `SCPersonalSetting` pair be registered with the engine without reconstructing a serialized graph?
- Is grounding universally part of the high-level wrapper, or only a policy implemented by individual spawning systems?
