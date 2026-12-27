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
- **`vcpilot off --monitor LS27`** works like the monitor's power button, and
  you need that button to turn it on again. WARNING: a few monitors hang until
  their power cord is pulled, so try it on one monitor first.

## Turn off at shutdown

The installer also starts a small hidden program, `vcpilot-agent.exe`, at every
sign-in. When Windows shuts down or restarts, it turns the external monitors off.

- You turn the monitors on again with their buttons, also after a restart,
  because Windows does not say which of the two is happening.
- Signing out, sleep and hibernation change nothing.
- Windows allows about five seconds at shutdown. `%LOCALAPPDATA%\vcpilot\agent.log`
  shows what happened and how long it took.
- To install, run `vcpilot-setup.exe`. It needs no administrator rights and puts
  everything in `%LOCALAPPDATA%\Programs\vcpilot`. To remove it, use Settings >
  Apps > Installed apps.

## Build

You need Visual Studio 2022 or newer and Conan 2. Create the library package
once, from a copy of the libvcpilot repository:

```
conan create . -s compiler.cppstd=23
```

Then, in this repository:

```
conan build . -s compiler.cppstd=23
```

This also runs the unit tests, which use simulated monitors. The program is
`build\Release\vcpilot.exe`.

To build the installer, install [NSIS](https://nsis.sourceforge.io) and run:

```bat
"%ProgramFiles(x86)%\NSIS\makensis.exe" /DBIN=%CD%\build\Release /DOUT=%CD%\build\vcpilot-setup.exe installer\vcpilot.nsi
```

## Licence

MIT
