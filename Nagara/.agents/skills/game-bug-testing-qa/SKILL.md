---
name: game-bug-testing-qa
description: Use for game testing and QA - unit/functional tests, automated playtests, headless test runs in CI, Unreal Automation and Gauntlet, Godot GUT/GdUnit4, Unity Test Framework, visual/screenshot checks, bug repro reports, regression checks, and catching false-green test runs.
---

# Game bug testing and QA

## What works with coding agents (from people shipping with them)
- **A hard gate:** a hook that compiles and runs the suite whenever a script changes, so the agent can't end a turn on broken code. Hookah House ran about 800 scripts compiling in about 9 s and 1,877 tests in about 12 s, with the same suite in GitHub Actions ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)).
- **Headless runs give false greens:** crashed coroutines still print "ALL PASSED", transforms don't propagate, and skinned poses need bone-level number checks (same post). Assert on exit codes and concrete values, and make the runner fail if the expected number of tests didn't run.
- **Visual QA by a separate checker.** Godogen uses a separate vision model that sees only screenshots, never the code, to catch z-fighting, floating objects and physics explosions, because "a coding agent is inherently biased toward its own output" ([HN](https://news.ycombinator.com/item?id=47400868)).
- **Simulated input plus screenshots plus linters** (scene, shader, input map) turned random input into playable games ([Curious Technologist](https://www.curioustechnologist.com/2026/02/25/im-helping-my-dog-vibe-code-games/)).
- **Play Mode-only bugs:** the reliable loop was a human reproducing and capturing the bug, then sending the agent at that narrow problem ([r/ClaudeCode](https://www.reddit.com/r/ClaudeCode/comments/1vy9yoz/what_claude_code_was_good_at_and_bad_at_while_i/)).
- **Balance via sim:** a headless sim of full game-days diffed against "feel bands" ([r/aigamedev](https://www.reddit.com/r/aigamedev/comments/1w40kg0/187_billion_tokens_1181_commits_6_months_so_far/)).

## Engine test runners
**Unreal**
- Automation tests: `IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMyTest, "Project.Category.Name", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)`; run with `Automation RunTests Project.Category` from the console or a command line ([Epic: run automation tests](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine), [forum example](https://forums.unrealengine.com/t/run-automated-testing-from-command-line/294995/13)). Functional tests are actors placed in test maps.
- **Gauntlet** runs sessions on builds and devices through UAT, e.g. `RunUAT RunUnreal -test=UE.TargetAutomation -runtest="Project.Functional Tests..." -project=... -build=...`. For a packaged client, the test maps must be cooked in ([Epic: Gauntlet](https://dev.epicgames.com/documentation/en-us/unreal-engine/gauntlet-automation-framework-overview-in-unreal-engine), [running Gauntlet tests](https://dev.epicgames.com/documentation/en-us/unreal-engine/running-gauntlet-tests-in-unreal-engine), [forum](https://forums.unrealengine.com/t/trigger-a-functional-test-via-gauntlet/2568973)).
- Epic's Unreal MCP exposes automation testing as tools an agent can call ([Epic: Unreal MCP](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor?lang=en-US)).

**Godot**
- GdUnit4 (GDScript + C#, scene runner, mocks, CLI reports): [repo](https://github.com/godot-gdunit-labs/gdUnit4). GUT: [repo](https://github.com/bitwes/Gut). CLI usage for both: [Open Red Software](https://www.openredsoftware.com/blog/run-godot-unit-tests-command-line/).
- Default to GdUnit4 or GUT. If you write your own runner for `godot --headless --script` ([Godot command line docs](https://docs.godotengine.org/en/stable/tutorials/editor/command_line_tutorial.html)), end it with `get_tree().quit(1 if failures > 0 else 0)`: `SceneTree.quit(exit_code)` sets the process exit code, and "any other exit code indicates an error" ([SceneTree docs](https://docs.godotengine.org/en/stable/classes/class_scenetree.html)). Don't assume an engine error or a failed `assert()` makes the exit code non-zero. Make the CI job fail on a non-zero exit and on a dropped test count, and keep a deliberately failing canary test to prove the job can go red.
- [godot-mcp](https://github.com/Coding-Solo/godot-mcp) lets the agent run the project and read debug output.

**Unity**
- `Unity -batchmode -projectPath P -runTests -testPlatform PlayMode -testResults results.xml`. Don't add `-quit`; parse the NUnit XML, since exit codes aren't a reliable signal ([Unity docs: command-line reference](https://docs.unity.com/en-us/engine/7000.0/manual/programming-environment/test-framework-introduction/reference-command-line), [Test Framework 1.4](https://docs.unity3d.com/Packages/com.unity.test-framework@1.4/manual/reference-command-line.html)).
- [unity-mcp (CoplayDev)](https://github.com/CoplayDev/unity-mcp) exposes tests and builds to agents.

## Bug report template (have the agent write these)
```
Title: [Area] Symptom - when/where
Build: commit/sha, platform, config (Dev/Shipping), engine version
Steps (numbered, from a known save or seed):
Expected:
Actual: (with screenshot/video/log excerpt; frame number if known)
Frequency: x/10 attempts
Regression?: last known good build
Suspects: files/commits (agent's hypothesis, clearly labelled)
Test added: path::test_name (fails before fix, passes after)
```

## Regression discipline
1. Reproduce, then write a failing test, then fix, then watch the test pass, then run the full suite.
2. Seed all RNG in tests; record seeds in failures.
3. Golden screenshots or numeric pose checks for visual systems, with a tolerance.
4. Perf regressions: track frame-time p99 in CI on a fixed scene (see `level-streaming-and-performance`).
5. Keep a "false green" canary: one test that must fail, to prove the runner reports failures.

## Example prompts
- "Use game-bug-testing-qa. Set up GdUnit4 headless in GitHub Actions for this Godot 4 project, failing the job if the test count drops."
- "Write an Unreal functional test map that checks the player can't clip through the boss arena walls, and a Gauntlet command to run it on a packaged build."
- "Turn this player report into a repro report and a failing PlayMode test."
