# iPhone external gameplay and display probe

For normal gameplay see [Dual Display](../../../docs/XREAL.md). Replace the example prefix with your own unique prefix in both probe configurations. Keep the dedicated `.xreal.test` suffix.

The lightweight probe and the isolated game build share the accessory registration, external scene delegate, and relative pointer. Both use the application identifier `org.example.d2r.xreal.test`. Install one at a time. The production game uses its own container.

## Run the lightweight probe

With Xcode 27 and XcodeGen installed, run `xcodegen generate` in this directory. Open DisplayProbe.xcodeproj, select an Apple development team and your iPhone, then build and run. No game data is required. Pair Xcode over Wi-Fi before connecting the glasses if the iPhone has only one USB-C port.

The phone shows “iPhone • Trackpad”. On iOS 27 a connected external display should show a pulsing “D2R • EXTERNAL DISPLAY” and a yellow cursor. Swipe on the phone to move the cursor, then lift your finger. The counter increments on a separate tap. Also try unplugging in the middle of a touch. The next screen session must not receive the old tap. Older iOS versions keep the phone view and the system’s normal display behavior.

## Run the isolated game

Use the standard game build prerequisites and an isolated local environment file. Set the following in that environment. Set the development team according to the normal iOS build instructions.

```sh
export DM_BUNDLE_ID=org.example.d2r.xreal.test
export DM_FREE_ACCOUNT=1
export DM_XREAL_PROBE=1
```

Run `bash dm/ios/run.sh build` and install the resulting D2R Display Test app. The build uses restricted entitlements, the test save directory and test credential slot. Leave the test app disconnected from cloud saves for display checks. Supply the required local game assets in its own container. Use a disposable offline character in `Documents/save.test`. Never import a production connection file. The restricted build setting above is independent of the membership used for signing.

On an iPhone running iOS 27, launch normally to route the single gameplay Metal layer to an attached noninteractive external scene. The phone keeps the movement stick and skill controls in gameplay. In menus swipe the left pad to move the yellow cursor, tap to click, or use Action and Back. In a personal stash hold before swiping to drag, or use Action to pick up and Action again to place. Back while carrying requests a return to the original slot. The game keeps its native aspect ratio, so the unused area on a 16:9 display is black. When the external session ends, the same layer returns to the handset. A missing first presentation also returns it after eight seconds.

Alternatively launch with `-mode display-probe` to exercise the relative pointer without loading game resources.

## Hardware acceptance

1. Launch before attaching the glasses, then repeat with the glasses already connected. Record a photo of both screens, external connection events and the game process lifetime.
2. Test both game startup paths, including the transition from the resource screen. Check that controls, system input and alerts stay on the phone. Background and foreground the phone app while the glasses are connected.
3. Disconnect during a gesture and reconnect repeatedly. Verify the game session, local save and focus survive. In the diagnostic mode, test cursor movement, a single tap and interrupted taps.
4. After independent output is confirmed, validate Metal output handoff with both presentation modes, first-frame confirmation, letterboxing and local fallback. Use `shot filename.png` in a touch script to capture the game window and `phone-filename.png` from the control window. Confirm the two captures are from the same run.
5. Combat uses the phone stick and skill buttons. All other interactive panels use relative touch movement and tapping the cursor target, including inventory, stash, cube, shop, skill tree, talents, attributes and settings. Check long-press actions, explicit cancellation and reconnects before accepting input integration.

## Regression checks

Run `make -C dm/ios/tests test` for the pointer and stash state machines. The isolated game supports these extra commands in the existing `DM_TOUCH_SCRIPT` timeline. All coordinates are normalized and times are seconds. Verify the current screen and character before using a recording.

```text
3 xr status
4 xr slide 0.50 0.895
4.4 xr down 0.83 0.30
4.55 xr up 0.83 0.30
```

Here `slide` computes a relative gesture to a target on the external image. `down`, `move` and `up` use phone coordinates. A scripted long drag starts with `xr down 0.55 0.5`, waits at least 0.38 seconds, then uses `xr drag x y` to release at the external destination. Timing, hit regions and tap rejection use the same implementation as UIKit touches. Check `[xreal]` log entries for the output route, first presentation, cursor and held state. Scripted detach/reattach checks exercise the routing code only. Check actual accessory removal and reconnection separately.
