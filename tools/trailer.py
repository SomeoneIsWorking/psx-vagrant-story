#!/usr/bin/env python3
"""Films the takes of the trailer (plan 0073) with psxport's `tools/port/film.py`.

    python3 tools/trailer.py                    every take, to scratch/film/takes/<name>.mov
    python3 tools/trailer.py wide fight ...     only these takes
    python3 tools/trailer.py --list

It needs a build in build/agent, the disc (PSXPORT_VAGRANT_DISC), ffmpeg and a display; the workspace's `ally.py run` gives
all of them. A *moment* is a place reached by a warp to a save point and kept as a state in scratch/film/states, also for the
next run of this script (`--fresh` makes them again); a *take* loads its moment, so two takes of one moment differ only in
their settings and line up picture by picture. Takes with the same `pair` are filmed again until the game's
play was the same to the end of each.

The music's channels are silent and the effects are kept. Ashley has learned three chain and three defense abilities, and
in the fight has more HP and strength than a new game gives.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film as filming  # noqa: E402

SETTINGS = {"aspect": "1", "fps60": "1", "ires": "0"}
# BATTLE's field mode (1 is free roam), its transition step, its actors, and in an actor the tile and the statistics.
FIELD_MODE, TRANSITION, ACTORS, TILE, STATISTICS = 0x800F196C, 0x800F1A48, 0x800F1928, 0x2C, 0x3C
SKELETON = 4  # its actor in the blue hall
CHAINED, CHANCE = 0x800F19CC, 0x800EC26C  # BATTLE's attack, whose first word counts its chains, and randState
CHANCE_STEP = 0x19660D  # vs_battle_getRandBits
MUTED_MUSIC = 0x800378E4  # g_Sound_MutedMusicChannelMask
ACTIONS, ACTION_SIZE, LEARNED = 0x8004B9DC, 0x34, 0x8000  # vs_main_actions; the word at 0xC holds `unlocked`
# In the settings, on Circle, Triangle and Square: Heavy Shot, Mind Assault, Numbing Claw; Impact Guard, Shadow Guard, Phantom Shield.
MAPPED = {0x8006002C: (0x16, 0x18, 0x22), 0x80060030: (0x2E, 0x33, 0x35)}
BUTTONS = ("up", "down", "left", "right", "x", "o", "sq", "t", "r1", "r2", "l1", "l2")
TITLE_BASE, TITLE_TAPS = 1000, (160,)  # the frame of the first Start, and the frames after each one
SETTLE = 4  # game frames between loading a moment and the first picture

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    place: int  # the save point
    wait: int = 220  # pictures from the arrival to the moment
    prepare: tuple[Event, ...] = ()  # commands, each with the pictures to wait after it
    scene: bool = False  # a scene of the game begins there, so Ashley is not in free roam
    health: int = 0  # Ashley's HP
    strength: int = 0  # Ashley's STR and AGI: a new game's are far below these enemies
    beside: bool = False  # weapon drawn, and the wait is until the skeleton stands beside Ashley


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int  # of the finished take, at 60 a second
    events: tuple[Event, ...] = ()
    start: Mapping[str, str] = field(default_factory=dict)  # settings read when the game starts: a run for each set
    live: Mapping[str, str] = field(default_factory=dict)  # settings changed in the run
    pair: str = ""
    rate: int = 60  # pictures the game shows in a second of its time
    chains: int = 0  # the battle abilities that must have worked
    wound: int = 0  # the HP the skeleton must have lost: a blow that misses costs it fewer
    alone: bool = False  # leaves a menu, a changed key or the touch buttons behind: a run of its own


def hold(button: str, begin: int, end: int) -> tuple[Event, ...]:
    return ((begin, f"press {button}"), (end, f"release {button}"))


def stick(begin: int, end: int, across: int = 0, down: int = 0) -> tuple[Event, ...]:
    """The right stick, in hundredths of its way."""
    held = [(name, share) for name, share in (("rightx", across), ("righty", down)) if share]
    return (*((begin, f"gamepad axis {name} {share * 327}") for name, share in held), *((end, f"gamepad axis {name} 0") for name, _ in held))


def paced(events: tuple[Event, ...], share: float) -> tuple[Event, ...]:
    return tuple((round(at * share), line) for at, line in events)


def keys(first: int, names: str, every: int = 14) -> tuple[Event, ...]:
    """Taps of the keyboard, one after the other."""
    return tuple((first + index * every, f"key {name} tap") for index, name in enumerate(names.split()))


NARROW, AS_IT_WAS, NATIVE = {"aspect": "0"}, {"fps60": "0"}, {"ires": "1"}

CHAIN = ((3, "tap o 4"), (90, "tap o 4"), (144, "tap o 4"), (232, "tap t 4"), (308, "tap sq 4"))
LOOP = (*hold("up", 2, 44), *hold("right", 44, 76), *hold("down", 76, 150), *hold("left", 150, 176), *hold("up", 176, 230))
TURNING = (*LOOP, *stick(30, 220, across=45))
LOSS = ((4, "key f5 tap"), (234, "key f9 tap"), (325, "tap o 4"))


def menu(downs: int) -> tuple[Event, ...]:
    """The game's menu, its Options, there the Picture page, then Controls and a key for the action `downs` rows down."""
    look = keys(10, "tab", 1) + keys(90, "down down down down return", 22) + keys(260, "return", 1) + keys(300, "down " * 4, 18)
    look += keys(390, "backspace down down down return", 22)
    return look + keys(540, "down " * downs, 12) + keys(556 + downs * 12, "return", 1) + keys(606 + downs * 12, "g", 1)


