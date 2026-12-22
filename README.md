# Lui — Cryptic crossword helper

Lui is a resizable Qt 6 Widgets application. The original terminal interface
remains in the source tree for reference and is excluded from the Qt build.

## Build and run

Use CMake 3.20+, a C++23 compiler, Qt 6.5+ Widgets and Qt Test.

```sh
make
./lui
```

- `make` or `make debug` builds in `build/Debug`.
- `make release` builds in `build/Release`.
- `make test` builds and runs the Debug Qt tests offscreen.
- `make clean` removes the build directories and generated links.

In VSCodium, open this folder with CMake Tools enabled. Choose a compiler
kit if prompted and press **F7** to build the active variant. The default
CMake build and Makefile update the same `lui` and `compile_commands.json`
links. The existing LLDB launch configuration uses that executable.

The executable reads the dictionaries and `lui.yaml` from the source
directory configured by CMake. Set `wordComplexityLevel` to 1, 2 or 3
and restart to change word lists.

## Solving a clue

Enter anagram letters in **Search** and press Return to move to **Found**.
Both fields convert lowercase letters to uppercase. Type known letters over
the dots. With Search filled in, Delete and Backspace restore dots and
a slash inserts a word separator without using a letter slot. For example,
try `LISTEN` with `S.....`. Leave Search empty for a pattern-only lookup.
In that mode a digit inserts that many dots, so `ice/5` becomes `ICE/.....`.
Press Return in Found or choose **Lookup** to confirm revealing answers.

**Jumble** arranges unused letters in a circle. Click again to reshuffle.
**Regular** extracts every second and third letter in both directions.
**Thesaurus** looks up synonyms. **Define** expands the current filtered
word list or defines the search word when there is no word list.
Double-click a result to read its definitions. The live filter accepts
regular expressions with `.` for a letter and `/` for a space.

**Save** keeps a numbered clue for this session. **New** clears the form,
**Load** retrieves a saved clue, and **Done** removes the current clue
from the session. Quitting discards the session. Hover over a button to
see its keyboard shortcut.
