# Morby the Alien

A side-scrolling shooter inspired by *Metal Slug*, written in C with [raylib](https://www.raylib.com/).

Morby has crash-landed on a hostile planet. Defeat the Warden, recover three missing ship parts, and repair the ship to escape.

<img src="docs/causeway.png" alt="Morby fighting across the jungle causeway" width="49%"> <img src="docs/warden.png" alt="Morby facing the Warden at the floodgate" width="49%">

## Build and play

Run these commands from the repository root with GNU Make. The raylib headers and libraries are included.

- **Browser:** With [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) activated, run `make web`, then `python -m http.server 8080 --directory builds/web`. Open [localhost:8080/game.html](http://localhost:8080/game.html).
- **Windows:** With MinGW-w64 GCC installed, run `make windows`, then `.\builds\windows\game.exe`.

## Controls

Move with **A/D**, aim up with **W**, crouch with **S**, and jump with **Space**. Hold **J** to fire or hold the left mouse button to aim and fire. Press **K** to throw a bomb and **P** to pause.

Choose **Tutorial** from the main menu to practice. Touch controls are available on mobile.

## 3D models

The characters and foreground props were made in [Blender](assets/Floodgate.blend). Raylib renders them from the side against 2D backgrounds.

![Blender render of Morby, a guard, a drone, and the Warden](docs/models.png)
