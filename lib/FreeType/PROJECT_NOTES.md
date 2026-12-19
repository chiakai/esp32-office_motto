# FreeType 2.13.3 integration

Upstream tag VER-2-13-3; archive SHA-256 in dependencies.lock.json.
Original source and licenses in src/, include/, docs/.
Project modifications: include/freetype/config/ftmodule.h registers only
TrueType, SFNT, psnames and smooth; ftoption.h disables LZW and zlib.
scripts/configure_freetype.py reproduces these changes after fetching.
library.json compiles the selected C translation units with FT2_BUILD_LIBRARY.
No full TTF RAM copy, glyph cache or external compression dependency.
This software is based in part on the work of the FreeType Team.
See docs/FTL.TXT and docs/LICENSE.TXT; redistribution uses the FTL option.
