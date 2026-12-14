# Fourteen States for the Super NES

A Super NES version of [Fourteen States](https://bradploeger.com/games/fourteen-states/), the Appalachian Trail thru-hike game in the spirit of The Oregon Trail. Walk 2,197.9 miles from Springer Mountain to Katahdin, or the other way, in one sitting. There are no saves, just like the old trail games.

![Four screens from the game: a trail family walking through Pennsylvania, Woods Hole Hostel, camp at dusk, and Roan Mountain](docs/screens.png)

**Status: v1.0-rc1, a release candidate.** It plays from start to finish in emulators. It hasn't been tried on real hardware yet.

## Download and play

1. Download [`fourteen_states-v1.0-rc1.sfc`](https://github.com/bradploeger/fourteen-states-rom/raw/main/release/fourteen_states-v1.0-rc1.sfc) from the `release` folder. Builds are also listed on the [Releases page](https://github.com/bradploeger/fourteen-states-rom/releases) when one is published there.
2. Open it in a Super NES emulator such as [Snes9x](https://www.snes9x.com/), [bsnes](https://github.com/bsnes-emu/bsnes) or [Mesen](https://www.mesen.ca/).

`release/SHA256SUMS` has the checksum if you want to check your download.

### Controls

| Button | What it does |
| --- | --- |
| D-pad up and down | Move through choices |
| A or START | Choose, or go on to the next page |
| D-pad left and right | Change a number, a date or your hiker |
| L and R | Change a date by a week, or your age by ten years |
| Hold B or Y | Walk faster |

## What's in it

- Every town, landmark and road crossing from the web game, at their real miles
- Your age, direction, start date and gear set the hike up. Pace, food rations and where you sleep are yours to change each morning
- Health, energy, mood, food, money and shoes. Blisters, rolled ankles, norovirus, giardia, Lyme disease, hypothermia
- Typical weather for each place and week, with snow that builds up and slows you down
- Towns with groceries, town meals, hostels, motels, work-for-stay, doctors, new shoes and hiker boxes
- Trail magic, bears, rattlesnakes, moose, thunderstorms, high water, the half-gallon challenge, Trail Days, Mount Washington, Mahoosuc Notch, the Kennebec and the Hundred-Mile Wilderness
- Woods Hole Hostel, with the morning sunrise and home-roasted coffee
- A trail family that walks with you, and says goodbye
- Number One at the Mason-Dixon line, and Breadcrumb at the Audie Murphy Monument
- The Leave No Trace class and the A.T. hang tag, with a quiz. Hikers without a tag hear about it
- Katahdin opens in late spring and closes around October 15
- A page remembering the people lost to Hurricane Helene
- Pixel art drawn by the web game's own code: seven seasons of scenery, towns, camp at dusk, both summits and 24 landmarks

### How it differs from the web game

The year is fixed at 2027, so weather is typical for the date, not a real past year, and there are no Helene closures. You pick from four gear sets instead of choosing each item. There's no phone battery, no flip-flop and no sponsor listings.

## Build it yourself

You need Linux or macOS (Windows works through WSL), `make`, `gcc`, `cmake`, Python 3 and Git.

1. Install [PVSnesLib](https://github.com/alekmaul/pvsneslib), the Super NES C toolchain, and build it:

   ```sh
   git clone --recurse-submodules https://github.com/alekmaul/pvsneslib.git
   cd pvsneslib
   export PVSNESLIB_HOME=$(pwd)
   make
   ```

2. Build the ROM:

   ```sh
   git clone https://github.com/bradploeger/fourteen-states-rom.git
   cd fourteen-states-rom
   export PVSNESLIB_HOME=/path/to/pvsneslib
   make
   ```

   This writes `fourteen_states.sfc`, a 1 MB LoROM image. It should match `release/fourteen_states-v1.0-rc1.sfc` byte for byte.

### Rebuilding the art and game data

The converted art (`data/*.bin`), the asset table (`src/assets.h`) and the game data (`src/game.h`, `data/strs.bin`) are checked in, so `make` is all you need. To regenerate them from the web game after it changes:

```sh
pip install pillow playwright && python3 -m playwright install chromium
python3 tools/make_lab.py path/to/fourteen-states/index.html   # exposes the web game's drawing code, exports trail data
python3 tools/render.py                                        # draws every scene, hiker and landmark
python3 tools/build_art.py                                     # converts them to Super NES tiles, maps and palettes
python3 tools/gen_game.py                                      # writes the game data, text and events
make
```

`tools/gen_game.py` is also where the events, text and quiz live.

### Testing

`tools/run.c` is a small headless test harness for the Snes9x libretro core. It plays a ROM from a script of button presses, saves screenshots, and can print game variables straight from Super NES memory. `tools/stats.py` uses it to run autopilot hikes and count how they end.

## Credits

Made by Brad "Number One" Ploeger. Built with [PVSnesLib](https://github.com/alekmaul/pvsneslib) by Alekmaul and contributors, which also supplies the 8x8 font. Trail data, text and art come from the web version of Fourteen States.

## Manifesto

I build every project by the principles in my personal manifesto on privacy, freedom, transparency and authenticity. Like the browser version of Fourteen States, the ROM has no accounts and collects nothing about the people who play it. Read the full text in [MANIFESTO.md](MANIFESTO.md) or at [bradploeger.com/manifesto](https://bradploeger.com/manifesto/).

## License

Released under the [MIT License](LICENSE). You may use, change, share or sell this code, as long as you keep the copyright notice and license with it. PVSnesLib, and the font that comes from it, are under PVSnesLib's own MIT license.

This game isn't affiliated with the Appalachian Trail Conservancy, the National Park Service, Baxter State Park or anyone else who runs the trail. Please don't plan a real hike with it. Start with the [Appalachian Trail Conservancy](https://appalachiantrail.org/) instead.