def thumb(first: int, last: int) -> tuple[Event, ...]:
    """The touch stick held up."""
    return ((first, "touch 0 down 310 730"), *((first + 4 * step, f"touch 0 move 310 {730 - 40 * step}") for step in range(1, 5)),
            (last, "touch 0 up 310 570"))


def drag(first: int, pictures: int) -> tuple[Event, ...]:
    """A finger drawn over the picture, which turns the camera."""
    moves = ((first + step, f"touch 1 move {1000 + 6 * step} 300") for step in range(2, pictures, 2))
    return ((first, "touch 1 down 1000 300"), *moves, (first + pictures, f"touch 1 up {1000 + 6 * pictures} 300"))


SWORD, LEAP = "1662 748", "1718 464"  # the touch buttons

MOMENTS = {
    "town": Moment(7, 985, scene=True),  # the camera flies over the roofs
    "tower": Moment(7, 455, scene=True),  # Ashley under the clock tower
    "knights": Moment(7, 1450, scene=True),  # near figures
    "hall": Moment(33),
    "canal": Moment(31, 20, ((240, "press up"), (150, "release up"))),
    "torches": Moment(30),
    "fight": Moment(19, 0, health=500, strength=0x90, beside=True),
    "loss": Moment(19, 0, health=40),
}
TAKES = {
    "wide": Take("town", 420, pair="town"),
    "wide-4x3": Take("town", 420, start=NARROW, pair="town"),
    "hall": Take("hall", 260, LOOP, pair="hall"),
    "hall-4x3": Take("hall", 260, LOOP, NARROW, pair="hall"),
    "fight": Take("fight", 500, CHAIN, pair="fight", chains=3, wound=80),
    "fight-4x3": Take("fight", 500, CHAIN, NARROW, pair="fight", chains=3, wound=80),
    "fps-60": Take("hall", 240, TURNING, pair="turning"),
    "fps-30": Take("hall", 240, TURNING, AS_IT_WAS, pair="turning", rate=30),
    "sharp": Take("knights", 205),
    "sharp-native": Take("knights", 205, live=NATIVE),
    "camera": Take("canal", 420, (*stick(20, 230, across=80), *stick(230, 300, down=60), *stick(300, 400, across=-80))),
    "quick": Take("loss", 490, LOSS, chains=1),
    "speed-3x": Take("hall", 240, ((2, "key 53 down"), *paced(LOOP, 1 / 3), *((at + 78, line) for at, line in paced(LOOP, 1 / 3)), *((at + 156, line) for at, line in paced(LOOP, 1 / 3)), (236, "key 53 up")), rate=90),
    "end": Take("torches", 420),
    "tower": Take("tower", 225),
    "touch": Take("hall", 420, (*thumb(8, 60), *drag(76, 90), (186, f"touch 1 tap {LEAP} 8"), *thumb(250, 300), (330, f"touch 1 tap {SWORD} 8")), alone=True),
    "menu": Take("hall", 800, menu(8), alone=True),
    "title": Take("title", 420, keys(30, "down down return", 50)),
}


