"""NAGARA - reparent the hero anim blueprint to the C++ humanize layer (Grok Bot, 2026-11-17). Reproducible.
EW_ABP_Unarmed's graph and variables are untouched; only its parent class changes from AnimInstance to
NagaraHeroAnimInstance, whose proxy adds the eased procedural gait layer after the graph evaluates."""
import unreal
def log(m): unreal.log("NAGARA: " + str(m))
P = "/Game/Characters/EternalWarrior/Anims/EW_ABP_Unarmed"
abp = unreal.load_asset(P)
parent = unreal.NagaraHeroAnimInstance
cur = abp.generated_class().get_super_class() if hasattr(abp.generated_class(), "get_super_class") else None
log("ABP parent before: %s" % cur)
ok = unreal.BlueprintEditorLibrary.reparent_blueprint(abp, parent)
unreal.BlueprintEditorLibrary.compile_blueprint(abp)
unreal.EditorAssetLibrary.save_loaded_asset(abp, False)
cdo = unreal.get_default_object(abp.generated_class())
log("ABP reparented=%s, is humanize class=%s" % (ok, isinstance(cdo, unreal.NagaraHeroAnimInstance)))
log("DONE")
