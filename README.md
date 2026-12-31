# Vagrant Story Revamped

Play *Vagrant Story* on your PC, from your own PlayStation disc.

![The manor hall at the original 4:3 beside the same frame at 16:9, where columns and windows fill the margins](docs/media/widescreen-comparison.png)
*The manor at the original 4:3 and at 16:9.*

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched, and the gauges and the map
  stand at the sides. Menus and movies stay 4:3.
- **Smoother motion.** The original runs at 15 to 30 fps; frames in between are drawn from the game's own movement.
- **Right-stick or mouse camera** that turns and tilts; the right stick also looks around in first person. Both can be inverted.
- **Walking with the stick.** Ashley goes where the stick points, at any angle, and walks slowly on a light push.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution, and walls and floors do not bend or swim.
- **HD textures.** Reads texture packs made for DuckStation or Beetle PSX HW, from a folder or a `.zip`: choose one under Options, Picture,
  HD textures, or drop it on the window. No pack comes with the port.
- **No waiting for the disc.** The game's own loading waits are cut short.
- **One Options menu in the game's look**, with the picture, sound, controls and the game's own settings in it.
- **Quick save and quick load** with F5 and F9, apart from the game's own saves.
- **Battle abilities on keys of their own,** 1, 2 and 3.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for the game, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.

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

Play with a controller, keyboard and mouse, or a touch screen. Options, on the title screen and in
the pause menu, holds everything: the picture, the camera, what the game shows, the sound and the controls. Esc opens it at any time; F11
switches full screen.

| Action | Keyboard and mouse | Controller |
|---|---|---|
| Move | W A S D or arrow keys | Left stick or D-pad |
| Camera | Mouse | Right stick |
| Draw the weapon, attack, confirm | Left button; Enter confirms too | B |
| Open, push, put the weapon away | F | A |
| Cancel, back | Right button or Backspace | A |
| Jump | Space | X |
| Battle abilities 1, 2, 3 | 1, 2, 3 | B, Y, X |
| Menu | Tab | Y |
| Quick menu, held | Left Ctrl | Left trigger |
| Walk, held | Left Shift | Right trigger |
| Swing the camera, turn pages | Q, E | Bumpers |
| Zoom | Mouse wheel or Z | View |
| First person, skip a scene | V | Menu |
| Quick save, quick load | F5, F9 | None until you set one |
| Speed the game up, held | Key left of 1 | None until you set one |

Every key and button can be changed in the menu, under Controls. A touch screen gets buttons of its own at the first touch, and they can be moved.

## Screenshots

![Ashley Riot seen from behind by torchlight in Duke Bardorba's manor, widescreen](docs/media/manor-ashley.png)
![Ashley and a knight in the manor hall, widescreen](docs/media/manor-hall.png)
![A knight captain ordering his men at a manor window, widescreen](docs/media/manor-knights.png)

## Known problems

In v0.5.1, the current release:

- **Nobody has confirmed a full playthrough of this version yet.** Every room loads and the credits play, but only the early areas
  have been played, so something later in the game may still break.
- HD textures have been tried only with small test packs. Images in `.webp` or `.dds` and archives in `.7z` or `.rar` are not read.
- There is no autosave yet; save at the game's own save points, or with quick save (F5).
- Quick saves have not been tried in a scene.
- The touch controls have been tried only on a PC, not on a real touch screen.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-vagrant-story/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

To 0Lux0 on GitHub, who asked for HD textures.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
