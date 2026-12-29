# Zombie Network

A Windows desktop strategy game built with C++20 and SFML 3.1. Defend a connected city network from an outbreak by assigning orders, protecting locations, managing specialists, and deciding which roads to reinforce or sacrifice. The campaign currently contains two chapters and twelve missions.

## Build

1. Install Visual Studio 2022 with the **Desktop development with C++** workload.
2. Install SFML 3.1 for 64-bit Visual C++ and open `Zombie Network.slnx`.
3. Build the `x64` configuration. The project checks for SFML in a sibling `SFML-3.1.0-windows-vc17-64-bit` folder by default. If SFML is elsewhere, set the MSBuild property `SFMLRoot` to its `SFML-3.1.0` directory.
4. Run the built executable from the project directory so it can find the game images.

The game uses Windows system fonts as fallbacks. Font binaries are not included because they are separately licensed; the visual style may differ slightly if the matching fonts are not installed.

## Player data

Campaign progress, settings, and leaderboard data are local files created beside the game. They are intentionally ignored by Git so each player gets a clean local save.

## License

No license is included. All rights reserved by the author.
