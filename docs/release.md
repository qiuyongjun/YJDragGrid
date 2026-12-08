# Release Checklist

Use this checklist before tagging a YJDragGrid release.

## Version

- Update `project(YJDragGrid VERSION ...)` in `CMakeLists.txt`.
- Update `CHANGELOG.md` and move `Unreleased` entries under the new version.
- Confirm the release follows semantic versioning.
- Confirm the tag name equals the CMake project version (`v1.0.0` ↔ `VERSION 1.0.0`);
  the release workflow fails otherwise, so fix it before tagging.
- Breaking releases must ship a migration guide and link it from the changelog entry.
- Update version references in `README.md`, `README.en.md`, `docs/guide.md` and
  `docs/guide.en.md`: the `GIT_TAG` in the FetchContent snippet, the constructor
  examples, and the `find_package(YJDragGrid <version> ...)` example.

## Verification

```bash
cmake -S . -B build -DYJDRAGGRID_BUILD_EXAMPLES=OFF
cmake --build build --config Release
ctest --test-dir build --output-on-failure -C Release
cmake --install build --prefix build/install
```

Also verify a consumer project can use the installed package:

```cmake
find_package(YJDragGrid CONFIG REQUIRED)
target_link_libraries(Consumer PRIVATE YJDragGrid::YJDragGrid)
```

## GitHub Release

- Push the release commit and wait for CI to go green on that exact commit. A tag
  on an unverified commit publishes installers nobody has built.
- Create and push an annotated tag.
- Confirm the Release workflow produced every platform package and that the
  release notes match the changelog entry.
- Draft a GitHub Release from the changelog entry, with a short English summary at
  the top: the changelog is Chinese-only, and non-Chinese readers need at least the
  headline changes.
- Attach relevant screenshots or preview GIF updates when UI behavior changed.
