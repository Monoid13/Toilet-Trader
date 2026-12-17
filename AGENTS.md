# Instructions for coding agents

These are the project owner's standing instructions for anyone, human or AI, making changes to this repository.

## Authorship on GitHub

- Never show an AI assistant as a collaborator, and leave no trace of AI-generated code on GitHub.
- Commit as the owner: `git -c user.name="Joe Wu" -c user.email="enquirytojoewu@hotmail.com" commit ...`
- Add no `Co-Authored-By`, `Generated with` or session-link lines to commit messages, pull request titles or
  descriptions, comments or code.
- Don't name an AI tool or model in code comments, the README or release notes.
- Don't need comments for commits, I won't read them.

## Workflow

- Plan the change, write the code, then debug and improve it before calling it done.
- After you plan, tell me what you have planned.
- Every response you give to me should be as simple as possible, no jargon, and should be similar to how humans communicate.
- Open a pull request and merge it only when the owner asks. Write the description in plain words: what changed, and
  how it was checked.
- Bump the version in the top-level `CMakeLists.txt` when a release adds features.
- Keep the README in step with the change, including the counts it quotes (templates, rules, facts and so on).

## Kotlin migration

- The standalone app uses Compose. Share screens in `kotlin/ui`, keep platform startup in
  the desktop and Android modules, and keep the preview's data separate from the released app.
  The Gradle build strips JS-only annotations from the shared engine in its build directory.
  From the kotlin directory, run ./gradlew :desktop:test with JDK 21. Inspect the phone and
  desktop renders under desktop/build/screens. Use -Pandroid :android:assembleDebug with SDK 36.
- Keep the question bank format and tests in sync. The Compose app uses the generators
  directly; there are no saved question variants.
- Hold'em Lab's engine lives in `kotlin/holdem` (JVM only) and is shared by the desktop and Android
  builds. `HoldemTest` checks it against the native poker engine with the same seeds.

- Edit practice logic in `kotlin/src/*.kt`. Qt loads the Kotlin/JS output as `Practice.mjs` on Windows
  and Android. Keep generated files in the build tree. The 22 assessment formats use Kotlin's
  arithmetic and sequence banks directly. Keep a single `PracticeRandom` per page and pass it to
  each section. Use a decimal seed string for replays to preserve all 64 bits. Use `drawReal` and
  `drawNormal` for decimal and normal draws. Do not cache a second normal sample.
- Put paper formats in `Assessments.kt`. The catalogue, setup page, timers and results must agree on
  the number of questions, split, clock lengths and discussion mode. Preserve the ten-point history
  scale, existing settings keys and the distinction between a skip (-1) and an unreached item (-2).
- Treat the native reference implementations as a compatibility check during the migration.
  Compare all prompts, choices in order, correct indices, levels and explanations using the same
  stream. Investigate any change in a test fingerprint before updating expectations.

## Correctness

- Every generated question must have a verified answer. In `kotlin/test` or `tests/core_tests.cpp`, check each generator against an
  independent method (brute-force enumeration, a separate search, an exact recursion), not a copy of the code under
  test.
- When adding variety to questions, keep the difficulty about the same.
- Show powers with superscripts (2³), not `^`.

## Building and testing

- Use a JDK 17 or newer for Kotlin/JS and Node.js for its tests. CMake uses `KOTLIN_HOME` when set
  or fetches the checksum-pinned Kotlin 2.2.21 distribution into the build directory.
- Run the Kotlin checks independently with
  `cmake -S kotlin -B build-kotlin && cmake --build build-kotlin && ctest --test-dir build-kotlin --output-on-failure`.
  All 22 paper formats run without Qt. Check the Qt screens separately, including timed transitions,
  80 in 8 mistake cards and Split Focus at each level.

- The core library (`core/`, namespace `qp`) and its tests build without Qt:
  `cmake -S . -B build -DQUANTPREP_BUILD_APP=OFF && cmake --build build -j && ctest --test-dir build --output-on-failure`.
- Build the full app with Qt 6.8.3, the version CI uses (`.github/workflows/release.yml`). Qt 6.4 is too old: it lacks
  `singletonInstance(uri, name)`.
- CI builds and tests on Windows with MSVC, so the code and tests must be portable: no GCC-only built-ins such as
  `__builtin_popcount`.
- Run the app, or an offscreen harness (`QT_QPA_PLATFORM=offscreen`), and look at every page you touch at phone size
  and at a wide desktop size.

## QML notes

- Register new C++ types with `QML_ELEMENT`, and add new QML files and sources to `app/CMakeLists.txt`.
- New game pages follow the existing ones: open them via `openPage(name, props)`, expose `inGame` and `handleBack()`,
  and save scores with `StatsStore.record(key, score, details)`. Add each game to `GameCatalog.qml`, `HomePage.qml`
  and `StatsPage.qml`.
- Don't name custom properties `left` or `right`: `Item` already has final properties with those names, and the page
  then fails to load.
- On desktop, multiple-choice answers sit at the bottom of the screen.

## Naming

- The app is called **Toilet Trader**. Keep the internal names (`QuantPrep` organisation and app names, the
  `quantprep-backup` format) so existing installs and backups keep working.
