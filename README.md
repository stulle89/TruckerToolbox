# <img src="images/logo_title.png" alt="Logo of Trucker Toolbox" width="32" align="absmiddle"> Trucker Toolbox

Trucker Toolbox adds a menu to Euro Truck Simulator 2 (ETS2) and American Truck Simulator (ATS). It supports trucks,
buses and cars. Most of the tests are done in ETS2.

The menu is available in nine languages: :gb: English, :de: German, :fr: French, :poland: Polish, :tr: Turkish,
:brazil: Portuguese (Brazil), :es: Spanish, :it: Italian and :czech_republic: Czech.

<br>

> [!WARNING]
> **The official DLL is only published under [Releases](../../releases) in this
> repository.** Do not install a `TruckerToolbox.dll` from any other source.

> [!NOTE]
> **The full source code is in this repository.** GitHub [builds the DLL](../../actions) of each release directly from it.
> If you got the DLL from anywhere else, [check your file](#check-your-file) before you install it. You can also
> [build the DLL yourself](#build-it-yourself).

<br>

Do you have a question or an idea, or did you find a bug?
[Open an issue](../../issues) or [write me on Reddit](https://www.reddit.com/user/stullepulle/).

<br>

## What it changes in the game

These are only some of the functions. The [list of features](FEATURES.md) contains all of them, also in
[German](FEATURES.de.md).

### Widgets

<p align="center"><img src="images/widgets.png" alt="The view of the driver with widgets for time, destination, speed, fuel and more" width="800"></p>

<p align="center"><img src="images/widgets_screenshot.jpg" alt="Screenshot of the game with two widgets, the navigation widget, the menu and the widget designer" width="800"><br><sup>The yellow outlines are only shown while you edit the widgets in the menu.</sup></p>

<br>

### Job planner

<p align="center"><img src="images/jobs.png" alt="The job planner: a random job, a truck job from Hamburg to Vienna with selected cargo, and a bus line with two stops in between" width="800"></p>

<br>

### Weather, time of day and sleep

<p align="center"><img src="images/weather.png" alt="A truck in the sun and in falling snow, a bus in the rain, the sky from night to day, and a truck whose driver sleeps next to a road at night" width="800"></p>

<br>

### Refuel, charge and repair

<p align="center"><img src="images/service.png" alt="A bus is refueled, an electric truck is charged, and a damaged truck is repaired" width="800"></p>

<br>

### Axles, doors and sun blinds

<p align="center"><img src="images/controls.png" alt="A truck with trailer with adjustable suspension, raised liftable axles and differential lock, and a bus with open doors and sun blinds" width="800"></p>

<br>

### Tuning and workshop

<p align="center"><img src="images/tuning.png" alt="A truck climbs a hill faster with more engine power, a bus with a low and a high axle ratio, a truck that stops earlier on a wet road with more tire grip, and a workshop that opens around a truck in the landscape" width="800"></p>

<br>

### Lights

<p align="center"><img src="images/light.png" alt="A road at night with the default and with improved headlights, the matrix high beam that leaves out an oncoming car and a car ahead, a junction with and without cornering lights, and colored daytime running lights, ambient lighting and beacons" width="800"></p>

<p align="center"><img src="images/light_screenshot.jpg" alt="Screenshot of the game at night: the cornering light of a truck illuminates the road and the curb next to it" width="800"><br><sup>Example of the cornering lights</sup></p>

<br>

### Navigation

<p align="center"><img src="images/navigation.png" alt="The navigation map with the colors of the game and with the Maps colors for day and night" width="800"></p>

<br>

### Traffic and road events

<p align="center"><img src="images/traffic.png" alt="A motorway with no, normal and dense traffic, and accidents, roadworks, police and a helicopter" width="800"></p>

<br>

### Gates and blocked roads

<p align="center"><img src="images/barriers.png" alt="A truck stops at a toll gate or drives through it, and blocked roads with symbols or small dots" width="800"></p>

<br>

### Economy

<p align="center"><img src="images/economy.png" alt="A truck and a bus earn more money and experience points with a factor of 2 and 10" width="800"></p>

<br>

### Passengers

<p align="center"><img src="images/passengers.png" alt="The satisfaction of the passengers of a bus with different sensitivity, and the sounds of drunk passengers" width="800"></p>

<br>

### Walking

<p align="center"><img src="images/walking.png" alt="The driver sits in a truck, and walks around next to it after getting out. The driver of a bus stands up and walks around inside" width="800"></p>

<br>

## The menu

Click a picture to enlarge it.

| Info | Tuning |
| :---: | :---: |
| <img src="images/menu_info.png" alt="The Info tab of the menu with the values of a truck" width="400"> | <img src="images/menu_tuning.png" alt="The Tuning tab of the menu" width="400"> |
| **Light** | **Cornering lights** |
| <img src="images/menu_light.png" alt="The Light section of the Graphics tab with the headlights, headlight leveling, daytime running lights and beacons" width="400"> | <img src="images/menu_cornering.png" alt="The cornering lights in the Light section of the Graphics tab" width="400"> |
| **Navigation** | **Traffic** |
| <img src="images/menu_navigation.png" alt="The Navigation section of the Graphics tab" width="400"> | <img src="images/menu_traffic.png" alt="The Traffic section of the Gameplay tab" width="400"> |
| **Passengers** | **Barriers** |
| <img src="images/menu_passengers.png" alt="The Passengers section of the Gameplay tab with the sensitivity of the passengers of a bus" width="400"> | <img src="images/menu_barriers.png" alt="The Barriers section of the Gameplay tab with blocked roads and gates" width="400"> |
| **Charge** | **Job** |
| <img src="images/menu_charge.png" alt="The Charge tab of the menu with an electric truck" width="400"> | <img src="images/menu_job.png" alt="The Job tab of the menu with the current job and the button of the job planner" width="400"> |
| **Controls** | **Weather** |
| <img src="images/menu_controls.png" alt="The Vehicle section of the Controls tab with the doors and sun blinds of a bus" width="400"> | <img src="images/menu_weather.png" alt="The Weather tab of the menu with the time of day, the weather and the sky" width="400"> |

<br>

## Installation and usage

1. Download `TruckerToolbox.dll` from the [latest release](../../releases/latest).
2. Copy `TruckerToolbox.dll` to the `bin/win_x64/plugins` folder in the installation
   folder of the game. Create the `plugins` folder if it does not exist.
3. Start the game and confirm the message about the use of SDK features.
4. Start driving and press **Ctrl+F8** to open the menu.

After a game update, some functions may be disabled until the plugin is updated. The tested game
version is listed in each release.

<br>

## Update

1. Quit the game. It locks the DLL while it is running.
2. Download the new `TruckerToolbox.dll` from the [latest release](../../releases/latest).
3. Overwrite the old `TruckerToolbox.dll` in the `bin/win_x64/plugins` folder with the new one.

Keep `TruckerToolbox.ini` in the same folder. It contains your settings, which the new version continues
to use. The installed version is shown at the bottom right of the menu.

<br>

## Uninstall

1. Quit the game.
2. Delete `TruckerToolbox.dll` from the `bin/win_x64/plugins` folder.
3. Delete `TruckerToolbox.ini` from the same folder to remove your settings as well.

Trucker Toolbox never modifies your savegame files or the files of the game, so there is nothing to restore.
Progress that you made while using it, such as money and XP, is saved by the game as usual and is kept.

<br>

## Check your file

This shows whether your `TruckerToolbox.dll` is really the official one. You do not need it if you downloaded the DLL
from the [releases](../../releases) of this repository. It works for version 1.62.0 and later.

Every file has a checksum, which is like a fingerprint: if two checksums are the same, the files are identical.

1. Open PowerShell in the folder with the DLL and run `Get-FileHash TruckerToolbox.dll`.
2. Open the [attestations](../../attestations), which are GitHub's proof of where the official DLLs come from. Select the
   entry with the release date of your version. The checksum is at the bottom of its page, behind `sha256:`.
3. Compare the two checksums. Upper and lower case do not matter. If they are different, delete the file and download the
   DLL from the [latest release](../../releases/latest).

If you use the [GitHub CLI](https://cli.github.com), you can run this command instead:
`gh attestation verify TruckerToolbox.dll -R stulle89/TruckerToolbox`

<br>

## Build it yourself

This requires Visual Studio or its Build Tools with "Desktop development with C++", which includes CMake.

1. Download "Source code (zip)" from the [latest release](../../releases/latest) and extract it.
2. Download the [SCS Telemetry SDK](https://modding.scssoft.com/wiki/Documentation/Engine/SDK/Telemetry) from SCS Software and extract it into the same folder so that
   `SDK/include/scssdk_telemetry.h` exists. The SDK is not part of the source code.
3. Open the "Developer PowerShell for VS" in this folder and run:

   ```powershell
   cmake -S . -B build -A x64
   cmake --build build --config Release
   ```

The DLL is then in `build/Release/TruckerToolbox.dll`.

<br>

## License

Copyright (C) 2026 Stulle

Trucker Toolbox is free software under the [GNU General Public License v3.0](LICENSE). You may use, change
and share it. If you share a changed version, you must also provide its source code under the same license.
There is no warranty.
