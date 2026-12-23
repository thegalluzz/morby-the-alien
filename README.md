# Morby the Alien

A side-scrolling shooter inspired by *Metal Slug*, written in C with [raylib](https://www.raylib.com/).

Morby is a bounty hunter on the trail of Overlord Vark. Survive the crash at Floodgate, escape the Starbase, and follow the bounty through the Boneyard to Inferno.

![Morby facing the Warden, the Jailor, the Scrap King and Overlord Vark](docs/campaign.jpg)

## Build and play

Run these commands from the repository root with GNU Make. The raylib headers and libraries are included.

- **Browser:** With [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) activated, run `make web`, then `python -m http.server 8080 --directory builds/web`. Open [localhost:8080/game.html](http://localhost:8080/game.html).
- **Windows:** With MinGW-w64 GCC installed, run `make windows`, then `.\builds\windows\game.exe`.

## Controls

Select **New Game** or press **Enter** to start. Press **T** for optional practice or **V** for settings.

**Auto** keeps gameplay sharp and uses the softer Arcade look for menus and cutscenes. Press **F2** or use **Settings → Display** to cycle through **Auto** (default), **Arcade**, **CRT TV**, and **Sharp**.

Move with **A/D**, jump with **Space**, aim up with **W** and crouch or shoot down in midair with **S**. Hold **J** to fire or hold the left mouse button to aim and fire. Throw a grenade with **E** or right-click a target. On mobile, drag **Fire** to aim and tap **Bomb** to throw.

Walk over drops to equip weapons or replenish armor and grenades. The Pulse Rifle returns when a weapon runs dry. **P** pauses. After a defeat, **Enter** retries the mission and **B** retries the boss when available.

Select the speaker to drag the volume slider or mute the game. **−** and **+** adjust volume in 5% steps.

At the wreck, press **E** to repair and launch. **Enter** continues or skips a scene. **R** replays the [cutscene](docs/cinematics.jpg) on a mission clear screen or the opening when you return to the menu.

## 3D models

Blender files: [original models](assets/Floodgate.blend), [campaign cast](assets/Campaign.blend), [arsenal](assets/Arsenal.blend), [Starbase](assets/Starbase.blend) and [cinematic sets](assets/Cinema.blend).

![Blender render of Morby, a guard, a drone, and the Warden](docs/models.png)
