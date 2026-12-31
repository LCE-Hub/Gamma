<h1><img width="65" src="icon.png"/><img width="700" height="60" src="text.png" /></h1>

Gamma is a low-level, fork-agnostic Windows64 mod loader for the Minecraft Legacy Console Edition, developed mainly for [Dreamscape LCE](https://git.awesoftinc.xyz/minecraftbossdj/LCE-Dreamscape), [Hellish Ends](https://github.com/deadvoxelx/thatmoddedrepo), [Lost Legacy](https://github.com/sailsyt/lost-legacytu0) and [Revelations](https://git.revela.dev).

## Mods

Place mods under:

```text
<instance dir>/Windows64/Mods/<ModName>/Main.dll
```

Each mod folder can also contain its own data files. Gamma passes the mod folder to `GammaModLoad` as `host->ModDirectory` (and the game base directory as `host->BaseDirectory`).

Loose DLLs in `Windows64/Mods/*.dll` are also loaded for mods with no need for data dirs (like libraries!).

## Mod dependencies

Mods can load/use other mods (library mods) through the host:

```cpp
GAMMA_MOD_EXPORT void GammaModLoad(const GammaHost* host)
{
	host->LoadMod("MyLib");
	void* module = host->GetModModule("MyLib");
	auto add = (int(*)(int, int))host->GetModExport("MyLib", "MyLib_Add");
}
```

- `LoadMod(name)` loads `Windows64/Mods/<name>/Main.dll` (or `Windows64/Mods/<name>.dll`) if it is not already loaded.
- `GetModModule(name)` returns the loaded module handle.
- `GetModExport(modName, exportName)` returns an exported function pointer.
- Library DLLs do not need `GammaModLoad`; exported C functions are enough.

## Gamma SDK

`GammaSdk` is the Gamma SDK which provides higher-level access to the game. It is a mod by itself.

Very example mod:

```cpp
#include "GammaSdk/inc.h"
#include "Language.h"
class ExampleMod : public GammaSdk::ModInitializer
{
public:
	void onInitialize() override
	{
		GammaSdk::Registry::RegisterSimpleBlock(200, L"stone", IDS_TILE_STONE, IDS_DESC_STONE);
		GammaSdk::ItemGroupEvents::modifyEntriesEvent(GammaSdk::ItemGroups::BUILDING_BLOCKS)
			.registerEntries([](GammaSdk::ItemGroupEntries entries)
			{
				entries.add(200);
			});
	}
};

GAMMA_SDK_REGISTER_MOD(ExampleMod)
```

`GAMMA_SDK_INIT(host)` stores the host Gamma, installs mixins, and binds GammaSDK exports. You can also call low-level funcs like `GammaSdkLog(...)`, `GammaSdkIsModLoaded(...)`, and `GammaSdk::GetModExport<T>(.....)`.

## Mod API

Public headers are in `Gamma/Public/Gamma/`. I can't bother with writing docs just yet.

Minimal mod:

```cpp
#include "Gamma/Gamma.h"
#include "Gamma/Mixin.h"
#include "Minecraft.h"
static void HookedMain()
{
	auto original = Gamma::Original<decltype(&HookedMain)>(&HookedMain);
	if (original)
	{
		original();
	}
}

GAMMA_MIXIN(MyMixin)
	GAMMA_MIXIN_METHOD(Minecraft, main, &HookedMain)
GAMMA_MIXIN_END(MyMixin)
GAMMA_MOD_EXPORT void GammaModLoad(const GammaHost* host)
{
	Gamma::BindHost(host);
	Gamma::InstallMixins();
}

GAMMA_MOD_EXPORT void GammaModUnload()
{
	Gamma::UninstallMixins();
}
```

## Building Gamma

Gamma has its own build system and does not use the game's build system (whether it be CMake or VS).

GNU/Linux:

```bash
./Gamma/build.sh
```

Windows (PowerShell):

```powershell
.\Gamma\build.ps1
```

Useful options:

- `--exports-only` (`-ExportsOnly` on Windows) generate `Minecraft.Client.Exports.h` only
- `--skip-exports` (`-SkipExports` on Windows) build Gamma/mods without regenerating exports
- `--rebuild-game` (`-RebuildGame` on Windows) rebuild the game target after generating exports
- `--game-target NAME` (`-GameTarget`) game target for `--rebuild-game` (`-RebuildGame`, default: `Minecraft.Client`)

`build.sh`:

- generates `Minecraft.Client/Minecraft.Client.Exports.h` from the built game objects/libs using `Gamma/Tools/ExportGameSymbols.cpp` and llvm-{nm,ar}
- optionally rebuilds the game (`--rebuild-game`)
- configures and builds `Minecraft.Client.Extra.dll`
- builds bundled mods (ExampleMod)
- copies outputs into the game build directory

If the exports header is missing and game build inputs are not available yet, `build.sh` creates an empty `Minecraft.Client.Exports.h` stub so the game can be built once.

Useful (I swear they are) environment variables:

- `GAME_SOURCE` (default: repo root)
- `GAME_BUILD` (default: `build/windows64-clang`)
- `BUILD_DIR` (default: `Gamma/build`)
- `OUTPUT_DIR` (default: `$GAME_BUILD/Minecraft.Client`)
- `LLVM_BIN` (default: `/usr/lib/llvm/21/bin`)
- `TOOLCHAIN` (defaults to `Gamma/cmake/GammaToolchain.cmake` on non-Windows hosts)

## Out-of-repo mods

```cmake
cmake_minimum_required(VERSION 3.20)
project(wowMod LANGUAGES C CXX)
set(GAMMA_BUILD_LOADER OFF CACHE BOOL "" FORCE)
set(GAMMA_BUILD_EXAMPLE_MOD OFF CACHE BOOL "" FORCE)
add_subdirectory(external/Gamma ${CMAKE_CURRENT_BINARY_DIR}/gamma)
gamma_add_mod(wowMod
  GAME_SOURCE_DIR "C:/path/to/LCE-source-code-legit"
  SOURCES
    src/Main.cpp
)
```

Notes:

- `GAME_SOURCE_DIR` must point to an LCE source checkout (for game headers, lmfao).
- On Linux cross-builds, use Gamma's toolchain: `-DCMAKE_TOOLCHAIN_FILE=Gamma/cmake/GammaToolchain.cmake`.
- `gamma_add_mod` produces `Main.dll`; place it at `Windows64/Mods/<ModName>/Main.dll`.

## Integrating into LCE forks

1. **Add Gamma to the fork**: Clone Gamma as a submodule into the root of your repo
2. **Wire the load hook into the game (minimal game change)**
   - In `Minecraft.Client/Windows64/Windows64_Minecraft.cpp`, include the hook and call it after the working directory is set up:
     ```cpp
     #include "../Minecraft.Client.Exports.h"
     #include "../../Gamma/LoadHook/Gamma.LoadHook.h"
     ```
     ```cpp
     //neo: right after `if (pSlash) { *(pSlash + 1) = '\0'; SetCurrentDirectoryA(szExeDir); }`
     GammaLoadHook::LoadExtraDll();
     ```

3. **Make sure the game exports symbols**: Gamma resolves symbols from the game's export table. The generated `Minecraft.Client/Minecraft.Client.Exports.h` provides `/EXPORT:` pragmas.

4. **Build**
   - First-time bootstrap (exports header doesn't exist yet):
     ```bash
     ./Gamma/build.sh --exports-only
     cmake --build build/windows64-clang --target Minecraft.Client
     ./Gamma/build.sh --rebuild-game
     ```
     The first command creates an empty exports header stub when no game build inputs exist yet.
   - Normal rebuild after game code changes:
     ```bash
     cmake --build build/windows64-clang --target Minecraft.Client
     ./Gamma/build.sh --rebuild-game
     ```
   - Gamma/mod-only rebuild (no export changes): `./Gamma/build.sh --skip-exports`

5. **Run**
   - Put `Minecraft.Client.Extra.dll` next to the game EXE.
   - Put mods in `Windows64/Mods/<ModName>/Main.dll`.
   - Launch normally: Gamma generates `sym.gam` if missing, then loads mods.
   - Launch with `/GAMMA`: Gamma regenerates `sym.gam` (useful after rebuilding the game).

## Credits
- **[MinHook](https://github.com/tsudakageyu/minhook)** - Gamma basically depends on it lmfao
- **Lilliethelily** - Artwork
- **Minecraftbossdj (sharkpup)** - Mixin suggestion and more
- **DeadVoxelx**
- **You!**

<img height="120" src="https://raw.githubusercontent.com/LCE-Hub/lce-hub.github.io/refs/heads/main/no-ai.png" alt="Emerald Launcher was created with zero  Generative AI. Support the humans!">

## License
Gamma is licensed under the [LGPL-2.1](LICENSE) license.
