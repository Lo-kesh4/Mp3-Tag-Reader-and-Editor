# MP3 Tag Reader and Editor

A lightweight command-line tool written in C that reads, updates, and extracts metadata embedded inside MP3 files.

This project started as a practical way to understand how music files store information beyond the audio itself. Instead of using an external library, it reads the binary **ID3v2.3** structure directly and modifies the file at the frame level.

## Why This Project Is Useful

Music files often contain metadata such as the title, artist, album, year, comment, and cover art. That information is stored inside the file, not in the filename.

This tool allows you to:

- inspect metadata from a terminal
- correct missing or incorrect tags
- extract embedded album artwork
- understand binary file formats through a real C project

## Features

- Reads and displays ID3v2.3 tags
- Supports title, artist, album, year, content, comment, and genre frames
- Updates existing metadata without replacing the audio data
- Extracts the embedded `APIC` frame as `album_cover.jpg`
- Validates command-line arguments and file extensions
- Reports unsupported ID3 versions and missing files clearly
- Uses low-level file operations and dynamic memory allocation

## Supported Tags

| Frame | Description | Edit option |
|---|---|---|
| TIT2 | Title | `-t` |
| TPE1 | Artist | `-a` |
| TALB | Album | `-A` |
| TYER | Year | `-y` |
| TCON | Content/genre | `-m` |
| COMM | Comment | `-c` |
| TPE2 | Album artist/genre area | `-g` |
| APIC | Attached picture/album art | `-i` |

## Getting Started

### Requirements

- A C compiler such as GCC or Clang
- Linux, macOS, or another POSIX-style environment
- An MP3 file containing an ID3v2.3 tag

### Compile

```bash
gcc -Wall -Wextra main.c ReadandEdit.c -o mp3tool
```

### View Metadata

```bash
./mp3tool -v sample.mp3
```

Example output:

```text
-------------------------------------------------------------
  MP3 Tag Reader (ID3v2.3) : sample.mp3
-------------------------------------------------------------
  Title    : Sunny Sunny - Yo Yo Honey Singh - [SongsPk.CC]
  Artist   : Yo Yo Honey Singh - [SongsPk.CC]
  Album    : lokeshsamala
  Year     : 2025
  Content  : kohilaMam
  Comment  : Downloaded From SongsPk.CC
  Genre    : (null)
  Image    : image/jpeg
-------------------------------------------------------------
```

### Edit a Tag

Use the appropriate option followed by the MP3 filename and the new value.

```bash
./mp3tool -t song.mp3 "New Title"
./mp3tool -a song.mp3 "New Artist"
./mp3tool -A song.mp3 "New Album"
./mp3tool -y song.mp3 "2026"
./mp3tool -c song.mp3 "New comment"
```

The program creates a temporary file, replaces the selected frame, and renames the temporary file back to the original MP3 filename.

### Extract Album Artwork

```bash
./mp3tool -i song.mp3
```

The artwork is written to:

```text
album_cover.jpg
```

### Help

```bash
./mp3tool --help
```

## Command Summary

```text
./mp3tool -v <file.mp3>                 View metadata
./mp3tool -t <file.mp3> <title>         Edit title
./mp3tool -a <file.mp3> <artist>        Edit artist
./mp3tool -A <file.mp3> <album>         Edit album
./mp3tool -y <file.mp3> <year>          Edit year
./mp3tool -m <file.mp3> <content>       Edit content
./mp3tool -c <file.mp3> <comment>       Edit comment
./mp3tool -g <file.mp3> <genre>         Edit genre
./mp3tool -i <file.mp3>                 Extract album cover
```

## How It Works

### 1. Validate the input

The program checks the number of arguments, recognized options, `.mp3` extension, file presence, and ID3 header.

### 2. Parse synchsafe integers

The size of an ID3 tag is encoded with four synchsafe bytes. Each byte uses only the lower seven bits.

```c
size = ((b[0] & 0x7F) << 21) |
       ((b[1] & 0x7F) << 14) |
       ((b[2] & 0x7F) << 7)  |
       (b[3] & 0x7F);
```

### 3. Read frames

After the 10-byte ID3 header, the program reads a four-character frame ID, a frame size, two flag bytes, and the frame payload.

### 4. Edit safely

For editing, the original MP3 is copied into `temp.mp3`. The selected frame is replaced while every other frame and the remaining audio data are preserved.

### 5. Extract artwork

The program locates the `APIC` frame, finds the image payload boundaries, and writes that payload as a JPEG file.

## Project Structure

```text
main.c            Entry point and main execution flow
mp3Reader.h       Core structures and status types
ReadandEdit.h     Function declarations
ReadandEdit.c     Argument validation, parsing, editing, and extraction
*.mp3             MP3 files used for testing
```

## Challenges and What I Learned

### Understanding binary file formats

MP3 metadata cannot be handled like ordinary text. Every section has a fixed binary layout, and reading beyond the wrong boundary can corrupt the result or expose unrelated bytes.

**What I learned:** Fixed-width data, file offsets, byte order, and careful pointer movement are more important than simply knowing C syntax.

### Working with synchsafe integers

The ID3 header stores tag and frame sizes in formats that do not use the highest bit of each byte.

**What I learned:** I practiced masking bytes, shifting values, and translating a format specification into working code.

### Rebuilding an MP3 while preserving it

Editing metadata could not be done by overwriting a fixed range because frames have different sizes. A smaller or larger replacement frame changes every following offset.

**What I learned:** I learned to copy a file frame by frame, build a temporary output, replace only the selected frame, and safely finish with file rename operations.

### Parsing different frame layouts

Text frames begin with an encoding byte, while comment frames include encoding, language, and description fields.

**What I learned:** A format parser must understand the structure of each frame instead of treating every frame as plain text.

### Memory management

The program allocates memory for tag data and image payloads. Allocations must be checked, and buffers must be released after use.

**What I learned:** I became more comfortable with `malloc`, bounds, cleanup paths, and avoiding code that silently continues after allocation failures.

### Handling real-world files

Real MP3 files are not guaranteed to contain all tags, and not every file follows the same structure exactly.

**What I learned:** Defensive programming matters. Missing frames, invalid headers, empty files, and unsupported versions need to be handled as normal cases rather than ignored.

## Current Limitations

- Supports ID3v2.3 only
- Does not currently support ID3v1 or ID3v2.4
- Editing adds or replaces a value only for an existing frame
- Artwork extraction assumes an embedded JPEG-compatible payload
- Tag values are mostly handled as ISO-8859-1 or plain text
- No graphical interface; the project runs from the terminal
- Editing should be tested on backups, especially for large or unusual MP3 files

## Possible Improvements

- Add ID3v2.4 and ID3v1 support
- Create missing tags instead of reporting that a frame was not found
- Improve support for UTF-16 and UTF-8 metadata
- Detect the image format and use an appropriate file extension
- Add automatic binary size validation
- Provide batch processing for multiple MP3 files
- Refactor extraction and editing code to improve error recovery

## Key Learning Outcome

The project shows how C can interact directly with complex binary formats. It combines command-line parsing, structures, pointers, dynamic memory, endianness concepts, file I/O, and low-level data manipulation in one practical application.
