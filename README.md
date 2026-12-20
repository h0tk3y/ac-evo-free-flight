# AC EVO Free Flight

Fly past the 50 m limit in Assetto Corsa EVO’s **Free Roam** mode. Free Flight keeps the game's F7 camera, controls and photo settings. It works in single player and was tested on a private multiplayer server.

**[Download FreeFlight for Windows x64](https://github.com/h0tk3y/ac-evo-free-flight/releases/latest/download/FreeFlight-win-x64.zip)** · [All releases and checksums](https://github.com/h0tk3y/ac-evo-free-flight/releases)

GitHub Actions builds the executable from source on Windows. The [release notes](https://github.com/h0tk3y/ac-evo-free-flight/releases/latest) link to the exact commit and build log. To verify the extracted file, run `Get-FileHash .\FreeFlight.exe` in PowerShell and compare the SHA-256 with the one listed for the EXE.

**Supported game version** — EVO 0.10.2+release.122, Steam build `27449094`. Free Flight checks the exact game executable and stops on other builds.

![The F7 camera looking down on fields and a village in the Eifel, 4.78 km from the car in multiplayer](evidence/multiplayer-4784m.jpg)

*Private multiplayer Free Roam, 4.78 km from the parked car. The minimap still follows the car.*

## Start flying

1. Download `FreeFlight-win-x64.zip` and extract it anywhere. You can leave your game folder and Steam launch options alone.
2. Start EVO, enter **Free Roam** and park. Press **F7** and set the camera mode to **Free**.
3. Alt-Tab out and double-click **FreeFlight.exe**. When you see **Free flight enabled**, leave the console open and switch back to EVO.
4. Fly using your usual camera controls. Hold the **right mouse button** and move the mouse to look around. Scroll **down** to speed up or **up** to slow down. Check **Settings → Controls → Camera** for your movement keys.

**To stop**, switch to the Free Flight console and press **Enter**. EVO restores the 50 m limit and brings a distant camera back toward the car. Do this before leaving the session. Run Free Flight again for your next session.

## If something goes wrong

| Symptom | What to do |
| --- | --- |
| The screen goes black or trees float above you | You may have flown below the terrain. Reverse, climb, or switch to a driving camera and back to F7. Slow down as you approach hills. |
| “Limit already off” | Wait until Free Roam finishes loading and check for another copy of Free Flight. |
| “Unsupported EVO executable” | Check [releases](https://github.com/h0tk3y/ac-evo-free-flight/releases) for a version that supports your game build. |
| “Cannot access EVO” | Run EVO and Free Flight as the same Windows user. |
| The console was closed without pressing Enter | Restart EVO to clear any remaining change. |

## Multiplayer

Use Free Flight only where camera mods are allowed. The tests used a private dedicated server. Public servers and human opponents are untested.

- **Other drivers** — EVO rendered a server-controlled Dallara as a networked car about 4 km away. The distance at which a server sends vehicle updates can still limit what you see.
- **Road traffic** — On the test server, AI traffic disappeared about 800 m from the nearest viewer. Flying away from the car didn't move that area. To see traffic in another town, drive or fast travel closer first.

[See the Dallara from above](https://github.com/h0tk3y/ac-evo-free-flight/blob/main/evidence/dallara-4080m.jpg) · [Test results and technical details](https://github.com/h0tk3y/ac-evo-free-flight/blob/main/FINDINGS.md)

## What changes on my PC?

Free Flight checks the game build, camera instructions and stock radius, then switches off one camera flag in the running client. It leaves game files, traffic settings and network messages unchanged. It was tested alongside ACEvoPerf 0.3.2. To uninstall, stop Free Flight and delete its extracted folder.

<details>
<summary>Optional commands</summary>

Run these from PowerShell in the extracted folder.

| Command | Effect |
| --- | --- |
| `.\FreeFlight.exe --status` | Read the limit state and last measured distance without changing either. |
| `.\FreeFlight.exe --seconds 60` | Enable for one minute and restore automatically. Accepts 1–3600 seconds. |
| `.\FreeFlight.exe --check "C:\path\to\AssettoCorsaEVO.exe"` | Check compatibility without starting EVO. |

The distance display shows the separation between the camera and its reference. It can stop updating outside Free mode. Moving the car can change the reading even when the camera is stationary.

</details>

<details>
<summary>Build, test and release</summary>

Use Windows x64 with Visual Studio 2022 C++ tools, a Windows SDK and PowerShell 7. Run from the repository root.

```powershell
.\build.cmd
.\tests.ps1
.\tests.ps1 -Game "C:\path\to\AssettoCorsaEVO.exe"
.\package.ps1
```

The build produces `dist\FreeFlight.exe`. The basic tests run without the game. Passing `-Game` also verifies the installed executable, camera references and radius. Packaging writes the Windows ZIP and its SHA-256 checksum to `release\`.

GitHub Actions builds and tests pushes to `main` and pull requests. To publish a release, push a new version tag such as `v0.2.0` pointing to the tested commit. The workflow builds from that tag and publishes the ZIP and checksum. The mod and game use separate version numbers.

</details>
