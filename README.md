# vcpilot-cli

Control your monitors from the Windows command line. It uses
[libvcpilot](https://github.com/eaytur/libvcpilot).

```
vcpilot list
vcpilot get brightness
vcpilot set brightness 40
vcpilot set volume 20 --monitor LS27
```

- **Settings** are `brightness`, `contrast` and `volume`, in percent. Laptop
  screens have brightness only.
- **`--monitor`** takes an ID from `vcpilot list`, or any part of an ID or model
  that fits only one monitor. Without it, a command applies to every monitor
  that has the setting.
- **Exit codes:** 0 success, 1 a monitor could not be found, read or changed,
  2 wrong command line.
- **There are no power commands**, because they can hang some monitors until
  their power is cut.

## Build

You need Visual Studio 2022 or newer and Conan 2. Create the library package
once, from a copy of the libvcpilot repository:

```
conan create . -s compiler.cppstd=23
```

Then, in this repository:

```
conan build . -s compiler.cppstd=23 --build=missing
```

This also runs the unit tests, which use simulated monitors. The program is
`build\Release\vcpilot.exe`.

## Licence

MIT