def run_of(name: str) -> tuple[tuple[tuple[str, str], ...], str]:
    """What two takes must share to be filmed in one run."""
    take = TAKES[name]
    return tuple(take.start.items()), name if take.alone or take.moment == "title" else ""


class Stage(filming.Film):
    """One run of the game."""

    ends: dict[str, tuple[int, int]] = {}  # by pair

    def __init__(self, start: Mapping[str, str], out: Path, size: tuple[int, int], port: int, title: bool) -> None:
        self.takes, self.scale = out, size[0] / 1920
        self.states = out.parent / "states"
        self.states.mkdir(parents=True, exist_ok=True)
        super().__init__(ROOT / "build/agent/bin/vagrant_port", out.parent / "runs" / str(port), disc=os.environ["PSXPORT_VAGRANT_DISC"],
                         settings=SETTINGS | dict(start), size=size, port=port)
        try:
            self.prepare(title)
        except BaseException:
            self.__exit__()
            raise

    def prepare(self, title: bool) -> None:
        self.release()  # makes the virtual gamepad, which the game would else find only during the first take
        if title:
            self.open_title()
            return
        self.command("start 0")
        self.roam()
        self.wait(60)
        self.send(f"w32 {MUTED_MUSIC:08X} FFFFFFFF")
        for settings, actions in MAPPED.items():
            self.send(f"w32 {settings:08X} {sum(action << 8 * index for index, action in enumerate(actions)):08X}")
            for action in actions:
                word = ACTIONS + action * ACTION_SIZE + 0xC
                self.send(f"w32 {word:08X} {self.client.word(word) | LEARNED:08X}")
        self.base = self.out / "base.state"
        self.command(f"state save {self.base}")

    def open_title(self) -> None:
        """Past the logos and the film to the title menu, at fixed frames of the game."""
        self.send("pause")
        if (late := self.client.frame()) > TITLE_BASE:
            raise RuntimeError(f"the game is at frame {late} already")
        self.step(TITLE_BASE - late)
        for frames in TITLE_TAPS:
            self.send("tap start 4")
            self.step(frames)

    def command(self, line: str) -> str:
        reply = self.send(line)
        if not any(word in reply for word in ("ok", "saved", "loaded")):
            raise RuntimeError(f"{line}: {reply}")
        return reply

    def step(self, frames: int) -> None:
        """So many game frames of a paused game."""
        end = self.client.frame() + frames
        if frames > 0:
            self.send(f"step {frames}")
        while self.client.frame() < end:
            time.sleep(0.005)

    def roam(self) -> None:
        for _ in range(300):
            self.wait(20)
            if self.client.word(FIELD_MODE) == 1 and self.client.word(TRANSITION) == 0:
                return
        raise RuntimeError("Ashley never came to free roam")

    def release(self) -> None:
        for button in BUTTONS:
            self.send(f"release {button}")
        for axis in ("rightx", "righty"):
            self.send(f"gamepad axis {axis} 0")

    def equip(self, moment: Moment) -> None:
        statistics = self.client.word(self.client.word(ACTORS) + STATISTICS)
        if moment.health:
            self.send(f"w16 {statistics + 0x18:08X} {moment.health:04X}")
            self.send(f"w16 {statistics + 0x1A:08X} {max(moment.health, 250):04X}")
        if moment.strength:
            for offset in (0x22, 0x24, 0x2A, 0x2C):
                self.send(f"w16 {statistics + offset:08X} {moment.strength:04X}")

    def meet(self) -> None:
        """Draws the weapon and waits until the skeleton stands beside Ashley and the first enemy has had its blow."""
        self.send("tap o 4")
        self.wait(180)
        for _ in range(200):
            ours, theirs = (self.client.word(self.client.word(ACTORS + 4 * actor) + TILE) for actor in (0, SKELETON))
            hurt = self.client.word(self.client.word(self.client.word(ACTORS) + STATISTICS) + 0x18) & 0xFFFF
            apart = sum(abs((ours >> shift & 0xFF) - (theirs >> shift & 0xFF)) for shift in (0, 8, 16, 24))
            if apart <= 1 and hurt < 500 and self.client.word(FIELD_MODE) == 1:
                return
            self.wait(4)
        raise RuntimeError("the skeleton never came")

    def moment(self, name: str) -> Path:
        path = self.states / f"{name}.state"
        if not path.exists():
            moment = MOMENTS[name]
            self.send("pause")
            self.command(f"state load {self.base}")
            self.send("play")
            self.command(f"warp save point {moment.place}")
            self.wait(60)
            if not moment.scene:
                self.roam()
            self.equip(moment)
            if moment.beside:
                self.meet()
            self.wait(moment.wait)
            for pictures, line in moment.prepare:
                self.send(line)
                self.wait(pictures)
            self.release()
            self.send("pause")
            print(f"[trailer] {name}: {self.command(f'state save {path}')}", flush=True)
        return path

    def place(self) -> tuple[int, int]:
        """The tile Ashley stands on and the game's random number."""
        return self.client.word(self.client.word(ACTORS) + TILE), self.client.word(CHANCE)

    def skeleton_health(self) -> int:
        return self.client.word(self.client.word(self.client.word(ACTORS + 4 * SKELETON) + STATISTICS) + 0x18) & 0xFFFF

    def paired(self, pair: str, end: tuple[int, int]) -> bool:
        """Whether a take ended as the first of its pair did. The pause that ends a take can come a game frame late."""
        tile, chance = self.ends.setdefault(pair, end)
        return tile == end[0] and (chance == end[1] or chance * CHANCE_STEP & 0xFFFFFFFF == end[1] or end[1] * CHANCE_STEP & 0xFFFFFFFF == chance)

    def placed(self, line: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = line.split()
        if words[0] == "touch":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def shoot(self, name: str) -> None:
        take = TAKES[name]
        health = 0
        state = None if take.moment == "title" else self.moment(take.moment)
        if name == "touch":  # the first touch only brings up the buttons, and they stay
            self.send("play")
            for _ in range(2):
                self.send(self.placed("touch 3 tap 960 330 4"))
                self.wait(60)
        for shift in (0, 1, 0, 1, 0, 1, -1):
            if state:
                self.send("pause")
                self.command(f"state load {state}")
                for key, value in take.live.items():
                    self.send(f"setires {value}" if key == "ires" else f"cvar {key} {value}")
                self.step(SETTLE)
                health = self.skeleton_health() if take.wound else 0
                time.sleep(0.5)  # the picture that stood before the load is gone
            share = take.rate / 60
            # Two pictures are one game frame. A press at the wrong one of them lands a game frame earlier or later from film to
            # film, so all presses are at even pictures and the next try moves them all by one.
            events = [(max(2, round(at * share / 2) * 2 + shift), self.placed(line)) for at, line in take.events]
            pictures = round(take.pictures * share)
            filming.FPS = take.rate
            path = self.take(name, pictures, [(1, "play"), *events, (pictures, "pause")])
            end = self.place() if state else (0, 0)
            chains = self.client.word(self.client.word(CHAINED)) if state else 0
            wound = health - self.skeleton_health() if take.wound else 0
            print(f"[trailer] {name}: shift {shift}, ends at {end[0]:08X} {end[1]:08X}, {chains} chains, wound {wound}", flush=True)
            self.release()
            for key in take.live:
                self.send(f"setires {SETTINGS['ires']}" if key == "ires" else f"cvar {key}")
            self.send("play")
            if chains >= take.chains and wound >= take.wound and (not take.pair or self.paired(take.pair, end)):
                break
        else:
            print(f"[trailer] {name}: never came out as it should", flush=True)
        if take.rate != 60:
            even = path.with_suffix(".even.mov")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(path), "-vf", "fps=60", "-c:v", "libx264", "-preset", "veryfast",
                            "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(even)], check=True)
            even.replace(path)
        path.replace(self.takes / path.name)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--fresh", action="store_true", help="make the moments again")
    parser.add_argument("--out", type=Path, default=ROOT / "scratch/film/takes")
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    parser.add_argument("--port", type=int, default=6200, help="the control port, one for each run at a time")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no such take: {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:20} {TAKES[name].pictures / 60:4.1f} s  {TAKES[name].moment}")
        return 0
    width, height = map(int, options.size.split("x"))
    out = options.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    if options.fresh:
        for name in {TAKES[name].moment for name in wanted}:
            (out.parent / "states" / f"{name}.state").unlink(missing_ok=True)
    for run in dict.fromkeys(run_of(name) for name in wanted):
        inside = [name for name in wanted if run_of(name) == run]
        with Stage(dict(run[0]), out, (width, height), options.port, TAKES[inside[0]].moment == "title") as stage:
            for name in inside:
                stage.shoot(name)
                print(f"[trailer] {name}: done", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
