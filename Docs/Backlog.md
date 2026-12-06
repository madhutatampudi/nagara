# NAGARA backlog

Ideas the owner wants kept for later. Not scheduled; each needs the owner's go-ahead before work starts. Newest first.

## Placeholder voice lines with text-to-speech (owner, 2026-12-07)
- **What:** generate scratch voice-over on the PC from written lines (barks, narrator, boss lines) to test timing and feel before real voice actors. Baked to ordinary audio files, so no runtime cost.
- **Tools (free, open source, on-device):** Chatterbox TTS (Resemble AI, 350M/500M) or Qwen 3 TTS (0.6B), both listed on NVIDIA ACE for Games (https://developer.nvidia.com/ace-for-games).
- **When:** once there is written dialogue to voice.
- **Rules:** run at dev time only, not in the shipped game. Clone only voices we have the rights to (e.g. the owner's own). Downloads need the owner's OK. Lines stay owner-approved; no AI-improvised dialogue.
- **Not doing (decided 2026-12-07):** ACE runtime LLM NPCs and speech recognition. Reasons: no VRAM left on a 4 GB 3050 Ti, the plugins list UE 5.4-5.7 (we're on 5.8), no mobile support, and story control stays with the owner.
- **Maybe later:** Audio2Face (audio to facial animation, baked) for cutscenes, if characters get facial blendshapes.
