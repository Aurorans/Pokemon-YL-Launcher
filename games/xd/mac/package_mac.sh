#!/bin/bash
# Makes the Mac player folder and zip from a finished build (docs/MAC.md, "Packaging"). Runs on a Mac only.
# NEVER RUN BY ITS AUTHOR (no Mac): GitHub's Mac machines are the only place it runs so far.
#
#   games/xd/mac/package_mac.sh [build bin folder] [output folder]
#   defaults: build/mac/mac-release/bin   dist
#
# Result:  <out>/Pokemon XD PC <version> - Mac (test)/Pokemon XD.app + Read me.txt
#          <out>/Pokemon XD PC <version> - Mac (test).zip  = Pokemon XD.app ALONE at the top (0.4.2 launchers update from
#          that shape only; the Read me is inside the app too)
# The app holds the launcher (xd_launcher: the app's main program, what a double-click starts), the game program
# (xd, started by the launcher; x86_64, both run through Rosetta 2 on Apple silicon), the libraries they load and
# the licences. No game data: the player picks his own disc image in the launcher.
# The game stays startable without the launcher (tests, scripts): Contents/MacOS/xd, or the launcher with
# XD_NO_LAUNCHER=1 (docs/MAC.md, "Launcher on the Mac"). A build without xd_launcher gives the old app, whose main
# program is xd (the log says so).
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
BIN="${1:-$ROOT/build/mac/mac-release/bin}"
OUT="${2:-$ROOT/dist}"
VERSION="$(sed -n 's/^project(xd_port VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
[ -n "$VERSION" ] || { echo "package_mac.sh: no version in CMakeLists.txt"; exit 1; }
[ -x "$BIN/xd" ] || { echo "package_mac.sh: $BIN/xd is missing (build first: ./build_mac.sh)"; exit 1; }
NAME="Pokemon XD PC $VERSION - Mac (test)"
DEST="$OUT/$NAME"
APP="$DEST/Pokemon XD.app"
rm -rf "$DEST" "$OUT/$NAME.zip"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources/licenses"

cp "$BIN/xd" "$APP/Contents/MacOS/xd"
MAIN=xd
if [ -x "$BIN/xd_launcher" ]; then
  cp "$BIN/xd_launcher" "$APP/Contents/MacOS/xd_launcher"
  MAIN=xd_launcher
  echo "  launcher: included, the app's main program"
else
  echo "  launcher: NOT included ($BIN/xd_launcher is missing): the app starts the game directly, as before"
fi
# The HD texture maker (docs/HD_TEXTURES.md): a second program next to the game, because the launcher's "Make HD textures" button
# looks for <program folder>/xd_hd_make (the program folder is Contents/MacOS). Signed on its own below, (xd_launcher, the main program, with the app).
if [ -x "$BIN/xd_hd_make" ]; then
  cp "$BIN/xd_hd_make" "$APP/Contents/MacOS/xd_hd_make"
  echo "  xd_hd_make: included (HD texture maker)"
else
  echo "  xd_hd_make: NOT included ($BIN/xd_hd_make is missing): the Make HD textures button will say the maker is not there"
fi
# The program that runs a mod's make script (docs/modding/building-from-the-disc.md): next to the game; mods can't bring programs.
if [ -x "$BIN/mod_make_script" ]; then
  cp "$BIN/mod_make_script" "$APP/Contents/MacOS/mod_make_script"
  echo "  mod_make_script: included (runs mods' make scripts)"
else
  echo "  mod_make_script: NOT included ($BIN/mod_make_script is missing): mods that build pieces from the disc will say the program is not there"
fi
sed -e "s/@VERSION@/$VERSION/g" -e "s/@MAIN@/$MAIN/g" "$HERE/Info.plist.in" > "$APP/Contents/Info.plist"
# The app's picture (original art, games/xd/resources/xd_icon.png): sips and iconutil are Apple's own tools.
# Best effort: without the picture the app just shows the system's plain icon.
ICON_PNG="$ROOT/games/xd/resources/xd_icon.png"
if [ -f "$ICON_PNG" ] && command -v sips >/dev/null 2>&1 && command -v iconutil >/dev/null 2>&1; then
  ICONSET="$OUT/.AppIcon.iconset"
  rm -rf "$ICONSET"; mkdir -p "$ICONSET"
  for sz in 16 32 64 128 256; do
    sips -z $sz $sz "$ICON_PNG" --out "$ICONSET/icon_${sz}x${sz}.png" >/dev/null 2>&1 || true
  done
  # (the 256 picture is the largest we have: it also serves as the 128 @2x and the 16/32 @2x of the smaller ones)
  cp "$ICONSET/icon_32x32.png" "$ICONSET/icon_16x16@2x.png" 2>/dev/null || true
  cp "$ICONSET/icon_64x64.png" "$ICONSET/icon_32x32@2x.png" 2>/dev/null || true
  cp "$ICONSET/icon_256x256.png" "$ICONSET/icon_128x128@2x.png" 2>/dev/null || true
  rm -f "$ICONSET/icon_64x64.png"
  if iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/AppIcon.icns" 2>&1; then
    echo "  icon: AppIcon.icns made"
  else
    echo "  icon: iconutil failed (the app has the plain icon)"
  fi
  rm -rf "$ICONSET"
