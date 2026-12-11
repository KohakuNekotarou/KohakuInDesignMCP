# Kohaku InDesign MCP (KIDMCP)
Adobe InDesign C++ SDK Plug-In.

## Note
We cannot be held responsible for any issues that may arise; please use this service at your own risk.

## Download (prototype)
**Kohaku InDesign MCP (Scripts only)** - its script functions alone, for Windows and Adobe InDesign 2026 (21.x):
https://github.com/KohakuNekotarou/KohakuInDesignMCP/releases

Unzip it, put the folder `Win64_KohakuInDesignMCP` into InDesign's `Plug-Ins` folder, and start InDesign.
It is a prototype: please tell us what you think on Discussions.

## Scripts
What it adds to ExtendScript, with samples to copy:
https://kohakunekotarou.github.io/KohakuInDesignMCP/

## Source code
The source of **Kohaku InDesign MCP (Scripts only)** 0.1.1.5 is in this repository, under the MIT License (`LICENSE`). libwebp's sources in `third_party` keep their own license (`THIRD-PARTY-NOTICES.txt`).

With the source open, people without deep knowledge of programming can keep extending InDesign's scripting, for as long as InDesign lasts, by asking an AI to do it. You can also take only the extensions you want, change how they behave to your liking, and build them into a plug-in of your own.

公開すれば、プログラミングの深い知識がない方でも、AI に頼むことで、InDesign が続く限りスクリプトを拡張し続けられるようになります。また、自分が使いたい拡張の部分だけを選び、動きなどを自分好みに変えて、自分用のプラグインにして使うこともできます。

### What is not in it
- The task start: `app.kesTaskStart()`, `app.kesTaskEnd()`, `app.kesTaskChanges()` and `story.kesTaskStartContents`. They work with a comparison of two versions of a document that is shared with another product, and that part is not published. The download has them; a plug-in built from this source does not.
- The comments were written while it was being made: some name parts and products that are not published, or tell how something was measured.

### Building it
For Windows, 64-bit. You need:
- the Adobe InDesign 2026 Plug-in SDK (21.0), from Adobe's developer site - below, `<SDK>` is the folder it is unpacked in;
- Visual Studio 2022 or 2026 with "Desktop development with C++" and MSVC 14.42 - the SDK builds with that compiler only, so add the component "MSVC v143 - VS 2022 C++ x64/x86 build tools (v14.42-17.12)";
- Rust, installed with [rustup](https://rustup.rs) where rustup puts it (`%USERPROFILE%\.cargo`). The version the build uses, 1.100.0, is named in `rust\rust-toolchain.toml`, and rustup fetches it on the first build.

1. In `<SDK>\source\sdksamples`, put this repository in a folder named `KIDMCP`, and Kohaku XSLT beside it - its XPath is built in:
   ```
   git clone https://github.com/KohakuNekotarou/KohakuInDesignMCP.git KIDMCP
   git clone https://github.com/KohakuNekotarou/KohakuXSLT.git
   ```
   This source was built with Kohaku XSLT's commit `7338271`.
2. Copy the `.vcxproj`, `.props` and `.rsp` files in `KIDMCP\buildproj` to `<SDK>\build\win\prj`. The two `.targets` files stay where they are.
3. In a Developer Command Prompt, in `<SDK>\build\win\prj`, build these three in this order. `14.42.34433` is the version that component installs (its folder under `VC\Tools\MSVC`); `KohakuInDesignMCP.vcxproj` builds the Rust parts with cargo first.
   ```
   msbuild KIDMCPLibWebP.vcxproj /p:Configuration=Release /p:Platform=x64 /p:VCToolsVersion=14.42.34433
   msbuild KohakuInDesignMCP.vcxproj /p:Configuration=Release /p:Platform=x64 /p:VCToolsVersion=14.42.34433
   msbuild KohakuInDesignMCPUI.vcxproj /p:Configuration=Release /p:Platform=x64 /p:VCToolsVersion=14.42.34433
   ```
4. The plug-ins are in `<SDK>\build\win\releasex64\SDK`: `KohakuInDesignMCP.pln` and `KohakuInDesignMCPUI.pln`, with the folders `(KohakuInDesignMCP Resources)` and `(KohakuInDesignMCPUI Resources)`. Beside them, make a folder `KohakuInDesignMCP-sqlite` and put the 64-bit `sqlite3.dll` from https://sqlite.org/download.html in it: `document.kesQuery` uses it.
5. Put all of these and `THIRD-PARTY-NOTICES.txt` in one folder in InDesign's `Plug-Ins` folder, and start InDesign. Take the downloaded Kohaku InDesign MCP out first: it is the same plug-in.

## Sponsors
https://github.com/sponsors/KohakuNekotarou

## Discussions
https://github.com/KohakuNekotarou/KohakuInDesignMCP/discussions

## About Creation
This plugin was designed and implemented by **KohakuNekotarou** in collaboration with Anthropic's AI, **Claude (Claude Code)**.

## 連絡
農作業の合間に趣味でInDesignのScriptやPlugInを作っています。
お仕事のお依頼は
kohaku.nekotarou@gmail.com
まで、日本国内のみ対応します。