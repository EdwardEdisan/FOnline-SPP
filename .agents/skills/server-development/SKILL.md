---
name: server-development
description: "Use for server startup, shutdown, synchronization, map ownership, networking or native game handlers. Applies to the FOnline SPP Windows x64 repository."
---

# SPP Server development

## Locate the inputs

Trace startup in Source/Server/MainServer.cpp and find the handler in Source/Server. Identify the server thread and state owner. Check the script-facing signature and client notification path.

## Work in the right tree

Use a separate server directory and port. Exercise acceptance, rejection, disconnect and teardown paths. For world mutations record the initial value and ownership before transfer.

## Verify and report

Run Build.bat Release server and tests/TestCarTransfer.ps1. Inspect FOnlineServer.log for startup, exceptions and shutdown. For a lifecycle change run the server stability and restart tests.

Use [the project guide](../../../docs/ARCHITECTURE.md) for context. Record the input revision, commands, changed paths and any untested behavior. Keep runtime data and test fixtures outside the deliverable.
