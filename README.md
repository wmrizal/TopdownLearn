# TopdownLearn

An Unreal Engine project with C++ and Blueprint content.

## Requirements

- Unreal Engine 5.9 installed (the version specified by `TopdownLearn.uproject`).
- Visual Studio Code.
- Visual Studio 2022 or Visual Studio Build Tools with the **Desktop development with C++** workload and a Windows SDK. Unreal uses these tools to compile the C++ module.

## Open and run from VS Code

1. Open this project folder in VS Code: **File > Open Folder...**, then select the folder containing `TopdownLearn.uproject`.
2. Open **Terminal > New Terminal** and check that the terminal is PowerShell in the project folder.
3. Set `$UE_ROOT` to the location of your Unreal Engine 5.9 installation. For example:

   ```powershell
   $UE_ROOT = "C:\Program Files\Epic Games\UE_5.9"
   $UE_ROOT = "D:\UnrealEngine\UE_5.9"
   ```

4. Launch the Unreal Editor with the project:

   ```powershell
   & "$UE_ROOT\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\TopdownLearn.uproject"
   ```

   If the editor asks to compile missing modules, allow it. When the editor is running, use Unreal Engine's Live Coding for C++ changes instead of compiling directly from the IDE, which can cause locked DLL errors.
5. In Unreal Editor, press **Play** to run the project. The configured editor startup map is `TopDown/Lvl_TopDown`.

Click or tap the green goal marker near a corner of the map. The character will walk to it and display the game complete screen on arrival.
After five seconds on the complete screen, a quit prompt appears; press a key or button, click, tap, or scroll to quit.
To play a sound when the C++ start screen is dismissed, import a WAV or OGG file under `Content/Sounds`. Set `StartScreenExitSound` under `[ /Script/TopdownLearn.TopdownLearnGameInstance ]` in `Config/DefaultGame.ini` to the asset's package path, for example `/Game/Sounds/StartScreenExit.StartScreenExit`. This does not require a Blueprint.

The character's current and maximum health appear in the top-right corner. The red damage marker hurts the character for 10 health immediately on entry, then every two seconds while they remain nearby. Leaving its range stops the damage; returning causes immediate damage and starts a new two-second countdown. Its damage amount can be changed on the damage point actor.

The wandering NPC uses C++ to switch between the template mannequin's idle and walk animations. Click it nearby to interact; assign a Hello Sound on the NPC to hear a greeting.

The player and NPC play randomized footsteps from the six `Content/Sounds/step` assets while moving on the ground. Animation notifies call the C++ footstep component at footfalls without footstep ground traces.

The grass plain grows up to three mushrooms. Each appears after 5–20 seconds and regrows after harvesting. Stand nearby and press E or click **Harvest mushroom**. Press I to open or close the inventory and see the saved mushroom count, weight, and space used. Inventory holds up to 20 kg and 1 m³ (1,000 L); each mushroom weighs 100 g and occupies 50 mL. A mushroom remains available if either limit is reached or the inventory cannot be saved.

## Build from the VS Code terminal

Use this for an initial build before opening the editor, or when the Unreal Editor is closed. While the editor is running, use Unreal Engine's Live Coding instead.

With `$UE_ROOT` set as above, build the Editor target from the project folder:

```powershell
& "$UE_ROOT\Engine\Build\BatchFiles\Build.bat" TopdownLearnEditor Win64 Development "-Project=$PWD\TopdownLearn.uproject" -WaitMutex
```

If you change C++ files and the generated Visual Studio project files are missing or stale, regenerate them from the `.uproject` file using Unreal's **Generate Visual Studio project files** option, then reopen the folder in VS Code.

Fab is disabled for this project because its installed plugin binaries may not match the engine build. To use Fab, install a compatible plugin and engine build, then re-enable it in the project settings.

## Project layout

- `TopdownLearn.uproject` — Unreal project settings and engine association.
- `Source/` — C++ game and editor target definitions.
- `Content/` — maps, Blueprints, assets, and variant content.
- `Config/` — project and default map settings.
