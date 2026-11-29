# Leveling Guide (in development)

[中文](LEVELING_GUIDE.zh-CN.md)

This branch is implementing the Leveling Guide. Native acceptance on all three platforms is not complete. Successful builds and legal point-allocation simulations do not establish build strength, gameplay validation, or device installation. Previous cloud-save acceptance does not cover the new goal endpoints.

## Using the guide

Enter a game, then open **Options → Custom → Leveling Guide**. Plans belong to the current character. Local use does not require a cloud connection.

- **Leveling Routes:** browse all eight classes and adopt a compatible template for the current class. Confirmation defaults to Cancel. Adoption never spends points or performs a respec. Existing equipment goals are kept; an empty list receives the build goals.
- **Equipment Goals:** add, reorder, complete, reopen, or remove goals. Removal requires confirmation. Stable item IDs remain unchanged when displayed names or language change.
- **Material Requirements:** reserve known runes in goal-priority order without counting one rune twice. Completed goals release reservations. Unloaded storage is unknown; observed quantities are lower bounds. Cube recipes use unreserved runes and include the required gem.
- **Where to Find:** sources are derived from the current game tables and grouped by current difficulty and act. Reachable does not mean a waypoint has been unlocked. No unverified exact drop probabilities or efficiency rankings are supplied. Runeword sources refer to base items; Countess entries refer to her special rune drop.
- **Drop Reminders:** nonmodal alerts for missing tracked runes and possible equipment matches. A candidate is not a verified identified item. Nothing is automatically picked up or marked complete. Reminders can be disabled.
- **Skill Templates:** the original skill tree adds an arrow showing the stage target on each relevant skill. The selected-skill summary separates invested hard points, target, and item/buff bonuses. The next point respects class, level, hard-point prerequisites, unspent points, and the game's runtime restrictions. Item bonuses never count as invested points. A paged level-by-level list shows the legal 1–80 sequence and when to save points; it uses level-up points only, leaving earned quest points to the current next-point suggestion.
- **Attribute Templates:** the original Character screen shows class base values, invested points, item/buff bonuses, equipment requirements, and achievable targets for the current unspent budget. Strength and Dexterity cover the build's equipment requirements, with remaining points prioritized to Vitality. The template does not automatically pursue maximum block or respec.

Stages are Early Game (18), Late Normal (35), Nightmare (65), and Early Hell (80). These are planning milestones, not promises of campaign completion. Skill targets use level-earned points plus extra points already earned by the character; future quest rewards are not assumed. The next actual allocation always uses the current character. Target simulation does not go below the current character level.

Equipment images come from your local game content. In Equipment Goals, each thumbnail sits inside its button, to the left of the name. Open a goal to see a larger image beside the item and base names. The preview scrolls with the item description. Unique items use the game's inventory coloring; a Runeword preview shows an example base, since the finished appearance depends on your base item.

## Platforms and controls

iOS and Android retain mobile layouts with either touch or a controller. Connecting a controller does not turn a phone into a desktop. Mac uses the desktop layout; external displays reuse that layout without changing the mobile platform's save adapter.

Use taps/swipes, mouse clicks/hover/wheel, arrow keys/Tab/Enter/Esc, or the game's controller confirm/back mapping. Back returns one page at a time. Closing the guide returns to Custom settings. Navigation to the original Skill Tree or Character screen preserves the original Apply/Discard decision.

On the original **Skill Tree** and **Character** screens:

| Action | Touch / mouse | Keyboard | Controller |
|---|---|---|---|
| Show or hide this template | Template button | T | X |
| Select the recommended next point | Locate Next Point button | L | Press the left stick (L3) |
| Allocate points after locating | Use the original skill or attribute control | Hold J (the default Confirm binding) | Hold the game's Confirm button (A by default) |

Locate only changes the selected control; it never spends points. Release the Locate button, then hold Confirm until the game's allocation completes. A short Confirm press does not allocate points. The original right-stick action remains available for assigning all remaining attribute points; it is not the Locate shortcut. When no legal next allocation is available, Locate cannot execute. Template visibility is stored per character on this device and is not shared through goal sync.

