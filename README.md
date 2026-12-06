# MP3 Tag Reader & Editor

[![C Build & Test](https://github.com/mahiS2405/mp3-tag-reader-editor/actions/workflows/ci.yml/badge.svg)](https://github.com/mahiS2405/mp3-tag-reader-editor/actions/workflows/ci.yml)

A console-based **ID3v2.3 MP3 Metadata Viewer and In-Place Editor** written in C (`C11`). Reads and updates `Title`, `Artist`, `Album`, `Year`, `Genre`, and `Composer` tags directly in binary `.mp3` files without shifting surrounding frames or disturbing audio data.

---

## Table of Contents

- [Project Overview](#project-overview)
- [Key Features](#key-features)
- [Demonstrations](#demonstrations)
- [Technology Stack](#technology-stack)
- [Project Architecture](#project-architecture)
- [Project Folder Structure](#project-folder-structure)
- [Installation and Setup](#installation-and-setup)
- [How to Run](#how-to-run)
- [Usage Guide](#usage-guide)
- [Working Methodology](#working-methodology)
- [Testing](#testing)
- [Future Improvements](#future-improvements)
- [Author](#author)
- [License](#license)

---

## Project Overview

**MP3 Tag Reader & Editor** inspects and modifies embedded ID3v2.3 metadata inside `.mp3` audio files using direct binary file I/O (`rb` / `rb+`). Instead of rewriting the entire MP3 file, edit mode records the exact byte offset and fixed disk size of each supported frame and writes the updated value in place (truncating oversized text or null-padding shorter text) so adjacent frames and audio streams remain untouched.

---

## Key Features

- **View Mode (`-v`)**: Parses ID3v2.3 headers and displays six metadata fields (`TIT2` Title, `TPE1` Artist, `TALB` Album, `TYER` Year, `TCON` Genre, `TCOM` Composer).
- **In-Place Edit Mode (`-e`)**:
  - Displays current tag values before editing.
  - Lets the user select one tag (`1–6`) and enter a replacement string.
  - Preserves exact on-disk frame size by truncating long values or null-padding short values, then reloads the file to verify the saved result.
- **ID3v2 Header & Frame Parsing**:
  - Verifies the `ID3` magic header and warns if the file uses a different ID3v2 minor/major revision than `ID3v2.3`.
  - Reads big-endian 4-byte frame sizes via `toFrameSize()` and safely skips unrelated frames (e.g., album art, comments).
- **CLI Input Validation**: Enforces exact 3-argument usage, valid `-v`/`-e` mode flags, and case-insensitive `.mp3` filename validation (`hasMp3Extension`).

---

## Demonstrations

A sample MP3 file ([test_song.mp3](test_song.mp3)) is included in the repository. No screenshot images or videos are included; below is actual terminal output from viewing `test_song.mp3`:

```text
$ ./mp3_tag_reader -v test_song.mp3
---------------- MP3 TAG DETAILS ----------------
1.Title      : something
2.Artist     : ok             
3.Album      : Evolve
4.Year       : 2020 
5.Genre      : Rock
6.Composer   : Dan Reynolds
```

---

## Technology Stack

| Category | Technology / Tool | Purpose |
| :--- | :--- | :--- |
| Language | C (`-std=c11`) | Binary ID3v2.3 parsing and in-place editing |
| Standard Libraries | `stdio.h`, `stdlib.h`, `string.h`, `ctype.h` | Binary file I/O, buffer allocation, string/case helpers |
| Metadata Standard | ID3v2.3 (`TIT2`, `TPE1`, `TALB`, `TYER`, `TCON`, `TCOM`) | MP3 tag frame parsing and updates |
| Compiler & Build | GCC (`gcc`) & GNU Make (`Makefile`) | Building and test automation |
| CI & Testing | GitHub Actions, C `assert.h`, POSIX `sh` | Unit, CLI integration, and CI verification |

---

## Project Architecture

1. **CLI Entry Point (`main.c`)**: Validates arguments via `parseArgs()` and `hasMp3Extension()`, then runs either `runViewMode()` or `runEditMode()`.
2. **Tag Reader (`view.h`, `view.c`)**: Opens the `.mp3` file in `"rb"` mode, verifies the `ID3` header (`hasID3Tag`), walks 10-byte frame headers (`readChunk`), extracts frame strings (`readChunkValue`), and prints `SongInfo`.
3. **In-Place Tag Editor (`edit.h`, `edit.c`)**: Scans the file once (`findFrameSlots`) to record `dataOffset` and `size` for each editable frame in `SlotTable`, then overwrites the chosen frame in `"rb+"` mode via `writeFrameSlot()`.

```mermaid
flowchart TD
    A["CLI: ./mp3_tag_reader -v|-e song.mp3"] --> B["parseArgs() & hasMp3Extension()"]
    B -- "-v (View)" --> C["loadSongInfo() -> readChunk() loop"]
    C --> D["printSongInfo()"]
    B -- "-e (Edit)" --> E["findFrameSlots() -> SlotTable"]
    E --> F["Select Tag (1-6) & Enter New Value"]
    F --> G["writeFrameSlot() (rb+, truncate/null-pad in place)"]
    G --> H["Reload with loadSongInfo() & verify"]
```

---

## Project Folder Structure

```text
mp3_tagling/
├── main.c                    # Entry point, view/edit workflows, CLI validation
├── view.h                    # ChunkHeader, SongInfo structs & reader prototypes
├── view.c                    # ID3v2.3 header/frame parser and console printer
├── edit.h                    # FrameSlot, SlotTable structs & editor prototypes
├── edit.c                    # Frame slot scanner and in-place binary writer
├── test_song.mp3             # Sample ID3v2.3 MP3 file for testing
├── Makefile                  # Build, test, and clean automation
├── tests/
│   ├── test_mp3_tagger.c     # Unit tests for arg parsing, big-endian size, view & edit
│   └── test_cli.sh           # CLI integration tests (-v, -e, error exit codes)
├── .github/
│   └── workflows/
│       └── ci.yml            # GitHub Actions CI workflow (build & test on Ubuntu)
├── .gitignore                # Excludes binaries, object files, and editor/OS artifacts
├── LICENSE                   # MIT License
└── README.md                 # Project documentation
```

---

## Installation and Setup

### Prerequisites

- **C Compiler**: `gcc` (tested with GCC 13.3.0 on Linux / WSL)
- **Build Tool**: GNU `make` (optional; can compile directly with `gcc`)

### Setup

1. Clone the repository:

   ```bash
   git clone https://github.com/mahiS2405/mp3-tag-reader-editor.git
   cd mp3-tag-reader-editor
   ```

2. Build the executable:

   ```bash
   make
   ```

   Or compile manually without `make`:

   ```bash
   gcc -Wall -Wextra -std=c11 main.c view.c edit.c -o mp3_tag_reader
   ```

---

## How to Run

### View Tags (`-v`)

```bash
./mp3_tag_reader -v test_song.mp3
```

### Edit a Tag (`-e`)

```bash
./mp3_tag_reader -e test_song.mp3
```

---

## Usage Guide

1. Run `-v <file.mp3>` to inspect existing ID3v2.3 tags.
2. Run `-e <file.mp3>` to edit a tag:
   - Choose `1`–`6` (`Title`, `Artist`, `Album`, `Year`, `Genre`, or `Composer`).
   - Enter the new text value (values longer than the existing frame slot are truncated; shorter values are null-padded).
   - Confirm the updated tag table printed after reloading the file.

> **Note:** Only frames that already exist in the MP3's ID3v2.3 tag can be edited in place.

---

## Working Methodology

1. **Header Check**: `hasID3Tag()` reads the first 5 bytes to confirm the `"ID3"` signature and checks the version byte (`3` for ID3v2.3).
2. **Frame Walking**: After skipping the 10-byte `ID3_HEADER_SIZE`, `readChunk()` reads each 10-byte frame header (`4B` Frame ID + `4B` big-endian size + `2B` flags).
3. **Text Decoding**: `readChunkValue()` reads up to `BUF_SIZE - 1` bytes, strips a leading `0x00`/`0x01` encoding byte if present, and skips any unread frame bytes.
4. **In-Place Write**: `writeFrameSlot()` allocates `slot->size` bytes, writes `0x00` (ISO-8859-1) followed by the replacement string and trailing `'\0'` padding, seeks to `slot->dataOffset`, and overwrites the frame in `"rb+"` mode.

---

## Testing

Run the automated unit and CLI integration test suite using:

```bash
make test
```

What `make test` executes:
- **Unit Tests (`tests/test_mp3_tagger.c`)**: Verifies `parseArgs`, `hasMp3Extension`, `toFrameSize`, `loadSongInfo`, `findFrameSlots`, and `writeFrameSlot` on a temporary copy of `test_song.mp3`.
- **CLI Integration Tests (`tests/test_cli.sh`)**: Runs `./mp3_tag_reader` in a temporary directory to verify `-v`, `-e`, and non-zero exit codes on invalid inputs.

To clean build artifacts:

```bash
make clean
```

---

## Future Improvements

- Support creating missing ID3v2.3 frames or resizing frames dynamically by rewriting the tag header and padding.
- Support UTF-16 (`0x01`) text decoding/encoding in addition to ISO-8859-1 (`0x00`).
- Support synchsafe ID3v2.4 tag sizes (`toFrameSize` currently assumes standard 32-bit ID3v2.3 big-endian sizes).

---

## Author

**Mahesh Sindam**

---

## License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE) file for details.
