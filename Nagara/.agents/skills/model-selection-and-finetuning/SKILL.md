---
name: model-selection-and-finetuning
description: Use when choosing an AI model for a game task (NPC dialogue, content generation, classification, voice) or fine-tuning one with free tooling (Hugging Face TRL/PEFT, Unsloth, Colab), including dataset building, LoRA settings, quantisation for shipping (GGUF/llama.cpp) and evaluation.
---

# Model selection and fine-tuning for games

## First decide whether you need a model at runtime at all
- **Offline generation** (dev-time drafts of lore, barks, item text): use any capable model, then have a human edit. No shipping cost, but it needs Steam disclosure if the text ships ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey)).
- **Runtime NPCs:** latency, VRAM and cost dominate, and you need safety for live content (Steam asks how you prevent illegal output from live-generated content, same source). Gemma3NPC states its aim plainly: extend scripted NPCs, not replace them ([HF blog](https://huggingface.co/blog/chimbiwide/gemma3npc)).

## Selection checklist
1. Target hardware: the player's minimum spec. A local model shares VRAM with the game.
2. Latency budget per line (time to first token) and the tokens per reply you need.
3. Licence: check the model card for commercial use and redistribution of weights inside a game build.
4. Size: small models (about 1-4B, quantised) are the practical start for on-device NPCs. Example as of the cited pages (model names date fast; re-check the model card): Gemma3NPC is a fine-tune of Gemma 3n E4B, shipped as fp16 plus 4- and 8-bit GGUF for llama.cpp embedding (same HF blog); its successor is [Gemma4NPC-E4B](https://huggingface.co/chimbiwide/Gemma4NPC-E4B).
5. Prompt first: a well-built persona prompt often beats an early fine-tune ([abratabia](https://www.abratabia.com/llm-npcs/prompting-npcs.php)). Fine-tune when the prompt can't hold voice, length or format, or when you need a smaller model.

## Fine-tuning on free or low-cost tooling
- **Stack:** Hugging Face TRL `SFTTrainer` ([docs](https://huggingface.co/docs/trl/sft_trainer)) plus PEFT LoRA ([docs](https://huggingface.co/docs/peft/index)), or Unsloth on Colab, which documents Colab setup and free-T4 notebooks ([Unsloth Colab](https://unsloth.ai/docs/get-started/install/google-colab)).
- **Recipe (QLoRA):** 4-bit base, LoRA on the attention and MLP projections, the model's own chat template, and train on responses only. Export the adapter, then merge and quantise to GGUF for llama.cpp. Rank (16 is a common starting value) and quant level (Q4_K_M is a common size/quality point) are tuning choices, not rules; take current defaults from the Unsloth/TRL docs.
- **Data:** multi-turn dialogues that carry character name, bio, location, mood and quest context. Gemma3NPC combined the PIPPA role-play set with a synthetic NPC set, and **discarded** a filtered variant because it performed worse; they note the risk of mature content and offer a filtered model ([HF blog](https://huggingface.co/blog/chimbiwide/gemma3npc)). Check the licence of every dataset.
- **Cost reality:** one project's reported total, not a benchmark: Gemma3NPC spent about $21.56 (Colab, a little Gemini API use, HF Pro), so near-free but not zero (same source). Per Madhu's rules: no paid services without asking.

## Evaluation (don't skip)
- Held-out persona tests: 50+ diverse prompts per character, including off-topic, jailbreak ("ignore your instructions"), lore questions they shouldn't know, and very short inputs ([abratabia](https://www.abratabia.com/llm-npcs/prompting-npcs.php)).
- Repetition metrics: catchphrase rate per 100 turns. Phase Space's fixes brought signature lines to 8-15% in their test; use that as a reference point, not a universal target ([Phase Space](https://phasespace.co/blog/why-your-llm-npcs-sound-the-same/)).
- Format adherence: valid JSON or tool calls if the game parses them.
- Latency and VRAM on the minimum spec, measured with the game running.
- Compare against a prompt-only baseline; if the fine-tune doesn't beat it, don't ship it.

## Free model discovery
Hugging Face Hub search filtered by task, licence and size; read the model card's licence, intended use and limitations. Prefer models whose card states training data and evaluation.

## Example prompts
- "Use model-selection-and-finetuning. Our NPCs must run on a GTX 1660 alongside the game. Shortlist 3 open models with licences and a test plan."
- "Write a Colab-ready Unsloth QLoRA script for our npc_dialogues.jsonl (chat format), train on responses only, then export GGUF."
- "Build an eval harness: 60 adversarial persona prompts plus a catchphrase-rate metric, comparing base+prompt against the fine-tune."
