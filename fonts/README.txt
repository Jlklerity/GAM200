Font files (.ttf or .otf) for the game, loaded by name with Font::Load("MyFont.ttf", size).
Every build copies this folder next to Game.exe, and build_web.bat packs it for the web build.
Only add fonts the team is allowed to ship, for example ones under the SIL Open Font License.
This file keeps the folder in git, so the build never finds it missing.
