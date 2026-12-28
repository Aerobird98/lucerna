# Building

For whoever builds the `lucerna` program: on a desktop, for Android, with no window, and what a release holds.
Running what is built is in [The lucerna command](cli.md), and the tests and the source tree are in [Inside Lucerna](internals.md).

You need CMake 3.24 or newer and a C++20 compiler.
SDL3 (3.4 or newer) is used from the system when CMake finds it.
Otherwise it is downloaded and built (on Linux SDL needs [its build dependencies](https://wiki.libsdl.org/SDL3/README-linux#build-dependencies)).

```
git clone --recurse-submodules https://github.com/Aerobird98/lucerna
cd lucerna
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
build/lucerna games/avernus/main.nox
```

On Windows with MSYS2 (UCRT64), install `mingw-w64-ucrt-x86_64-gcc`, `mingw-w64-ucrt-x86_64-cmake`, `mingw-w64-ucrt-x86_64-ninja`, and `mingw-w64-ucrt-x86_64-sdl3`, then build with `cmake -B build -G Ninja`.

`cmake -B build -DLUCERNA_BUILD_APP=OFF` builds the core and the scripts without the window and SDL.
That is all the core's tests need.

## Android

`android/` is SDL's Android project, set up to build the engine with the `CMakeLists.txt` here.
The app is either the engine by itself, which shows [the games it has](package.md#the-games-there-are) and opens `.lucerna` files, or one game, built from a [package](package.md).
With the Android SDK, the NDK it names and Gradle:

```
cd android
gradle assembleRelease                                   # the engine by itself
gradle assembleRelease -Ppackage=../avernus.lucerna      # the game of a package
adb install app/build/outputs/apk/release/app-release.apk
```

The two are separate apps (`io.github.aerobird98.lucerna`, and `io.github.aerobird98.` followed by the package's name), so one phone can hold both.

`-Pabi=x86_64` builds for one processor only (the emulator's).
`-Pdebuggable` lets adb read the app's files, for a test on the emulator (see [proofs](proofs.md#played-by-chance)).

CI builds both on every push.
Each master build puts them into the [latest](https://github.com/Aerobird98/lucerna/releases/tag/latest) prerelease as `lucerna-android.apk` and `avernus-android.apk`, which a phone can download directly.
Allow installing from that source when asked.

A phone installs a build over the one it has only if both have the same key and the version is not older.
The saves stay then; uninstalling the app deletes them.
Gradle signs with the key in the file `LUCERNA_KEYSTORE` names, opened with `LUCERNA_KEYSTORE_PASSWORD`; without them it takes the debug key of the computer.

What is built without the key is a trial: an app of its own (`.trial` ends its id, "Trial" begins its name).
A phone holds it beside the released one, whose saves it leaves alone.
CI has the key from two secrets of the repository, and uses it only for what master and tags release:

| Secret | What it holds |
|---|---|
| `ANDROID_KEYSTORE` | the key file as text: `base64 -w0 lucerna.p12` |
| `ANDROID_KEYSTORE_PASSWORD` | its password |

The key is made once, and a copy of it is kept outside the repository, for nothing can replace a lost one:

```
keytool -genkeypair -keystore lucerna.p12 -storetype PKCS12 -alias lucerna -keyalg RSA -keysize 4096 -validity 36500 -dname CN=Lucerna
```

On the phone:

- The game follows the phone: landscape or portrait.
- A tap is a left click, a long press is a hold, and the back button is escape.
- The grid is scaled by whole steps to fit the screen, clear of its rounded corners and the camera.
- The game's files come from the package (the engine reads them through SDL), and its saved games go to the app's own folder.

## With no window

`-DLUCERNA_TEXT_ONLY=ON` builds the program with no SDL in it.
Nothing is looked for or downloaded, and the program asks the system only for its C library.
It opens no window and plays no sound.
What it does is all that needs neither: a game [in words](tools.md#a-game-in-words) (`lucerna GAME --text`), `check`, `--test`, `pack` and `fuse`.
Asked for a game in its window, it says that it has none.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DLUCERNA_TEXT_ONLY=ON
cmake --build build --target lucerna
./build/lucerna games/avernus --text
```

A game's files are kept where the program with a window keeps them, so a game begun in one goes on in the other.
The tests of such a build (`ctest`) are those that need no window.

## In Termux

On the phone itself, in [Termux](https://termux.dev), the same `CMakeLists.txt` builds the program `lucerna` as on a desktop, not the app.
The app is what Gradle builds: it sets `LUCERNA_APK`.
Termux has SDL3 as a package of its X11 repository:

```sh
pkg update && pkg upgrade
pkg install git cmake clang ninja x11-repo
pkg install sdl3
git clone --recursive https://github.com/Aerobird98/lucerna
cd lucerna
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DLUCERNA_BUILD_TESTS=OFF
cmake --build build --target lucerna
./build/lucerna games/avernus --text
```

What needs no window runs there: a game [in words](tools.md#a-game-in-words), `check`, `--test` and `pack`.
A window needs an X server on the phone (Termux:X11), which the checks do not try.
For those alone the program [with no window](#with-no-window) is enough, and needs neither `x11-repo` nor `sdl3`: add `-DLUCERNA_TEXT_ONLY=ON` to the first `cmake` line.

## Releases

Every build of master replaces the files of the [latest](https://github.com/Aerobird98/lucerna/releases/tag/latest) prerelease:

| File | What it is |
| --- | --- |
| `lucerna-windows-x64.zip`, `lucerna-linux-x64.tar.gz`, `lucerna-android.apk` | The engine by itself: it runs any game (`lucerna game.lucerna`), and shows the games it has when started alone. |
| `avernus.lucerna` | The example game as a [package](package.md), for any of the engines. |
| `avernus-windows-x64.zip`, `avernus-linux-x64.tar.gz`, `avernus-android.apk` | The example game as a program of its own. |

A tag `vX.Y.Z` on a commit whose version in `CMakeLists.txt` is X.Y.Z makes a release of its own with the same files, which stays.
The tag may be pushed, or made with a new release on GitHub, which the build then fills.
Its notes are that version's part of each changelog, which begins with what is new since the release before.

The file `kiln.json` at the root says what of a tagged release the Kiln launcher offers: the engine, and Avernus run by it.
That launcher takes zip files only, so the Linux engine is there as `lucerna-linux-x64.zip` too.

The Windows program needs only the `SDL3.dll` beside it.
The Linux programs are built on Ubuntu 22.04 with the compiler's libraries inside them: they run where the C library is glibc 2.35 or newer.
