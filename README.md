# Morby the Alien

A four-mission run-and-gun game inspired by *Metal Slug*, written in C with [raylib](https://www.raylib.com/).

Overlord Vark has a 1,000,000-credit bounty on his head. Get Morby’s ship flying again at [Floodgate](docs/causeway.png), escape the Starbase and track Vark through the Boneyard to Inferno.

![Morby facing the Warden, the Jailor, the Scrap King and Overlord Vark](docs/campaign.jpg)

## Build and play

Run these commands from the repository root with GNU Make. The raylib headers and libraries are included.

- **Browser:** With [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) activated, run `make web`, then `python -m http.server 8080 --directory builds/web`. Open [localhost:8080/game.html](http://localhost:8080/game.html).
- **Windows:** With MinGW-w64 GCC installed, run `make windows`, then `.\builds\windows\game.exe`.

## How to play

Press **Enter** on **New Game** to go straight from the opening cutscene into Floodgate. Press **T** for the optional four-step tutorial.

| Action | Keyboard and mouse |
| --- | --- |
| Move | **A/D** or **←/→** |
| Jump | **Space** |
| Aim up | **W** or **↑** |
| Crouch or aim down in midair | **S** or **↓** |
| Fire | Hold **J**, or hold the left mouse button to aim and fire |
| Throw a grenade | **E** or right-click a target |
| Pause or resume | **P** or **Esc** |

On touchscreens, drag **Fire** to aim while shooting and tap **Bomb** to throw a grenade.

Shoot crates marked **W** for weapons or **+** for field kits. Walk over drops to equip a weapon or replenish armor and grenades. When ammo runs out, Morby switches back to the Pulse Rifle.

At the Floodgate wreck, press **E** to repair the ship and **E** again to launch. **Enter** skips a [cutscene](docs/cinematics.jpg) or continues after a mission. **R** replays the scene from the results screen or the intro from the main menu.

After a defeat, **Enter** restarts the mission with the score you had when it began. When **Retry Boss** is available, press **B** to restore the time, score, armor and ammo you had on your first approach.

## Settings

Press **V** at the main menu or while paused. Reloading or closing the game resets progress and settings.

- **Display:** **Auto** (default) keeps gameplay sharp and uses the softer Arcade look for menus and cutscenes. Choose **Arcade**, **CRT TV** or **Sharp** to apply one look to every screen. **F2** cycles through all four modes.
- **Volume:** Starts at **25%**. Select the speaker to adjust or mute the sound, or use **−** and **+** for 5% steps.
- **Music and screen shake:** In Settings, press **B** to toggle music or **S** to toggle screen shake.

## 3D models

Blender files: [original models](assets/Floodgate.blend), [campaign cast](assets/Campaign.blend), [arsenal](assets/Arsenal.blend), [Starbase](assets/Starbase.blend) and [cinematic sets](assets/Cinema.blend).

![Blender render of Morby, a guard, a drone, and the Warden](docs/models.png)
