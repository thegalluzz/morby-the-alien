# Morby the Alien

A side-scrolling shooter inspired by *Metal Slug*, written in C with [raylib](https://www.raylib.com/).

Morby is a bounty hunter on the trail of Overlord Vark. Survive the crash at Floodgate, escape the Starbase, and follow the bounty through the Boneyard to Inferno.

![Morby facing the Warden, the Jailor, the Scrap King and Overlord Vark](docs/campaign.jpg)

## Build and play

Run these commands from the repository root with GNU Make. The raylib headers and libraries are included.

- **Browser:** With [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) activated, run `make web`, then `python -m http.server 8080 --directory builds/web`. Open [localhost:8080/game.html](http://localhost:8080/game.html).
- **Windows:** With MinGW-w64 GCC installed, run `make windows`, then `.\builds\windows\game.exe`.

## Controls

Move with **A/D**, aim up with **W**, crouch with **S**, and jump with **Space**. Hold **J** to fire or hold the left mouse button to aim and fire. Press **K** to throw a bomb and **P** to pause.

Select **New Game** or press **Enter** to watch the opening and start Floodgate. Press **T** for the tutorial or **V** for settings. Touch controls are available on mobile.

Select the speaker to drag the volume slider or mute the game. **−** and **+** adjust volume in 5% steps.

Press **E** to repair and launch. **Enter** continues or skips a scene. **R** replays the [cutscene](docs/cinematics.jpg) on a mission clear screen or the opening when you return to the menu.

## 3D models

Blender files: [original models](assets/Floodgate.blend), [campaign cast](assets/Campaign.blend), [Starbase](assets/Starbase.blend) and [cinematic sets](assets/Cinema.blend).

![Blender render of Morby, a guard, a drone, and the Warden](docs/models.png)
