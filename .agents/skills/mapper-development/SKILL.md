---
name: mapper-development
description: "Use for MapperGL native code, Scripts/Mapper, editor panels and map loading or saving. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Mapper development

## Locate the inputs

Start at Source/Mapper/MainMapper.cpp and trace Mapper.cfg ClientPath, ClientName and ServerPath. Check FileManager root changes during the operation, including failures. UI assets come from Content/mapper.

## Work in the right tree

Keep mapper plugins in Scripts/Mapper. Coordinate changes to map formats with the server loader and other map editors. Use a disposable map copy and record the original hash.

## Verify and report

Build.bat Release mapper stages a complete tree. Run MapperGL from its Mapper directory with --Map ares_enter --GraphicsSmoke 30 --FileLog. For editing changes save, reopen and load the result on a separate server.

Use [the project guide](../../../docs/DEPENDENCY-MAP.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
