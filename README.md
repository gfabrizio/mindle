# Mindle

[![Tests](https://github.com/gfabrizio/mindle/actions/workflows/test.yml/badge.svg?branch=main)](https://github.com/gfabrizio/mindle/actions/workflows/test.yml)
[![Core line coverage](docs/lines.svg)](#tests-and-coverage)
[![Core branch coverage](docs/branches.svg)](#tests-and-coverage)
[![Buy Me a Coffee](https://img.shields.io/badge/Buy%20Me%20a%20Coffee-FFDD00?logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/gfabrizio)

Mindle is a native, English-language client for text-based multiplayer worlds (MUDs).
It connects directly over TCP/Telnet. The reader builds use FBInk and Linux touch
events. The desktop app uses SDL2. No proxy, browser or companion computer is
required during play.

**You choose the server.** Mindle starts with no host or port. It keeps your
selection in memory until you exit. It never saves credentials or a transcript.
Server messages appear in the language provided by the game.

<p>
  <img src="docs/home.png" width="305" alt="Mindle home screen with no server selected">
  <img src="docs/keyboard.png" width="305" alt="Host and port entry with the on-screen keyboard">
</p>

## Choose your installation

| Device | Requirements and verification | Guide |
| --- | --- | --- |
| Kobo Libra H2O (384) | ARMv7, portrait mode, NickelMenu. An earlier build ran on firmware 4.38.23697. | [Kobo](#kobo) |
| Other Kobo readers | Experimental. Requires compatible firmware, framebuffer and touch input. | [Kobo](#kobo) |
| Kindle e-readers | Experimental. Requires ARMv7 binary support and an existing native scriptlet launcher. Stock firmware cannot launch this package. | [Kindle](#kindle) |
| macOS | Native SDL2 build, tested on Apple Silicon. | [macOS](#macos) |
| Linux desktop | SDL2, C11 compiler, Make and pkg-config. Debian and Ubuntu commands below. | [Linux](#linux) |

Use a desktop build to try Mindle if your reader cannot run native applications.
There is no Android APK, iOS app, Fire tablet build or Windows installer.

## Get the source

You need read access to this private repository. Install Git and the
[GitHub CLI](https://cli.github.com/), then run these commands in a terminal.
Skip login if `gh auth status` already shows an authorized account.

```sh
gh auth login
gh repo clone gfabrizio/mindle
cd mindle
```

Run build and test commands from the repository root. Keep the two font files
in `assets/` at the root of the checkout.

## Get reader packages

### Download from GitHub Actions

1. Open [Tests](https://github.com/gfabrizio/mindle/actions/workflows/test.yml) and
   select a successful run for the desired commit on `main`.
2. In **Artifacts**, download **mindle-readers**. Extract the outer ZIP on your
   computer. It contains separate Kobo and Kindle ZIPs with SHA-256 files.
3. If the artifact expired, use the source build below. You can also use
   `gh run download RUN_ID --repo gfabrizio/mindle --name mindle-readers --dir build`
   with the numeric run ID from the run URL.
4. Verify your reader's ZIP before extracting it. The GitHub **Code → Download ZIP**
   button downloads source files only.

### Build on macOS or Linux

Install Git, Make, Python 3.10 or newer and [uv](https://docs.astral.sh/uv/getting-started/installation/).
On macOS install the Xcode command line tools with `xcode-select --install` if
missing, then use `brew install uv python`. On Debian or Ubuntu run
`sudo apt-get install build-essential git python3 python3-venv`. If uv is
missing on Linux, create a virtual environment and install it there.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install uv
```

Run both commands from the repository root.

```sh
./scripts/setup-readers.sh
make package
```

The setup script installs Zig 0.14.1 and fetches a pinned FBInk revision
and its required submodules under `.local/`. The first build needs Internet
access. No reader has to be connected. `make readers` builds only the static
ARMv7 executables. `make package` also creates the ZIPs, compares each member
with its source, checks the ELF architecture and tests the launcher scripts
with a mock executable.

### Verify the download

In the directory containing the ZIPs and matching checksum files
(`build/` for local builds), use the command for your computer.

```sh
# macOS
shasum -a 256 -c mindle-kobo.zip.sha256
shasum -a 256 -c mindle-kindle.zip.sha256

# Linux
sha256sum -c mindle-kobo.zip.sha256
sha256sum -c mindle-kindle.zip.sha256
```

Run only the line for the target archive. Stop if the result is not `OK`.
Back up existing Mindle files before upgrading. Do not replace an entire
shared folder such as `.adds`, `.adds/nm` or `documents`.

## Kobo

### Prepare NickelMenu

1. Check the model and software version in **Settings → Device information**.
   Check [NickelMenu's compatibility and installation guide](https://pgaskin.net/NickelMenu/).
   Its published compatibility notes exclude firmware 5.x. Stop if your
   configuration is unsupported.
2. If NickelMenu is already present, skip to the package installation.
   Otherwise download the official NickelMenu `KoboRoot.tgz` linked from its guide.
3. Connect the Kobo using a data-capable USB cable and tap **Connect**.
   Open the **KOBOeReader** drive. Show hidden files with Command-Shift-Period
   in Finder or Ctrl-H in most Linux file managers.
4. Copy the unopened NickelMenu `KoboRoot.tgz` into the existing `.kobo/`
   directory. Eject safely, unplug and wait for the reader to finish updating.
   Confirm that NickelMenu appears in the original Kobo interface.
5. Mindle itself does not require KOReader. If using KOReader, exit to the
   Kobo interface before launching Mindle from NickelMenu.

### Install by USB

1. Connect the reader again and open the mounted drive. Extract
   `mindle-kobo.zip` into an empty folder on your computer. Enable hidden
   files if the extracted folder looks empty.
2. Copy `.adds/mindle/` to the reader's `.adds/mindle/`. Copy the single
   file `.adds/nm/mindle` into the reader's existing `.adds/nm/`.
   Preserve other menu entries. Check the installed paths against this layout.

```text
.adds/
  mindle/
    mindle-kobo
    start.sh
    assets/
      Lora.ttf
      Mono.ttf
    licenses/
  nm/
    mindle
```

3. On a first installation, the following shell commands perform the same
   copy. Run them from the folder containing the verified ZIP. Replace the
   mount path on Linux. Confirm that the path is your reader before copying.

```sh
KOBO="/Volumes/KOBOeReader"
test -d "$KOBO/.kobo" && test -d "$KOBO/.adds/nm" &&
  unzip -n mindle-kobo.zip -d "$KOBO"
```

4. Eject safely and unplug. In the stock interface open **NickelMenu → Mindle**.
   If the entry is missing, restart the reader once. Enable Wi-Fi through
   the Kobo interface before connecting to a game.

### Install over SSH instead

This alternative requires an SSH server you already control on the Kobo,
with authenticated access to `/mnt/onboard` and NickelMenu already installed.
Use a trusted network and verify the host key. Keep the reader awake. With
KOReader you can use its SSH server and public-key authentication. If you need an SSH alias, put the following block in `~/.ssh/config` on
your computer. Replace the placeholders with your reader address, the SSH
port displayed by KOReader and the path to your existing private key.

```sshconfig
Host kobo
    HostName READER_IP
    Port SSH_PORT
    User root
    IdentityFile ~/.ssh/YOUR_KOBO_KEY
    IdentitiesOnly yes
```

Install only the matching public key using KOReader's SSH public key
instructions. Verify the host fingerprint on first connection.
Do not enable passwordless network access for this procedure.

Run the following from the folder containing the verified Kobo ZIP on your
computer. The first command checks the expected target and available space.
The transfer replaces matching Mindle files only. Back up an existing
installation first and close any running Mindle session.

```sh
ssh kobo 'test -d /mnt/onboard/.adds/nm && df -h /mnt/onboard'
stage=$(mktemp -d)
unzip -q mindle-kobo.zip -d "$stage" &&
  COPYFILE_DISABLE=1 tar -C "$stage" -cf - .adds/mindle .adds/nm/mindle |
  ssh kobo 'cd /mnt/onboard && tar -xf - && sync'
ssh kobo 'ls -l /mnt/onboard/.adds/mindle/mindle-kobo /mnt/onboard/.adds/nm/mindle'
```

Remove the temporary staging folder from your computer after verification.
Stop the SSH server when done. Exit KOReader and use **NickelMenu → Mindle**.
The launcher runs a temporary executable and writes diagnostics to
`.adds/mindle/last-run.log`.

## Kindle

The Kindle package is for readers **already configured** to run native
shell scriptlets. This requires a compatible modified device. Stock Kindle
firmware, including a stock Colorsoft, cannot open this application.
[Check the launcher requirements](https://kindlemodding.org/jailbreaking/whats-next/installing-homebrew.html)
for your existing environment first. The ZIP contains no firmware modifications
or unlocking tools. Physical Kindle operation has not been verified.

1. Verify that the reader supports Linux ARMv7 executables, touch input,
   an executable temporary directory and the scriptlet format. If any
   requirement is missing, use the desktop build.
2. Extract `mindle-kindle.zip` on your computer. Connect the reader by USB
   and open the user storage. If it uses MTP, use an MTP file manager.
3. Copy the entire `mindle/` directory to the top of user storage, next
   to `documents/`. Copy only `documents/Mindle.sh` into the existing
   `documents/` directory. Do not nest the extracted ZIP folder.
4. Check for `mindle/mindle-kindle`, `mindle/assets/Lora.ttf`,
   `mindle/assets/Mono.ttf` and `documents/Mindle.sh`. Keep the bundled
   license files. The launcher expects the user storage at `/mnt/us`.
5. Eject safely, disconnect, enable Wi-Fi and open **Mindle** from the
   library using the installed launcher. If the script appears as ordinary
   text, stop and check launcher support.
6. With an existing authorized device shell you can run
   `/bin/sh /mnt/us/documents/Mindle.sh` for a direct launch. Look in
   `mindle/last-run.log` if startup fails.

## macOS

Install the Xcode command line tools if needed and finish the installer.
With [Homebrew](https://brew.sh/) installed, run the following in the
repository root.

```sh
brew install pkg-config sdl2 python
make test
make run
```

The executable is `build/mindle`. Start it from the repository root so it
can find its fonts. No system-wide installation or reader tools are needed.

## Linux

Install the desktop dependencies on Ubuntu or Debian and run Mindle.

```sh
sudo apt-get update
sudo apt-get install -y build-essential pkg-config libsdl2-dev python3
make test
make run
```

Other distributions need a C11 compiler, POSIX threads, Make, Python 3,
pkg-config and SDL2 development headers. Confirm that `pkg-config --modversion sdl2`
works. Run `make run` in a graphical desktop session. The tests also work
without a graphical display.

## First connection and controls

1. Open **Enter server**. Type the hostname or IP address, one space and a
   decimal port from 1 to 65535. Use the details provided by your game.
   Do not include a URL scheme. Tap **123** for digits and **ABC+** for
   accented characters. The top row of the symbol layout contains digits.
2. Select **Connect**. Wait for the game prompt. To connect from a desktop
   shell you may instead run `./build/mindle --connect "HOST PORT"` with
   both placeholders replaced and the quotes retained.
3. Tap the input line, enter a command and select **Send**. **Delete** removes
   one character, **Clear** erases the draft and **Hide** closes the keyboard.
   **Shortcuts** toggles movement, look and inventory commands.
4. Use **Up**, **Down** and **Latest** to browse output. Use **Previous**
   and **Next** for command recall. **40 col** enlarges the text. **80 col**
   restores the wider view for maps.
5. **Disconnect** ends the connection. **Home → Change server** lets you
   select another host. **Exit** closes Mindle. Restarting forgets the host.
   Desktop controls also include Enter, Backspace, Page Up, Page Down, End,
   the mouse wheel and arrow keys for command recall. Escape hides the
   keyboard or exits.

**Telnet traffic is unencrypted.** Use a unique game password.
Tap **Private** before entering sensitive text. This masks one entry and
excludes it from local command history. The server can still echo data.
Telnet WILL ECHO also activates masking. Do not put passwords in host fields.

| Command | Effect |
| --- | --- |
| `/connect HOST PORT` | Switch to a server from the terminal |
| `/disconnect` | Close the active connection |
| `/reconnect` | Start a new connection to the last host in this session |
| `/clear` | Clear the displayed transcript |
| `/help` | Show command help |

The client stores 512 rows of 80 cells and up to 32 commands in memory.
It decodes UTF-8, strips ANSI CSI and OSC sequences, and supports Telnet
ECHO, SGA, NAWS and terminal type. TLS, MCCP, GMCP, MSDP and full VT
terminal control are outside the current protocol support. Wi-Fi and sleep
behavior are controlled by the reader.

## Updates and removal

- **Kobo** — Close Mindle, back up its folder and menu file, then replace
  those two paths with the new versions. The new menu file provides one
  entry. To uninstall, remove only `.adds/mindle/` and `.adds/nm/mindle`.
  Keep NickelMenu and all other entries. Restart if the menu has not refreshed.
- **Kindle** — Close Mindle, replace the application folder and scriptlet,
  or remove only `mindle/` and `documents/Mindle.sh` to uninstall.
- **Desktop** — Run `git pull --ff-only`, then `make test` and `make run`.
  To uninstall, remove the checkout after saving any personal changes.
  Nothing is installed system-wide by Make.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| No Kobo menu entry | Confirm the dot-prefixed folders are visible and the menu file has no extra extension. Check NickelMenu firmware support. |
| Reader exits immediately | Check the startup log, both font files, executable architecture and available temporary storage. |
| Touch is offset or unavailable | Use portrait orientation, close other reading apps and check the panel information in the log. Only one finger is supported. |
| Connection fails | Check Wi-Fi, hostname, port and whether the service accepts plain TCP/Telnet. A TLS-only service cannot be used. |
| Missing SDL headers | Install the development package and run `pkg-config --cflags --libs sdl2`. |
| Reader setup fails | Check connectivity to GitHub, PyPI and kernel.org. Rerun the setup script before `make package`. |

## Tests and coverage

`make test` runs SDL startup checks, input and layout tests and a local TCP
fixture. The fixture uses loopback and an ephemeral port. It verifies
negotiation, private input, commands, disconnect and reconnect without
contacting a game server.

Run `make coverage` with Clang, llvm-profdata and llvm-cov available. On
Ubuntu install `clang llvm`. On macOS the script uses Xcode's LLVM tools.
It writes the summary under `build/coverage/` and refreshes both checked-in
SVG badges. Commit updated badges with the corresponding source changes.
The GitHub Actions summary reports the measurements for each run.

Coverage is limited to the shared client, renderer, networking, protocol
and contact logic. It excludes vendor code, test sources, SDL event handling
and device-specific framebuffer and input adapters. Package tests check
the contents and both launch scripts using temporary directories and mock
executables. They do not replace hardware testing.

## Dependencies and support

- [FBInk](https://github.com/NiLuJe/FBInk) supplies reader display support.
  Check its GPLv3+ terms and the corresponding source requirements before
  redistributing binaries. The pinned dependency revision is in
  [setup-readers.sh](scripts/setup-readers.sh).
- [SDL2](https://github.com/libsdl-org/SDL) supplies desktop display and input.
- [stb_truetype](https://github.com/nothings/stb) includes its license in
  [the vendored header](vendor/stb_truetype.h).
- Lora and Roboto Mono include their [Lora](assets/OFL.txt) and
  [Roboto Mono](assets/Mono-OFL.txt) font licenses.

[Buy me a coffee](https://buymeacoffee.com/gfabrizio)
