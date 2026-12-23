# Vagrant Story Revamped

Play *Vagrant Story* on your PC, from your own PlayStation disc.

![The manor hall at the original 4:3 beside the same frame at 16:9, where columns and windows fill the margins](docs/media/widescreen-comparison.png)
*The manor at the original 4:3 and at 16:9.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched, and the gauges and the map
  stand at the sides. Menus and movies stay 4:3.
- **Smoother motion.** The original runs at 15 to 30 fps; frames in between are drawn from the game's own movement.
- **Right-stick or mouse camera** that turns and tilts; the right stick also looks around in first person. Both can be inverted.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **No waiting for the disc.** The game's own loading waits are cut short.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Vagrant Story | USA | `SLUS_010.40` | `EB695A2E` |

Other regions and revisions are refused. Both `.chd` and
`.bin`/`.cue` images work. The CRC32 is that of the disc's raw data track, the `.bin` file; a `.chd` file has a
different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-vagrant-story/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Screenshots

![Ashley Riot seen from behind by torchlight in Duke Bardorba's manor, widescreen](docs/media/manor-ashley.png)
![Ashley and a knight in the manor hall, widescreen](docs/media/manor-hall.png)
![A knight captain ordering his men at a manor window, widescreen](docs/media/manor-knights.png)

## Known problems

In v0.3.1, the current release:

- **The game has not been played past its early areas in this port**, so it may not be possible to finish it.
- There is no autosave yet; save at the game's own save points.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-vagrant-story/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
