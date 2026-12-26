# Cosmic Bounty

A four-mission run-and-gun game inspired by *Metal Slug*, written in C with [raylib](https://www.raylib.com/).

[Play Cosmic Bounty in your browser](https://thegalluzz.github.io/morby-the-alien/).

Play as Morby, an alien bounty hunter chasing the 1,000,000-credit reward for Overlord Vark. Get Morby’s ship flying again at [Floodgate](docs/causeway.png), escape the Starbase and track Vark through the Boneyard to Inferno.

![Morby facing the Warden, the Jailor, the Scrap King and Overlord Vark](docs/campaign.jpg)

## Build and run

Run the commands from the repository root with GNU Make. The repository includes raylib and the exported game assets. You only need Blender to edit the models.

### Browser (WebAssembly)

Activate [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), then build and serve the game locally with Python 3:

```sh
make web
python -m http.server 8080 --bind 127.0.0.1 --directory builds/web
```

Open [127.0.0.1:8080/game.html](http://127.0.0.1:8080/game.html).

Every push to `master` runs `make web` with Emscripten 3.1.74 in GitHub Actions
and publishes the game to GitHub Pages. The website embeds
[`game.html`](https://thegalluzz.github.io/morby-the-alien/game.html) and uses
`docs/causeway.png` as the preview. Keep `builds/web/` out of Git.

### Windows (64-bit)

With MinGW-w64 GCC on your `PATH`, run:

```powershell
make windows
.\builds\windows\game.exe
```

Run `make check` on Windows to test the tutorial, hints, all four missions, catwalks, shutter battles, combat moves, pickups and mission retries.

## How to play

Press **Enter** on **New Game** to start Floodgate, or **T** to practice ten moves at your own pace. In lesson 3, hold **S**, **↓** or pull the stick down until a shot passes overhead. Training shots are harmless. Press **M** or tap **Skip** to start the campaign at any time.

Open [Controls](docs/controls.png) with **C** from the main menu, Settings or pause screen. Switch between **Keyboard + Mouse** and **Touch** with **←/→**.

| Action | Keyboard and mouse |
| --- | --- |
| Move | **A/D** or **←/→** |
| Jump | **Space** |
| Aim up | **W** or **↑** |
| Crouch or aim down | **S** or **↓** |
| Fire | Hold **J**, or hold the left mouse button to aim and fire |
| Slide kick on the ground or drop through a catwalk | Hold **S** and tap **Space** |
| Throw a grenade | **E** or right-click a target |
| Roll a grenade or drop it from above | Hold **S** and tap **E** |
| Pause or resume | **P** or **Esc** |

### Phones

Turn the phone sideways to play. **Play fullscreen** on the website requests landscape where the browser allows it. If the rotation prompt stays up, turn off portrait lock and rotate manually. Returning to portrait pauses gameplay; tap **Resume** after rotating back.

- Push the left stick sideways to run, up to aim overhead or diagonally up to aim while running. Tap **Jump** to jump. Pull down to crouch or aim down in midair, and diagonally down to crouch-walk or shoot diagonally downward in midair.
- Hold **Fire** to shoot in the stick direction. Drag **Fire** for finer aim. The mint ring shows the barrel direction. Aim up for guided rockets. Tap **Bomb** to throw a grenade.
- Hold the stick down and tap **Jump** to slide or drop through a catwalk. Hold down and tap **Bomb** to roll or drop a grenade.

**Settings → Touch** changes control size, opacity, automatic fire while moving, extra aim assistance and stick placement. A floating stick starts where you touch the lower left. Defaults are large, 65% opacity, auto-fire off, aim assistance on and a fixed stick. Settings reset on reload.

### Mission tips

Jump onto amber-edged platforms in every mission. Hold **S** or pull the stick down while firing to shoot down. At a shutter, check the objective under the timer.

- **Floodgate:** Crouch under the first bunker’s burst. Save Vulcan ammo for the bridge transport. Ride the lifts over the water and attack [the Dredger](docs/dredger.png) from above.
- **Starbase:** Watch both sides of the [cargo lift](docs/cargo-lift.png). Destroy both coolant relays, then escape to the pod after beating the Jailor.
- **The Boneyard:** Jump off flashing containers before they fall. Shoot the suspended charges over the convoy.
- **Inferno:** Watch the retracting bridges. Climb onto the battlements when the lava rises.

Watch for a **!** behind you when marines rappel into your path. Transports drop marines one at a time. Destroy the transport between drops to stop the remaining reinforcements.

Hold fire near infantry to chain up to three knife strikes. Duck under diving raiders, jump over low bursts and shoot rolling charges to blast nearby enemies.

Shoot **W** crates for weapons or **+** crates for armor and grenades. Walk over the drop to collect it. When ammo runs out, Morby switches back to the Pulse Rifle.

- **Flamethrower:** Crouch and fire to burn along the ground. Each burst costs two units of fuel.
- **Rocket Launcher:** Fire straight for a single blast, or aim up to launch three guided rockets at enemies ahead.

At the Floodgate wreck, press **E** to repair the ship and **E** again to launch. **Enter** skips a [cutscene](docs/cinematics.jpg) or continues after a mission. **R** replays the scene from the results screen or the intro from the main menu.

If you die or run out of time, even during a boss fight, press **Enter** or tap **Retry Mission** to restart the current mission from the beginning. You keep the score you had when you entered the mission.

## Settings

Press **V** at the main menu or while paused. Reloading or closing the game resets progress and settings.

- **Display:** **Auto** (default) keeps gameplay sharp and uses the softer Arcade look for menus and cutscenes. Choose **Arcade**, **CRT TV** or **Sharp** to apply one look to every screen. **F2** cycles through all four modes.
- **Volume:** Starts at **25%**. Select the speaker to adjust or mute the sound, or use **−** and **+** for 5% steps.
- **Music:** Press **B** to cycle soundtracks. **Overdrive** (default), **Pursuit** and **Strike** change Floodgate only. **Original** restores the full original score. **Arcade** and **Heavy** change the menu, Floodgate and Warden themes. **Off** keeps sound effects and ambience.
- **Screen shake:** Press **S** in Settings to toggle it.
- **Gameplay hints:** Press **H** in Settings to cycle through **Auto** (default), **Always** and **Off**. Auto remembers moves you’ve practiced or used in the campaign. Always repeats tips at later encounters. Off keeps mission objectives and hazard warnings visible.

## 3D models

Blender files: [original models](assets/Floodgate.blend), [Floodgate machinery](assets/Sluice.blend), [decks, gun trucks and Sentinel](assets/Levels.blend), [campaign cast](assets/Campaign.blend), [arsenal](assets/Arsenal.blend), [Starbase](assets/Starbase.blend) and [cinematic sets](assets/Cinema.blend).

![Blender render of Morby, a guard, a drone, and the Warden](docs/models.png)
