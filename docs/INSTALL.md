# Building and installing it

*(Español: [INSTALL.es.md](INSTALL.es.md))*

From an empty folder to the game on the console. It was followed that way, with the commands on this page, before publishing it.
Steps 2, 3 and 5 take about 4 minutes on a 24-thread PC with a fast connection, and need nobody in front.

## 1. What the PC needs

| | |
|---|---|
| **Windows** | 10 or 11, 64-bit, and some 3 GB free on the drive you build on |
| **[Git](https://git-scm.com/downloads/win)** | Any recent version |
| **[Python](https://www.python.org/downloads/windows/)** | 3.10 or newer |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Community is enough, and free. In its installer: the **Desktop development with C++** workload, and under **Individual components**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), which its search box finds by name |
| **Your own two discs** | For the Dreamcast: *Marvel vs. Capcom 2*, from the **United States**, and *Capcom vs. SNK 2*, from **Japan**. Each as a `.chd`, which is a single file; [the other formats](DEPENDENCIES.md#what-you-put) are bigger |

If something is missing, the scripts stop at once and say what.

**Every command on this page goes in the same place:**

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From the folder made for this, `C:\umvc2`.

## 2. Download everything

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. These lines make the folder, `C:\umvc2`, and go into it.

```powershell
mkdir C:\umvc2
cd C:\umvc2
git clone https://github.com/jajdp/umvc2-xbox
powershell -ExecutionPolicy Bypass -File umvc2-xbox\tools\preparar.ps1
```

The folder can be another one, as long as its path is short and **has no spaces or accented letters**.

`preparar.ps1` brings UMVC2 and SDL3 for the Xbox, puts our changes in them, and downloads the two compilers the game is built with.
It takes about 2 minutes on a fast connection: it is some 520 MB. Nothing is installed on the PC; everything stays in that folder.

**It worked if** it ends with a green line, `todo listo en C:\umvc2`. If it is cut halfway, run it again: what is already there is
left alone.

## 3. Build the game

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\umvc2` (type `cd C:\umvc2` first).

```powershell
powershell -ExecutionPolicy Bypass -File umvc2-xbox\tools\compilar.ps1
```

It takes about 2 minutes on a 24-thread PC, and longer the fewer it has. It runs at low priority, so the PC stays usable. If it is cut,
run it again: it goes on from where it was.

**It worked if** the last line is `listo: C:\umvc2\build\umvc2.exe`, some 6 MB.

## 4. The certificate

A console only installs signed packages, and the signature is yours. **Once and never again**, create a certificate:

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From any folder.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

It stays in your Windows user, and the console does not need a copy.

## 5. The package

> **Where to type this:** in **PowerShell** — press the **Windows** key, type `powershell` and press **Enter** — in a
> **normal** window, not “as administrator”. From `C:\umvc2` (type `cd C:\umvc2` first).

```powershell
powershell -ExecutionPolicy Bypass -File umvc2-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**It worked if** it ends with `listo: C:\umvc2\paquetes\UltimateMarvelVsCapcom2_1.0.0.0_x64.msix`, some 3.5 MB. Next to it, it
leaves `Microsoft.VCLibs.x64.14.00.appx`, Microsoft's C++ libraries, which the console asks for. If you already had certificates of
your own it stops and lists them: pick one with `-Certificado 'CN=My Xbox packages'`.

The package comes out with plain images: a 2 on a dark background. To use your own, see [ASSETS.md](ASSETS.md).

## 6. Install it

The console has to be in **Developer Mode** ([how to turn it on](https://learn.microsoft.com/windows/uwp/xbox-apps/devkit-activation)),
**with a profile signed in**, and with its portal enabled: in **Dev Home**, on the **Home** tab, **Remote Access Settings**,
tick **Enable Xbox Device Portal** and set a user name and a password. Dev Home shows the address there.

1. On the PC, open that address in a browser: `https://`, the console's numbers and `:11443` at the end. The browser warns that
   the site is not trusted, because the certificate is the console's own: go on anyway, and type that user name and password.
2. On **Home**, under **My games & apps**, press **Add**.
3. Choose `C:\umvc2\paquetes\UltimateMarvelVsCapcom2_1.0.0.0_x64.msix` and press **Next**.
4. As a dependency, choose `C:\umvc2\paquetes\Microsoft.VCLibs.x64.14.00.appx`, and press **Start**.

**It worked if** **Ultimate Marvel vs. Capcom 2** shows up in that list.

## 7. Give it the discs

The console needs some 630 MB free while it does this, and 290 MB from then on.

1. On the console, open **Ultimate Marvel vs. Capcom 2**. It asks for its two discs. Leave it with **B**: opening it is what creates
   its folders.
2. In the portal, **File explorer** → **LocalAppData** → the folder that starts with `UltimateMarvelVsCapcom2` → `LocalState` →
   `disc`.
3. Choose there the file of the first disc and press **Upload**. When it is done, the same with the second one.
4. Open the game again. It finds them both, takes what it needs from each in some 11 seconds, and goes on by itself.

**It worked if** the title comes up. The discs are not needed any more: you can delete the two of them from that same page of the
portal, and the console gets their 340 MB back. What the game took from them stays, and updating it does not ask for them again.

## 8. Play

| What | Xbox controller |
|---|---|
| Move | The D-pad or the left stick |
| Punches, light and heavy | **X** and **Y** |
| Kicks, light and heavy | **A** and **B** |
| Call the first partner, and the second | **LB** or **RB**, and **LT** or **RT** |
| Start and pause | **Menu** |
| Taunt | **View** |
| In the menus: accept, and go back | **A** and **B** |
| (the port's own) Frame counter | Click the right stick, **R3**. It starts turned on, at the top left |

- **The new fighters**, Maki, Kyosuke, Yun and Vega, are in **Ultimate**, one of the two sets of rules each mode asks about. They are
  bought with the points you earn, in **Single Player** → **Secret Factor** → **Shop**, or all of them at once with **Option Mode** →
  **Game Option** → **Unlock All**. How each of them fights is in
  [UMVC2's own guide](https://github.com/djultra64/UMVC2/blob/0.3.3/ports/port/dist/PLAYING.md).
- **Other buttons:** **Option Mode** → **Controls**.
- **Leave Resolution on auto**, in **Option Mode** → **Video**, above all on a Series S: that is how the game lowers the sharpness for a
  second in the biggest combos, and does not lose speed.
- **Your own music:** in `LocalState\mods\music`, with the names that **Option Mode** → **Music** → **Customize Music** says.
- **Going out with the Xbox button:** the game waits, and if you come back to it through the guide —the **Xbox** button again, down to the
  game, and **A**— the match goes on where it was. If you open it again from Dev Home, or open another game in between, the console closes
  it: the match you were in is lost; what had been saved is not. The game saves by itself, at the end of each match.
- **Your save** is `LocalState\savegame.bin`, and it is the same file as on a PC: it can be taken from one to the other, with the game
  closed.

## 9. Update it, or remove it

**A new package**, with new images or because this recipe has changed: `git -C umvc2-xbox pull`, then steps 2 (only its last line), 3
and 5 again, with the version one higher each time — the console refuses a different package with the same number, and a lower one.
Close the game and install it on top, as in step 6: the save, the settings and what it took from the discs stay.

**Remove it from the console**: in Dev Home, on the game, the **View** button and **Uninstall**. ⚠ It takes **your save** with it,
`LocalState\savegame.bin`: the portal's **File explorer** lets you download it first. The settings are `umvc2.cfg`, next to it, and the
colors you have made for the fighters, `umvc2_colors.json`.

**From the PC**: delete `C:\umvc2`. And the certificate, if you do not want it for anything else: in `certmgr.msc`, under **Personal**,
and the copy Windows leaves under **Intermediate Certification Authorities**.

## When it goes wrong

| What you see | What it is |
|---|---|
| `A Visual Studio 2022 le falta: …` | That component is not installed: add it with the Visual Studio Installer |
| `Falta Python 3.10 o más nuevo` | There is no Python, or it is an old one. A new Windows has a `python` that only opens the Store: that is not it |
| `La carpeta … lleva espacios, eñes o acentos` | The game cannot be built from such a path, with spaces or accented letters: use another folder, such as `C:\umvc2` |
| A step that starts with `preparar-` fails, or `No se ha podido bajar …` | There is no connection, or it was cut. Run it again |
| `… no es el archivo que se esperaba` | That download came in damaged: delete the file it names and run it again |
| `compilar-2-juego` fails, and its log speaks of memory | The PC has run out of it: do step 3 again with `-Hilos 4` at the end |
| The console rejects the package, or installs it and it is still the old one | The version did not go up: step 5 with a higher `-Version` |
| The console says there is no room, `There is not enough space on the disk` (`0x80070070`), and there is | Everything that is installed or uploaded goes through a part of the console of only 5 GB, shared by all your Developer Mode apps. Upload the discs one at a time. What takes it up is in the portal's **File explorer**, in `DevelopmentFiles` |
| The game is installed, and opening it does nothing | Nobody is signed in on the console: it happens after every restart |
| There is no folder called `disc` | The game has not been opened yet (step 7) |
| It keeps asking for a disc | That one is not in `LocalState\disc`, or it is the PlayStation 2 one: it has to be the Dreamcast's |
| **CHECK DISC REGION** | It is the right game from the wrong country: *Marvel vs. Capcom 2* has to be from the United States, and *Capcom vs. SNK 2* from Japan |
| On a Series S, the picture stops for half a second at the beginning, with Capcom's logo | The console does that, and it does not happen again |
| The picture freezes a few seconds after opening it, or the game opens twice | The console has taken the GPU away from it. Wait without touching anything: it notices in some 5 seconds and opens again by itself ([why](HOW-IT-WORKS.md#when-the-console-takes-the-gpu-away)) |
| After a screenshot, **Screenshot upload to the XBOX network failed** | It is the console's own notice, and it is only about uploading it: the screenshot is in its gallery. Seen with the **Xbox** button and then **Y**; the controller's own button for it has not been looked into |

What the game says about itself is in `LocalState\umvc2.log` and `LocalState\umvc2-64.log`; and if it crashes, where it was, in
`umvc2-crash.txt`. If you [tell us here](https://github.com/jajdp/umvc2-xbox/issues), those are the files to attach.
