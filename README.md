<p align="center">
  <a href="https://github.com/gfabrizio/mindle/actions/workflows/test.yml"><img src="https://github.com/gfabrizio/mindle/actions/workflows/test.yml/badge.svg?branch=main" alt="Tests"></a>
  <a href="docs/guide.md#tests-and-coverage"><img src="docs/lines.svg" alt="Core line coverage"></a>
  <a href="docs/guide.md#tests-and-coverage"><img src="docs/branches.svg" alt="Core branch coverage"></a>
  <a href="https://github.com/gfabrizio/mindle/releases"><img src="https://img.shields.io/github/downloads/gfabrizio/mindle/total" alt="Total GitHub release downloads"></a>
  <a href="https://buymeacoffee.com/gfabrizio"><img src="https://img.shields.io/badge/Buy%20Me%20a%20Coffee-FFDD00?logo=buymeacoffee&amp;logoColor=black" alt="Buy Me a Coffee"></a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/mindle-dark.svg">
    <img src="docs/mindle.svg" width="520" alt="Mindle — ASCII lettering with a medieval sword for the I">
  </picture>
</p>

<p align="center">
  <strong>Play text-based multiplayer games on your e-reader.</strong><br>
  Mindle connects directly to your MUD over Wi-Fi. No browser or companion app required.
</p>

## Download

| Platform | Latest download | What you need |
| --- | --- | --- |
| Kobo | [**Kobo ZIP**](https://github.com/gfabrizio/mindle/releases/latest/download/mindle-kobo.zip) | [NickelMenu](https://pgaskin.net/NickelMenu/) · Developed on the Libra H2O |
| Kindle | [**Kindle ZIP**](https://github.com/gfabrizio/mindle/releases/latest/download/mindle-kindle.zip) | Modified Kindle with ARMv7 and scriptlet support · Experimental |
| macOS & Linux | [**Source ZIP**](https://github.com/gfabrizio/mindle/releases/latest/download/mindle-source.zip) | SDL2 · [Build on macOS](docs/guide.md#macos) or [Linux](docs/guide.md#linux) |

[All releases and checksums](https://github.com/gfabrizio/mindle/releases) · [Device compatibility](docs/guide.md#choose-your-installation)

## Quick install

### Kobo

1. Install [NickelMenu](docs/guide.md#prepare-nickelmenu) if needed. Connect your Kobo by USB and tap **Connect**.
2. Unzip the Kobo download on your computer. Show hidden files to see `.adds` (⌘⇧. on macOS or Ctrl+H on Linux).
3. Copy the **folder** `.adds/mindle/` into the Kobo’s `.adds/` and the **file** `.adds/nm/mindle` into its existing `.adds/nm/`. Keep your other menu files.
4. Eject, turn on Wi-Fi and launch **NickelMenu → Mindle**.

### Kindle

**Stock Kindles cannot run Mindle.** This build is untested on physical Kindle hardware. [Check launcher support](docs/guide.md#kindle) before installing.

1. Unzip the Kindle download and connect the reader by USB.
2. Copy `mindle/` alongside `documents/`, then copy `Mindle.sh` from the ZIP’s `documents/` into the reader’s `documents/`.
3. Eject, turn on Wi-Fi and open **Mindle** from your library.

## Join a game

Tap **Enter server**, type your game’s `HOST PORT` with a space between them, then tap **Connect**.
Use **123** for digits. At the game prompt, type a command and tap **Send**.

<p align="center">
  <img src="docs/home.png" width="38%" alt="Mindle home screen with no server selected">
  <img src="docs/keyboard.png" width="38%" alt="Entering a host and port with the on-screen keyboard">
</p>

Mindle forgets the server when you exit. **Telnet is unencrypted.** Use a unique game password. Tap **Private** to hide your next entry and keep it out of command history.

[Full guide](docs/guide.md) · [SSH installation](docs/guide.md#install-over-ssh-instead) · [Controls](docs/guide.md#first-connection-and-controls) · [Updates](docs/guide.md#updates-and-removal) · [Troubleshooting](docs/guide.md#troubleshooting)