else
  echo "  icon: not made (xd_icon.png, sips or iconutil missing)"
fi

# Where things go inside the app (run 9 on GitHub's Mac, 2026-11-11: signing failed with everything in
# Contents/MacOS. Apple's rule: that folder holds programs only; anything else there is taken for code that
# must carry a signature of its own, and a folder there is refused):
#   Contents/MacOS/xd            the program
#   Contents/Frameworks/*.dylib  the libraries it loads
#   Contents/Resources/...       data files (shader list, fonts, version.txt), with a link to each in
#                                Contents/MacOS, because the program looks for them next to itself
FW="$APP/Contents/Frameworks"
mkdir -p "$FW"
BUILD_ROOT="$(cd "$BIN/.." && pwd)"
TODO="$OUT/.package_mac_todo"

# Every library the program loads that is not the system's, and every such library those load in turn: copied
# into Frameworks, and each user told to look there. Looked for at the path named, in the build's bin folder,
# then anywhere in the build.
find_library() { # <name as its user spells it>: prints the file
  base="$(basename "$1")"
  if [ -f "$1" ]; then echo "$1"; return; fi
  if [ -f "$BIN/$base" ]; then echo "$BIN/$base"; return; fi
  find "$BUILD_ROOT" -name "$base" -not -path "*/dist/*" 2>/dev/null | head -n 1
}
needs_of() { otool -L "$1" | tail -n +2 | awk '{print $1}'; }
bundle_needs() { # <file inside the app> <the prefix its libraries get>
  user="$1"
  prefix="$2"
  needs_of "$user" > "$TODO.needs"
  while read -r lib; do
    case "$lib" in /usr/lib/*|/System/*|@executable_path/*|@loader_path/*) continue ;; esac
    base="$(basename "$lib")"
    if [ "$base" = "$(basename "$user")" ]; then continue; fi # (a library's own name)
    if [ ! -f "$FW/$base" ]; then
      src="$(find_library "$lib")"
      if [ -z "$src" ]; then echo "package_mac.sh: library $lib (needed by $(basename "$user")) not found"; exit 1; fi
      cp -L "$src" "$FW/$base"
      chmod u+w "$FW/$base"
      install_name_tool -id "@executable_path/../Frameworks/$base" "$FW/$base" 2>&1 || true
      echo "  library: $base  (from $src, for $(basename "$user"))"
      echo "$base" >> "$TODO"
    fi
    install_name_tool -change "$lib" "$prefix/$base" "$user" 2>&1
  done < "$TODO.needs"
}
: > "$TODO"
bundle_needs "$APP/Contents/MacOS/xd" "@executable_path/../Frameworks"
if [ -f "$APP/Contents/MacOS/xd_launcher" ]; then
  bundle_needs "$APP/Contents/MacOS/xd_launcher" "@executable_path/../Frameworks"
fi
if [ -f "$APP/Contents/MacOS/xd_hd_make" ]; then
  bundle_needs "$APP/Contents/MacOS/xd_hd_make" "@executable_path/../Frameworks"
fi
if [ -f "$APP/Contents/MacOS/mod_make_script" ]; then
  bundle_needs "$APP/Contents/MacOS/mod_make_script" "@executable_path/../Frameworks"
fi
# The Battle Revolution converter (since 0.4.1 the C++ program, engine/formats/pbr): Contents/Resources/pbr_models/
# pbr_models, so its libraries are two folders up from it (the launcher runs it by its real path).
if [ -x "$BIN/pbr_models" ]; then
  mkdir -p "$APP/Contents/Resources/pbr_models"
  cp "$BIN/pbr_models" "$APP/Contents/Resources/pbr_models/pbr_models"
  cp "$ROOT/tools/pbr_convert/pbr_changes.json" "$APP/Contents/Resources/pbr_models/pbr_changes.json"   # what each converter version changed (the launcher's short update)
  bundle_needs "$APP/Contents/Resources/pbr_models/pbr_models" "@executable_path/../../Frameworks"
  # beside it: the Colosseum characters converter (engine/formats/colo, docs/COLOSSEUM_MODELS.md)
  if [ -x "$BIN/colo_models" ]; then
    cp "$BIN/colo_models" "$APP/Contents/Resources/pbr_models/colo_models"
    bundle_needs "$APP/Contents/Resources/pbr_models/colo_models" "@executable_path/../../Frameworks"
  fi
  # and xd_data_mods (usum_models' Gen 5-7 build reads XD's move / TM tables through it)
  if [ -x "$BIN/xd_data_mods" ]; then
    cp "$BIN/xd_data_mods" "$APP/Contents/Resources/pbr_models/xd_data_mods"
    bundle_needs "$APP/Contents/Resources/pbr_models/xd_data_mods" "@executable_path/../../Frameworks"
  fi
fi
# The language pack maker (docs/LANGUAGES.md), the same way: Contents/Resources/xd_languages/xd_languages (UNTESTED on a Mac)
if [ -x "$BIN/xd_languages" ]; then
  mkdir -p "$APP/Contents/Resources/xd_languages"
  cp "$BIN/xd_languages" "$APP/Contents/Resources/xd_languages/xd_languages"
  bundle_needs "$APP/Contents/Resources/xd_languages/xd_languages" "@executable_path/../../Frameworks"
fi
# (libraries of libraries: the list grows while it is worked through)
DONE=0
while [ "$DONE" -lt "$(wc -l < "$TODO" | tr -d ' ')" ]; do
  DONE=$((DONE + 1))
  bundle_needs "$FW/$(sed -n "${DONE}p" "$TODO")" "@loader_path"
done
rm -f "$TODO" "$TODO.needs"
# Nothing may still point into a package manager's folders (a player's Mac has none).
LEFT=0
for f in "$APP/Contents/MacOS/xd" "$APP/Contents/MacOS/xd_launcher" "$APP/Contents/MacOS/xd_hd_make" "$APP/Contents/MacOS/mod_make_script" "$APP/Contents/Resources/pbr_models/pbr_models" "$APP/Contents/Resources/pbr_models/colo_models" "$APP/Contents/Resources/pbr_models/xd_data_mods" "$APP/Contents/Resources/xd_languages/xd_languages" "$FW"/*.dylib; do
  [ -f "$f" ] || continue
  echo "  $(basename "$f") asks for:"
  needs_of "$f" | sed 's/^/      /'
  if needs_of "$f" | grep -q -E "^(/usr/local|/opt/|@rpath)"; then
    echo "package_mac.sh: $(basename "$f") still asks for a library outside the app and the system"
    LEFT=1
  fi
done
[ "$LEFT" = 0 ] || exit 1

# Files the build puts next to the program and the programs read at run time (the shipped shader list, fonts: the
# launcher's own Inter font files are in the build's fonts folder too, from the xd_launcher target).
for f in initial_pipeline_cache.db; do
  if [ -f "$BIN/$f" ]; then
    cp "$BIN/$f" "$APP/Contents/Resources/$f"
    ln -s "../Resources/$f" "$APP/Contents/MacOS/$f"
  fi
done
if [ -d "$BIN/fonts" ]; then
  cp -R "$BIN/fonts" "$APP/Contents/Resources/fonts"
  ln -s "../Resources/fonts" "$APP/Contents/MacOS/fonts"
  # 0.6.0: the Japanese launcher text needs Noto Sans JP (a subset); a log line the workflow checks
  if [ -f "$APP/Contents/Resources/fonts/NotoSansJP-Regular-subset.ttf" ]; then
    echo "  fonts: Noto Sans JP subset included ($(wc -c < "$APP/Contents/Resources/fonts/NotoSansJP-Regular-subset.ttf" | tr -d ' ') bytes), licence $([ -f "$APP/Contents/Resources/fonts/OFL-NotoSansJP.txt" ] && echo included || echo MISSING)"
  else
    echo "  fonts: Noto Sans JP subset NOT included (the launcher's Japanese text would show blanks)"
  fi
else
  echo "  fonts: NOT included ($BIN/fonts is not there)"
fi
if [ -x "$APP/Contents/Resources/xd_languages/xd_languages" ]; then
  ln -s "../Resources/xd_languages" "$APP/Contents/MacOS/xd_languages"
  echo "  xd_languages: included (the language pack maker, from $BIN)"
fi
# The Battle Revolution models helper: the C++ program built with the game (Contents/Resources/pbr_models, copied above); the launcher's Extra
# assets page looks for <program folder>/pbr_models/pbr_models, and the program folder is Contents/MacOS. Same rule as the fonts: the files
# live in Resources, Contents/MacOS gets a link (a real folder there is refused by the signing). Since 0.7.4 there is no frozen Python one.
if [ -x "$APP/Contents/Resources/pbr_models/pbr_models" ]; then
  ln -s "../Resources/pbr_models" "$APP/Contents/MacOS/pbr_models"
  echo "  pbr_models: included (the C++ converter, from $BIN)"
else
  echo "  pbr_models: NOT included ($BIN/pbr_models is not there)"
fi
# The Ultra Sun / Ultra Moon converter (docs/N3DS_CONVERTER_CPP.md; the only one since 0.7.4: no Python at all) with the number lists it reads.
# It runs from Contents/Resources/usum_models (the launcher resolves the link) and needs only the system's libraries.
if [ -x "$BIN/usum_models_cpp" ]; then
  mkdir -p "$APP/Contents/Resources/usum_models"
  [ -e "$APP/Contents/MacOS/usum_models" ] || ln -s "../Resources/usum_models" "$APP/Contents/MacOS/usum_models"
  cp "$BIN/usum_models_cpp" "$APP/Contents/Resources/usum_models/usum_models_cpp"
  chmod +x "$APP/Contents/Resources/usum_models/usum_models_cpp"
  for f in usum_gen4_plan.json gen57_forms.json gen57_model_numbers.json gen57_cry_waves.json gen57_speed_numbers.json usum_dex_map.json gen57_tables.json gen4_tables.json usum_changes.json; do
    cp "$ROOT/tools/n3ds/$f" "$APP/Contents/Resources/usum_models/$f"
  done
  echo "  usum_models_cpp: included (the C++ converter)"
else
  echo "  usum_models_cpp: NOT included ($BIN/usum_models_cpp is not there)"
fi
# Every helper program must stay runnable (PyInstaller's and ours): a lost execute bit shows as "Permission denied" in the launcher.
for helper in pbr_models usum_models xd_languages; do
  if [ -d "$APP/Contents/Resources/$helper" ]; then
    find "$APP/Contents/Resources/$helper" -type f | while read -r f; do
      if file -b "$f" | grep -q "Mach-O.*executable"; then chmod +x "$f"; fi
    done
  fi
done
echo "$VERSION" > "$APP/Contents/Resources/version.txt"
ln -s "../Resources/version.txt" "$APP/Contents/MacOS/version.txt"
# The first tester's report script (checks this Mac and the program, starts the game once without a disc, writes one
# text file to send back): next to the Read me and inside the app.
cp "$HERE/first_run_report.sh" "$APP/Contents/Resources/first_run_report.sh"
cp "$HERE/first_run_report.sh" "$DEST/first_run_report.sh"
chmod +x "$APP/Contents/Resources/first_run_report.sh" "$DEST/first_run_report.sh"

# Licences of what is inside (the same texts the Windows package carries).
for f in "$ROOT/LICENSE" "$ROOT/third_party/aurora/LICENSE" "$ROOT/third_party/SDL/LICENSE.txt" \
         "$ROOT/third_party/borealis/LICENSE" "$ROOT/third_party/monocypher/LICENCE.md" "$ROOT/third_party/libusb/COPYING"; do
  if [ -f "$f" ]; then cp "$f" "$APP/Contents/Resources/licenses/$(basename "$(dirname "$f")")-$(basename "$f")"; fi
done

sed -e "/^=== SHARED TEXT /d" -e "s/@VERSION@/$VERSION/g" "$HERE/Read me (Mac).txt" > "$DEST/Read me.txt"
# 0.5.0: the download's zip holds ONLY the app at its top (below), because a 0.4.2 launcher installs a Mac update file
# only in that shape (an app and nothing beside it). So the Read me also lives inside the app (Show Package Contents >
# Contents > Resources); the copy beside the app stays in the folder for CI and for people who build it themselves.
cp "$DEST/Read me.txt" "$APP/Contents/Resources/Read me.txt"
# The Randomizer guide (docs/RANDOMIZER_GUIDE.txt, made from the .md by tools/readme_text.py --write-guide): beside the Read me, inside the
# app, and linked in Contents/MacOS where the launcher's "Randomizer guide" button looks (next to the program, like the fonts).
cp "$ROOT/docs/RANDOMIZER_GUIDE.txt" "$DEST/Randomizer guide.txt"
cp "$ROOT/docs/RANDOMIZER_GUIDE.txt" "$APP/Contents/Resources/Randomizer guide.txt"
ln -s "../Resources/Randomizer guide.txt" "$APP/Contents/MacOS/Randomizer guide.txt"
# The Stream overlay guide (docs/STREAM_OVERLAY_GUIDE.txt), the same three places: the launcher's "How to use it in OBS" button looks next to the program.
cp "$ROOT/docs/STREAM_OVERLAY_GUIDE.txt" "$DEST/Stream overlay guide.txt"
cp "$ROOT/docs/STREAM_OVERLAY_GUIDE.txt" "$APP/Contents/Resources/Stream overlay guide.txt"
ln -s "../Resources/Stream overlay guide.txt" "$APP/Contents/MacOS/Stream overlay guide.txt"
# RecompLauncher (recomplauncher.com) reads this first from the download; the zip holds only the app (above), so it
# goes inside the app (their note, 2026-11-14: "inside the app/AppImage"), with a copy beside it in the folder.
cp "$ROOT/recomplauncher.json" "$APP/Contents/Resources/recomplauncher.json"
# The Stream overlay guide must be up to date with its .md (made by tools/stream_overlay/make_guide.py --write); copied and linked above.
python3 "$ROOT/tools/stream_overlay/make_guide.py" --check >/dev/null || { echo "package_mac.sh: docs/STREAM_OVERLAY_GUIDE.txt is out of date (python3 tools/stream_overlay/make_guide.py --write)"; exit 1; }
cp "$ROOT/recomplauncher.json" "$DEST/recomplauncher.json"

# The optional mods (Safari Zone, Hero looks, Lead follows) are NOT in the app, the zip or updates: separate downloads (tools/package_mod_downloads.py).

# No game data may be inside (the same rule as every package of the port).
if find "$DEST" \( -iname "*.iso" -o -iname "*.gcm" -o -iname "*.rvz" -o -iname "*.dol" -o -iname "*.gci" -o -iname "*.fsys" \) | grep -q .; then
  echo "package_mac.sh: game data found in the package"; exit 1
fi

# Signed "ad hoc" (no developer account, no cost): it does not make the app trusted, but a changed program file
# with no signature at all is refused outright on some systems.
# Inside out, each library first and the app last, without --deep (Apple, "Creating distribution-signed code for
# macOS": "Don't pass the --deep option to codesign when you sign code"). install_name_tool above changed the
# program and the libraries after the linker signed them, so --force replaces those signatures.
SIGNED=1
sign() { # <file or app>: codesign's own words go into the log
  echo "  signing: ${1#"$DEST"/}"
  if ! codesign --force --sign - "$1" 2>&1; then
    SIGNED=0
    echo "  SIGNING FAILED: ${1#"$DEST"/}"
  fi
}
for lib in "$FW"/*.dylib; do
  [ -f "$lib" ] || continue
  sign "$lib"
done
# The helper's own programs and libraries (PyInstaller's; they were changed by being copied and its libnod is ours):
# each one ad hoc, as the libraries above. Their failure does not fail the app's signature.
# (0.7.0: the frozen Ultra Sun / Ultra Moon converter and the language pack maker too: before, only pbr_models was signed.)
for helper in pbr_models usum_models xd_languages; do
  if [ -d "$APP/Contents/Resources/$helper" ]; then
    find "$APP/Contents/Resources/$helper" -type f | while read -r f; do
      if file -b "$f" | grep -q "Mach-O"; then codesign --force --sign - "$f" 2>&1 || echo "  (could not sign ${f#"$DEST"/})"; fi
    done
    echo "  signed the programs inside Resources/$helper"
  fi
done
# (the programs in Contents/MacOS: xd_launcher is the app's main program: codesign treats it as the whole bundle and
# looks at every other file in it, so signed on its own it fails ("code object is not signed at all, in subcomponent
# xd_hd_make") while a helper is still unsigned. Inside out: the helpers first, each ad hoc by itself so it carries a
# signature of its own; the main program is signed with the app, last)
for prog in xd_hd_make mod_make_script xd; do
  if [ -f "$APP/Contents/MacOS/$prog" ]; then sign "$APP/Contents/MacOS/$prog"; fi
done
sign "$APP"
[ "$SIGNED" = 1 ] || echo "package_mac.sh: ad hoc signing failed (the app is unsigned or half signed)"
echo "  checking the signature:"
codesign --verify --strict --verbose=4 "$APP" 2>&1 || echo "package_mac.sh: the app's signature does NOT verify"
echo "  the app's files:"
(cd "$DEST" && find "Pokemon XD.app" | sed 's/^/    /')

(cd "$DEST" && ditto -c -k --norsrc --keepParent "Pokemon XD.app" "$OUT/$NAME.zip")
echo "package_mac.sh: $OUT/$NAME.zip"
