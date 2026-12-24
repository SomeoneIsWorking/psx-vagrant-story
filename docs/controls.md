# Vagrant Story's controls

What the player does, and why each action sits where it does on keyboard and mouse, controller and touch screen. The keys are
`game/input/controls.cpp`; every one can be changed in the port's menu (Esc, Controls). Sources: the published button list
([psxdatacenter, SLUS-01040](https://psxdatacenter.com/games/U/V/SLUS-01040.html)) and the decomp (`rood-reverse`: BATTLE `146C.c` for the field, the fight,
the camera and the quick menu, `5BF94.c` for speech, `MENU` for the menus, TITLE `22C.c`).

## From moment to moment

Ashley walks through rooms and cellars, seen from behind and above. He explores with the weapon away: opens doors and chests, pushes cubes, climbs
and jumps. With the weapon drawn he fights: one press opens a sphere around him, time stops while a target and a body part are picked, and the blow runs by
itself. As it lands, a press at the right moment chains another blow; as an enemy's lands, the same presses defend.

- **All the time:** walk, turn the camera.
- **Exploring:** open and push; jump, now and then up a ledge.
- **In every fight:** attack, pick a target with the directions, confirm; then the abilities, tapped in time with the blows, never the same one twice in a row.
- **Often:** the menu, to change weapons and use items or magic; time stops there too. The quick menu goes straight to one of its pages.
- **Now and then:** first person to look at a room, the camera's two distances, walking slowly.

| button | weapon away | weapon drawn | menus | held or tapped |
|---|---|---|---|---|
| Circle | draws the weapon | opens the sphere, confirms the target; ability 1 | confirm | tapped |
| Triangle | menu | menu; ability 2 | closes the menu | tapped |
| Square | jump | jump; ability 3 | sorts, changes a view | tapped |
| Cross | opens, pushes, climbs through | puts the weapon away, closes the sphere | back | tapped |
| L1, R1 | camera, an eighth of a turn | the same | page before, page after | tapped or held |
| L2 | quick menu, with a second button | the same | - | held |
| R2 | walks | the same | - | held |
| Select | the camera's two distances | the same | - | tapped |
| Start, or pressing the right stick | first person | the same | - | tapped; Start also skips a scene |

Any button but Start and Select goes on with speech.

## Keyboard and mouse

| action | keys | why there |
|---|---|---|
| Move | W A S D, arrows | |
| Look | mouse | the camera, and first person |
| Draw Weapon, Attack | left button, L | the button that attacks everywhere; it confirms the target and picks in menus as well |
| Open, Push, Put Weapon Away | F, K | beside W and D |
| Jump | Space, J | |
| Battle Ability 1, 2, 3 | 1, 2, 3 | three fingers on three keys, in the order the game's own list shows them; they also put an ability on that key there |
| Menu | Tab, I | |
| Quick Menu | Left Ctrl | held with the little finger while 1, 2, 3, F or W A S D pick |
| Walk | Left Shift | held while moving |
| Confirm | Enter | |
| Cancel, Back | Backspace, right button | the button opposite Attack backs out of the sphere and the menus; with neither open it puts the weapon away |
| Swing Camera, Page Back and Next Page | Q, E | the camera in the field, the pages in menus |
| Zoom | Z, the wheel | there are two distances, so a turn of the wheel either way goes to the other |
| First Person, Skip Scene | V | |
| Quick Save, Quick Load | F5, F9 | the usual two keys, away from the hand that plays |
| Speed Up | the key left of 1 | held, or on and off if the options say so; Tab is taken |

Space is Square in menus too, where it sorts, so Enter confirms there. J, K, L, I and Q, E are where versions before had them. "Swing Camera Left" moves the camera to
Ashley's left, as L1 does, so the view turns right.

## Controller

As the original: B draws and attacks, A opens and cancels, X jumps, Y is the menu, the bumpers swing the camera and turn pages, the left trigger holds the
quick menu, the right one walks, View zooms, Menu or a press of the right stick is first person. The right stick is the camera. A does not confirm, unlike most games
today: the game draws Circle, Triangle and Square beside the abilities the player puts on them, and those pictures would name the wrong buttons. The
player can change it in the menu.

## Touch screen

A stick stands where the left thumb lands. Dragging anywhere else turns the camera. Around the right thumb: Attack, large, Jump above it, Menu and Use on the inner
arc, all four in reach because three of them are the abilities. First person, which also skips a scene, is small, in the top right corner. Options in the
command list is the port's menu.

The quick menu is off, since the command list leads to the same pages; the player adds it under Move Touch Buttons. Not on the screen: turning a page of a list and changing whose status is shown, which only the
bumpers do; walking slowly and the zoom.

While the touch controls show, HP, MP and RISK stay in the corner, the body figure keeps its 4:3 place, clear of the stick, and the small map stands beside
it, clear of the buttons.

Every button can be moved, taken off and resized (Options, Controls).