Android also checks active physical presentation displays so a mirrored HDMI sink can use the desktop presentation even when the activity remains on the primary display. Drivers that omit display-product information may require the activity to run on the secondary display. External-display acceptance remains device-specific.

## Configuring goal sync

Follow the [R2 service guide](../services/save-sync/README.md) to deploy your own private service and connect devices. Goal sync reuses device credentials and secure storage; no Cloudflare management key belongs in an app.

The Worker must include `services/save-sync/src/goals.ts` and its router. Back up your own Worker configuration and bucket before upgrading, and use a separate Worker, bucket, tokens, and saves for tests. This repository supplies no maintainer endpoint, private token, personal save, or game image.

```sh
cd services/save-sync
npm ci
npm run check
npm test
# Run only after reviewing your own configuration; nothing is deployed by this guide.
npm run deploy -- --config wrangler.local.jsonc
```

Device registration and revocation are unchanged. “The service does not support goal sync yet” means the Worker needs an upgrade; local editing and durable queued work remain available. Do not delete the cloud-save head to fix goal sync.

Goal metadata lives at `v1/goals/<profile>/index.json`, separate from `v1/index.json` and immutable save ZIPs. Profile identity combines the NFC/lowercase-normalized character name, class, save mode, and Hardcore flag. Different progress under the same identity requires explicit conflict handling.

The client atomically persists an operation ID before uploading. Retries do not publish a second revision. Concurrent edits preserve both plans; choosing a plan rechecks the local generation and remote head. A synced template does not mean actual skill allocation has synced: actual points, inventory, and stashes still use complete save snapshots.

Goal history retains at least 50 revisions and revisions from the last 30 days. Unresolved conflicts do not expire. Conflict and incoming goal updates use a five-second nonmodal notice; the page retains unresolved status. The development UI provides conflict selection; goal-history API support exists, but a separate goal-history browser is not an accepted feature. Revoking a device token blocks both save and goal APIs.

## Generating and testing

After preparing the required 1.0.34.0 / 3.3.94012 game files:

```sh
python3 dm/tools/gen_growth_data.py --romfs /path/to/Update/RomFS
python3 dm/ios/tools/dm_i18n.py --header > dm/host/dm_i18n_tab.h
python3 dm/ios/tools/dm_i18n.py --check
bash dm/growth/tests/run.sh
bash dm/sync/tests/build.sh
DM_SYNC_DRIVER=/path/to/sync-driver npm --prefix services/save-sync test
npm --prefix services/save-sync run check
```

`dm/growth/data/` contains authored route policies and item IDs. `dm/growth/generated/` contains local game-derived data and is excluded from Git. Layout generation uses the same catalog. Continue with the existing Mac/iOS/Android build procedures.

Before release, verify native pages, actual inventory/point reads, original manual allocation controls, input devices, and goal-sync conflicts using isolated saves. List untested devices, external-display combinations, and expansion modes explicitly; do not infer hardware acceptance from automated tests.

### Isolated live API checks

Use a connection file explicitly marked `"test": true` for your own isolated Worker. Keep that file outside Git. The following test creates a random goal profile and checks real R2 conditional writes, retries, conflicting edits, stale confirmations, resolution and history. It does not upload or commit character saves. It leaves its synthetic goal profile for inspection.

```sh
DM_TEST_WORKER_ORIGIN=https://YOUR-TEST-WORKER.YOUR-SUBDOMAIN.workers.dev \
  npx tsx tools/remote-goals-test.ts /private/path/test-device.json
```

The public Android shell and Apple shell embed catalog capacities and a digest, then load generated guide records from `derived.tsv`. Missing, changed or truncated records disable the guide. Run `python3 dm/growth/tests/test_shell.py` for the loader and binary-content checks; use the existing shell-build scripts for a full package audit. The import pack remains private game content and must not be committed or published.
