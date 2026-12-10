# Help_Hub

Help_Hub clones and builds executable Help projects, and adds their directories
to the current user's `PATH`. Header-only libraries are cloned without
compilation or `PATH` changes.

## Packages

- `Help_Library` - https://github.com/Gag91/Help_Library
- `HelpMake` - https://github.com/Gag91/HelpMake
- `HelpTemp` - https://github.com/Gag91/HelpTemp
- `Help_Bench` - https://github.com/Gag91/Help_Bench
- `Help_Path` - https://github.com/Gag91/Help_Path
- `Help_Serialize` - https://github.com/Gag91/Help_Serialize
- `Help_Snip` - https://github.com/Gag91/Help_Snip

## Requirements

- Git and curl
- GCC/G++ with C++20 support to build Help_Hub
- PowerShell on Windows, or `tar` on Linux/macOS, to unpack HelpMake
- A compiler compatible with each executable package's own configuration
- Windows, Linux, or macOS

Help_Hub bootstraps HelpMake from its official x86_64 release archive, then
uses that binary to build the other projects with `hm -b`. It does not compile
HelpMake from source during package installation.

Help_Hub treats `Help_Serialize` as header-only and does not compile its test
program. Building that test program separately may require GCC 16.1+ or another
compiler with C++26 reflection support.

## Build Help_Hub

From the project directory:

```sh
hm -b
```

Or compile directly with MinGW/GCC:

```sh
g++ -std=c++20 -Iinclude src/*.cpp src/build/*.cpp \
    -ladvapi32 -luser32 -o Help_Hub.exe
```

On Linux/macOS, omit the Windows libraries and executable suffix:

```sh
g++ -std=c++20 -Iinclude src/*.cpp src/build/*.cpp -o Help_Hub
```

## Usage

```text
Help_Hub list
Help_Hub build <package|all>
Help_Hub clone <package|all>
Help_Hub compile <package|all>
Help_Hub path <package|all>
```

For example:

```sh
Help_Hub build Help_Snip
Help_Hub build all
```

`build` clones a project if it is not already present. Executable projects are
compiled and their directory is registered on the current user's `PATH`;
`Help_Library` and `Help_Serialize` are header-only, so they need neither step.
HelpMake's platform binary is downloaded automatically when an executable
package needs it. `build all`
continues through the package list and returns failure if a package fails.

`clone` only downloads the repository into `./<package>` under the current
working directory; it does not compile or modify `PATH`. Build installs are
placed under `C:\Help_Hub` on Windows or `$HOME/Help_Hub` on Linux/macOS, and
the user PATH is updated in the registry or shell startup file (`.bashrc`, `.zshrc`,
`.bash_profile`, `.zprofile`, or fish `config.fish`). Open a new terminal for
the updated PATH to take effect.

Executable project directories are added to PATH because each package's
HelpMake configuration writes its executable there. Header-only libraries
remain in their cloned directories and should be referenced through their
include directories by consuming projects. Existing directories are never
overwritten; if a destination exists but is not a Git clone, Help_Hub reports
an error.

## License

MIT. See [LICENSE](./LICENSE).
