# RESUME - sound and music (branch claude/swarm-sound)

Status: code written, NOT compiled or run (lead builds). Files:
- Source/Nagara/Audio/ (new): NagaraAudioTypes.h (events, config row), NagaraAudioRules.h (pure: spec table, variation pick, music state machine), NagaraAudioSettings.h (config section), NagaraAudioSubsystem.h/.cpp (world subsystem + NagaraAudio:: hooks)
- Tests/NagaraAudioTests.cpp (Nagara.Audio.*), Tools/Python/import_audio.py, Docs/AudioEvents.md, Config/DefaultGame.ini (new section at the end), Nagara.Build.cs (+ "Nagara/Audio" include path)
- One-line hooks: NagaraCombatComponent.cpp (BindHero, HeroHit, Finisher, Dodge, OutOfBreath), NagaraEnemy.cpp (tell, swing, death), NagaraBoss.cpp (charge, stun, spore, rope snap), UI/NagaraButton.cpp (click, hover)
Next if resuming: build; fix compile errors; run `Automation RunTests Nagara.Audio`; drop WAVs per Docs/AudioEvents.md and run import_audio.py.
