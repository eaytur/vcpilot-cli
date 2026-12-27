# vcpilot-cli

[![CI](https://github.com/eaytur/vcpilot-cli/actions/workflows/ci.yml/badge.svg)](https://github.com/eaytur/vcpilot-cli/actions/workflows/ci.yml)

Shut down your PC and go to bed: your monitors switch off by themselves.

vcpilot-cli controls external monitors on Windows 11 over the video cable
(DDC/CI). It has two parts:

- **`vcpilot`**, a command that changes brightness, contrast and volume, and
  turns a monitor off.
- **`vcpilot-agent`**, a small hidden program that turns all external monitors
  off when Windows shuts down.

It is built on [libvcpilot](https://github.com/eaytur/libvcpilot), a C++23
library for monitor control.

## Commands

```
> vcpilot list
SAM-76E3-SERIAL1  LS27DG30X
SAM-71D9-SERIAL2  LS24AG32x

> vcpilot get brightness
SAM-76E3-SERIAL1  LS27DG30X  100%
SAM-71D9-SERIAL2  LS24AG32x  100%

> vcpilot set brightness 40 --monitor LS27
SAM-76E3-SERIAL1  LS27DG30X  40%

> vcpilot off --monitor LS27
SAM-76E3-SERIAL1  LS27DG30X  off
```

| Command | What it does |
| --- | --- |
| `vcpilot list` | Lists the monitors that are on |
| `vcpilot get <setting>` | Shows `brightness`, `contrast` or `volume` |
| `vcpilot set <setting> <percent>` | Changes it, from 0 to 100 |
| `vcpilot off --monitor <name>` | Turns one monitor off |

`--monitor` takes an ID from `vcpilot list`, or any part of an ID or model that
fits only one monitor. Without it, `get` and `set` apply to every monitor that
has the setting. Laptop screens have brightness only.

The exit code is 0 for success, 1 if a monitor could not be found, read or
changed, and 2 for a wrong command line.

## Before you turn a monitor off

> [!WARNING]
> Some monitors handle power commands badly, and a few hang until you pull their
> power cord. Try `vcpilot off` on one monitor at a time before you install the
> agent.

- **You may need the monitor's button to turn it on again.** Many monitors
  disconnect when they are off, so software cannot wake them.
- **Not every monitor has full off.** The others are put in standby.

It is tested on a Samsung LS27DG30X and a Samsung LS24AG32x. Both use standby
and need their button afterwards.

## Install

There is no ready-made download yet, so you build it yourself. You need:

- Visual Studio 2022 or newer, with "Desktop development with C++"
- Git and Python
- Conan 2: `pip install "conan>=2,<3"`, then `conan profile detect`

Open "Developer Command Prompt for VS" and create the library package once:

```bat
git clone --branch v0.1.0 https://github.com/eaytur/libvcpilot
cd libvcpilot
conan create . -s compiler.cppstd=23
cd ..
```

Then build this repository:

```bat
git clone https://github.com/eaytur/vcpilot-cli
cd vcpilot-cli
conan build . -s compiler.cppstd=23
```

This also runs the unit tests, which use simulated monitors. You can now use
`build\Release\vcpilot.exe`.

To turn your monitors off at every shutdown, install the agent:

```bat
install.bat
```

It copies both programs to `%LOCALAPPDATA%\Programs\vcpilot` and starts the
agent now and at every sign-in. It needs no administrator rights.
`uninstall.bat` removes everything again.

## How the agent behaves

- **A restart also turns the monitors off**, because Windows does not tell
  programs which of the two is happening.
- **Signing out, sleep and hibernation** change nothing.
- **Windows gives it about five seconds** at shutdown. Monitors that take longer
  may stay on.
- **If a monitor stays on**, look in `%LOCALAPPDATA%\vcpilot\agent.log`. It shows
  each step and how long it took. The log stays on your PC.

## Code

| File | Purpose |
| --- | --- |
| `src/cli.cpp` | Reads the command line and runs the commands |
| `src/agent.cpp` | Waits in the background for the shutdown |
| `src/turn_off.cpp` | Turns all external monitors off at the same time |
| `src/screen.cpp` | The only place that calls libvcpilot |

`tests/install_check.ps1` installs, simulates a shutdown and uninstalls. It is
meant for the build server, because it replaces an installed vcpilot.

## Licence

[MIT](LICENSE)
