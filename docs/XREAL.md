# Dual Display for iPhone and Android

[中文](XREAL.zh-CN.md) · [Project overview](../README.md)

Connect an independent display and open **Options → Custom → Dual Display**. With Automatic selected, the game moves to the external screen. Keep the device awake and use its screen for controls. The game keeps its aspect ratio, so you may see black bars.

## What to connect

- **iPhone** — Build with the iOS 27 SDK or newer and run on iOS 27 or later with video output. Earlier iOS versions keep the normal local view.
- **Android** — Use a video-capable port. Android must expose an independent presentation display with product information. A device with a single HDMI screen may only offer the local view.
- The beta was tested with XREAL One on iPhone 17 and Lenovo Y700. Other glasses, docks and monitors may behave differently. No XREAL account or cloud save connection is required.

## Choose the output

| Setting | Effect |
| --- | --- |
| Automatic | Move gameplay to an available external screen. Return to the device on disconnect. |
| This Device Only | Keep the game and controls together. System mirroring may still apply. |
| This Session | Use the external screen until disconnection or app restart, then revert to This Device Only. Requires a connected display. |
| Trackpad Sensitivity | 50–200%, default 100%. Controls relative cursor movement. |
| Control Brightness | 30–100%, default 80%. Changes control opacity. Both screen backlights stay unchanged. |

Select **Apply** to save locally. Resetting the draft to defaults also requires Apply. Cancel or close to discard the draft. These preferences stay on this device when syncing saves.

## Play and manage items

In combat use the stick, skills and belt on the device. Life and Mana update on both screens. Poison turns the Life orb green. In the stash, inventory, shops, Horadric Cube, Skill Tree, Character and settings panels, swipe to move the cursor and tap to click. Hold briefly before dragging an item. You can also use Action to pick it up, move the cursor, then use Action again to place it. Back requests a return to the original slot when carrying a stash item.

If the display disconnects, check the item and cursor position on the device before resuming. If the external screen stays blank, wake the glasses, verify the video port and select Automatic. If needed, select This Device Only. Native permission prompts stay on the device.

## Build and scope

Use the existing build instructions and your own supported game data. Regenerate the runtime overlays with the matching checkout. Keep the same signing identity and application ID for upgrades. Back up saves first. The production configuration enables dual display by default. Developers can use the [isolated iPhone probe](../dm/ios/DisplayProbe/README.md) or [Android test notes](../dm/android/XREAL.zh-CN.md) for separate tests.

The beta covers touch controls, inventory interactions, output switching, single-screen fallback and live Life and Mana readings. Extended thermal and battery tests, physical controller handoff and forced first-frame timeout remain unverified. Paired screenshots do not measure latency.
