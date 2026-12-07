# Contributing

Thanks for helping sodium. Keep changes small and focused.

## Scope

sodium is a C 2D and 3D library on Vulkan and SDL3. It is not a game engine.

Do not add scenes, entities, components, prefabs, world managers, scripting,
editors, or game state serialization. New features must work from a plain loop
and must not impose an update model.

See [docs/build.md](docs/build.md) for build and test commands and
[docs/api.md](docs/api.md) for the API reference.

## Generated code

Do not submit code you cannot explain. This covers pasted output from chat
models, IDE agents, and code generators.

If you use a tool to draft a change, you must be able to walk through it line by
line: why it is correct, what it does on the failure paths, and how it fits the
surrounding code. A review will ask. If you cannot answer, the change is not
ready.

Tools are fine for analysis: finding missing docs, reviewing issues, checking
test coverage. The code and tests are written by hand from those findings.

## Build

Fast local loop:

    xmake f -m debug -y
    xmake -y

Binaries land in `build/linux/x86_64/debug/`.

CMake is used by CI, install, and packaging:

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
    cmake --build build

When you add a source file, an example, or a test, update both `xmake.lua` and
`CMakeLists.txt`.

## Tests

Run the suites you touched. The full set:

    SDL_AUDIODRIVER=dummy ./build/linux/x86_64/debug/test_audio examples/assets/music.ogg
    ./build/linux/x86_64/debug/test_graphics /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf
    ./build/linux/x86_64/debug/test_fuzz
    ./build/linux/x86_64/debug/test_gameplay
    ./build/linux/x86_64/debug/test_text_input
    ./build/linux/x86_64/debug/test_input
    ./build/linux/x86_64/debug/test_oom
    ./build/linux/x86_64/debug/test_cpp

Duplicate checks use ast-grep:

    ast-grep test
    ast-grep scan lib include examples tests bench
    scripts/ast_grep_duplicates.py .

Each hit is a review candidate, not proof. Normalization erases identifiers, so
different types may group together.

With CMake, use CTest:

    ctest --test-dir build --output-on-failure

Add `xvfb-run -a` when there is no display.

`test_graphics` fails on any `sodium validation` line. Debug builds enable the
validation layer.

## Public API

- Public C functions use the `Sodium` prefix.
- Mirror graphics, window, input, file, random, and image additions in
  `include/sodium.hpp`.
- Update `docs/api.md` when public functions change.
- `sodium` must not reference `SodiumAudio` symbols. Audio lives in
  `sodium_audio`.

## Style

- Follow the existing 4-space C style and line width.
- Prefer clear names over comments.
- Comments are lowercase, short, and explain why, not what.
- Handle errors explicitly. Do not swallow them.
- Do not hardcode values that belong in a named constant or config.

## Examples

- One feature per example.
- Use the real assets in `examples/assets/`, not generated pixel data.
- Each example must run from a plain loop and save a screenshot when asked.

## Commits and pull requests

- Use Conventional Commits: `type: summary` or `type(scope): summary`.
- Types: `feat`, `fix`, `chore`, `docs`, `refactor`, `test`, `build`, `ci`,
  `perf`, `style`.
- One line per commit, no body.
- Keep the subject imperative, lowercase, and 72 characters or less.
- Keep commits small. One concern each.
- Run the tests before you open a PR.

## License

sodium is released under the zlib license. By contributing, you agree that your
changes are released under the same license.
