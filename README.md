# Kohaku InDesign MCP (KIDMCP)
Adobe InDesign C++ SDK Plug-In.
Its **Scripts only** edition, the one published here, adds to InDesign's ExtendScript what its object model does not offer: properties, methods and events whose names begin with `kes` - `app.kesRecentFiles`, `document.kesQuery`, `pageItem.kesOffsetPath` and many more. And from 0.2.0 it runs **Python** in InDesign: a `.py` in the Scripts panel runs as a `.jsx` does.

## Note
We cannot be held responsible for any issues that may arise; please use this service at your own risk.
Run only scripts you trust: a Python script, as a `.jsx`, can do whatever a program on your PC can.

## Download (prototype)
**Kohaku InDesign MCP (Scripts only)** - its script functions and Python, without its MCP server, for Windows and Adobe InDesign 2026 (21.x):
https://github.com/KohakuNekotarou/KohakuInDesignMCP/releases

Unzip it, put the folder `Win64_KohakuInDesignMCP` into InDesign's `Plug-Ins` folder, and start InDesign.
It is a prototype: please tell us what you think on Discussions.

## Scripts
What it adds to ExtendScript, with samples to copy:
https://kohakunekotarou.github.io/KohakuInDesignMCP/

Python in InDesign, with samples to copy:
https://kohakunekotarou.github.io/KohakuInDesignMCP/python.html

## Sponsors
https://github.com/sponsors/KohakuNekotarou

## Discussions
https://github.com/KohakuNekotarou/KohakuInDesignMCP/discussions

## Source code
The source of **Kohaku InDesign MCP (Scripts only)** 0.3.0 is in this repository, under the MIT License (`LICENSE`). libwebp's sources in `third_party` keep their own license (`THIRD-PARTY-NOTICES.txt`).

With the source open, people without deep knowledge of programming can keep extending InDesign's scripting, for as long as InDesign lasts, by asking an AI to do it. You can also take only the extensions you want, change how they behave to your liking, and build them into a plug-in of your own.

### What is not in it
- The task start: `app.kesTaskStart()`, `app.kesTaskEnd()`, `app.kesTaskChanges()` and `story.kesTaskStartContents`. They work with a comparison of two versions of a document that is shared with another product, and that part is not published. The download has them; a plug-in built from this source does not.
- The comments were written while it was being made: some name parts that are not published, or tell how something was measured.

## About Creation
This plugin was designed and implemented by **KohakuNekotarou** in collaboration with Anthropic's AI, **Claude (Claude Code)**.

## 連絡
農作業の合間に趣味でInDesignのScriptやPlugInを作っています。
お仕事のお依頼は
kohaku.nekotarou@gmail.com
まで、日本国内のみ対応します。
