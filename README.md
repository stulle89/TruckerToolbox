# Trucker Toolbox

Trucker Toolbox adds a menu to Euro Truck Simulator 2 that opens on top of the running game.
It lets you adjust the game world, your truck or bus and the graphics while you drive, without
leaving the game. The menu is available in English and German.

**Example: Weather**

<img src="images/weather.png" alt="The Weather tab of the menu" width="500">

**Example: Charge**

<img src="images/charge.png" alt="The Charge tab of the menu with an electric truck" width="500">

**Example: Tuning**

<img src="images/tuning.png" alt="The Tuning tab of the menu" width="500">

**Example: Light**

<img src="images/light.png" alt="The Light section of the Graphics tab" width="500">

**Example: Navigation**

<img src="images/navi_ingame_en.png" alt="The Navigation section of the Graphics tab" width="800">

## Installation and usage

> [!WARNING]
> **The DLL is only published under [Releases](../../releases) in this
> repository.** It is not offered for download anywhere else. Do not install a `TruckerToolbox.dll` from
> any other source.

1. Download `TruckerToolbox.dll` from the [latest release](../../releases/latest).
2. Copy `TruckerToolbox.dll` to the `bin/win_x64/plugins` folder in the installation
   folder of Euro Truck Simulator 2. Create the `plugins` folder if it does not exist.
3. Start the game and confirm the message about the use of SDK features.
4. Start driving and press **Ctrl+F8** to open the menu.

After a game update, some functions may be disabled until the plugin is updated. The tested game
version is listed in each release.

## Update

1. Quit the game. It locks the DLL while it is running.
2. Download the new `TruckerToolbox.dll` from the [latest release](../../releases/latest).
3. Overwrite the old `TruckerToolbox.dll` in the `bin/win_x64/plugins` folder with the new one.

Keep `TruckerToolbox.ini` in the same folder. It contains your settings, which the new version continues
to use. The installed version is shown at the bottom right of the menu.

## Uninstall

1. Quit the game.
2. Delete `TruckerToolbox.dll` from the `bin/win_x64/plugins` folder.
3. Delete `TruckerToolbox.ini` from the same folder to remove your settings as well.

## License

Free to use. All rights reserved. The source code is not part of this repository.
