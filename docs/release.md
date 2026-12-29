# Release Checklist

Use this checklist before tagging a YJDragGrid release.

## Version

- Update `project(YJDragGrid VERSION ...)` in `CMakeLists.txt`.
- Update `CHANGELOG.md` and move `Unreleased` entries under a new `## [X.Y.Z]` heading (a date suffix such as `## [1.0.2] - 2026-12-28` is fine; the workflow matches the exact `## [X.Y.Z]` prefix).
- Confirm the release follows semantic versioning.
- Confirm the tag name equals the CMake project version (`v1.0.2` ↔ `VERSION 1.0.2`); the release workflow fails otherwise, so fix it before tagging. The `release.yml` trigger accepts `v*`, but version verification only accepts plain `X.Y.Z` tags (no pre-release suffix such as `-rc.1`).
- Breaking releases must ship a migration guide and link it from the changelog entry.
- Update the version references in `README.md` and `README.en.md` (two lines in each file):
  - the prose line "示例基于最新发布 `vX.Y.Z`" / "targets the latest release, `vX.Y.Z`";
  - the `GIT_TAG vX.Y.Z` line in the FetchContent snippet.
- Do **not** bump `find_package(YJDragGrid 1.0 CONFIG REQUIRED)` in `docs/guide.md` / `docs/guide.en.md` or `tests/consumer/CMakeLists.txt` for a minor/patch release: package compatibility is `SameMajorVersion`, so `1.0` intentionally accepts later `1.x` releases. Only change `1.0` (and guide FetchContent/tag references if any) on a major-version bump.

## Verification

Run the same Release configuration the packaging workflow builds, then run the installed consumer executable (its exit code carries the assertions):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DYJDRAGGRID_BUILD_EXAMPLES=OFF -DYJDRAGGRID_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
cmake --install build --prefix build/install --config Release

cmake -S tests/consumer -B build/consumer -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$PWD/build/install"
cmake --build build/consumer --config Release
# Windows multi-config output is build/consumer/Release/YJDragGridConsumer.exe; run it with QT_QPA_PLATFORM=offscreen.
QT_QPA_PLATFORM=offscreen ./build/consumer/YJDragGridConsumer
```

CTest registers every test with `QT_QPA_PLATFORM=offscreen` and a `120` s timeout, so `ctest` does not grab the real desktop mouse/keyboard or hang indefinitely on a loop regression. Also build once with `-DYJDRAGGRID_WARNINGS_AS_ERRORS=ON` (library, examples and `-DYJDRAGGRID_BUILD_BENCHMARKS=ON` benchmark target).

## Prebuilt packages

`release.yml` packages the installed tree (headers, library, CMake package files, `LICENSE` and `README.md`):

- Linux: `YJDragGrid-<tag>-Linux-qt<5|6>.tar.gz` — static library built on `ubuntu-latest` with Qt 5.15.2 / 6.8.0; linking on distributions with an older glibc/libstdc++ than the build image can fail. Prefer source integration when targeting older glibc baselines.
- macOS: `YJDragGrid-<tag>-macOS-qt6.tar.gz` — built with Qt 6.9.3 and deployment target `12.0` (Qt 6.9 minimum is macOS 12).
- Windows: `YJDragGrid-<tag>-Windows-msvc-x64-qt<5|6>.zip` — **MSVC x64 Release static library** built with the default Visual Studio generator. The `msvc` tag is part of the ABI contract:
  - MinGW consumers cannot link MSVC `.lib` C++ symbols;
  - MSVC `Debug` builds linking this `Release` static library hit `_ITERATOR_DEBUG_LEVEL` / CRT mismatches (the workflow's consumer check builds `--config Release`).
  - For MinGW, `Debug` consumers or other Qt versions, use FetchContent or `add_subdirectory` source integration instead of downloading the prebuilt zip.

## GitHub Release (draft → manual publish)

- Push the release commit and wait for CI to go green on that exact commit. A tag on an unverified commit publishes installers nobody has built.
- Create and push an annotated tag `vX.Y.Z`. Pushing the tag triggers `release.yml`:
  1. Verifies `tag` == `project(VERSION)` and builds/tests/installs across the 5 OS × Qt matrix entries and runs the installed consumer.
  2. Packages and uploads the 5 archives as workflow artifacts.
  3. Extracts the `## [X.Y.Z]` section from `CHANGELOG.md` into `RELEASE_NOTES.md`. If that section is missing or has no non-whitespace content, the job **fails** and does not create a release.
  4. Creates a **draft** GitHub Release (`draft: true`) with `body_path: RELEASE_NOTES.md` and the 5 archives attached. It does not publish a public release yet, and it does not generate an English summary.
- Once the workflow finishes, review the draft in the GitHub UI:
  - Confirm all 5 archives are attached (`Linux-qt5`, `Linux-qt6`, `Windows-msvc-x64-qt5`, `Windows-msvc-x64-qt6`, `macOS-qt6`).
  - Confirm the body matches the `CHANGELOG.md` entry, and add a short English summary at the top (the changelog is Chinese-only, so non-Chinese readers need at least the headline changes).
  - Click **Publish release** yourself after review.
- Do **not** create a separate manual release for the tag before running the workflow, and keep `draft: true` if reusing a pre-made draft: without `draft: true` the upload action publishes an existing draft after uploading assets. Also note that re-running the `release` job overwrites the release body from `RELEASE_NOTES.md` (`append_body` defaults to false), so re-apply any hand-written English summary after a re-run.
- Attach relevant screenshots or preview GIF updates when UI behavior changed.
