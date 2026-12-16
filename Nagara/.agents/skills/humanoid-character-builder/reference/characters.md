# Robot vs Zombie - Character Cards

## Style sentence (use in every prompt)
stylized toy 3D character, soft glossy vinyl-plastic finish, rounded chunky shapes, oversized head and mitten hands, big expressive eyes, hand-sculpted feel with subtle surface wear, warm studio lighting, mobile game asset

## Palette
| Role | Hex |
|---|---|
| Hero blue | #2F7BFF |
| Hero yellow-orange | #FFB21E |
| Hero trim (white) | #F4F6FA |
| Visor / dark face | #14182B |
| Robot eyes | #7DF9FF (Bolt), #B8FF6A (Sunny) |
| Zombie skin | #7FA65A (shadow #5E7F42) |
| Zombie clothes | #7B4FC9 |
| Zombie mouth | #2A1E2E |
| Zombie eyes | #FFF3B0 |
| Danger / minus gates | #FF4A4A |
| Reward / coins | #FFE14D |
| Plus gates | #39D5FF |
| Track | #D9DCE8 |

Budgets: hero 5-8k tris, zombie 2-4k, boss 10-15k. Textures 512-1024, one material per character where possible.
Negative list: no realistic skin, no gore/blood, no text or logos, no photoreal detail.

## SK_Bolt - blue robot hero
- Personality: brave squad leader, a bit of a show-off. Quirk: bent antenna.
- 1.40 m, head 0.44 m, medium chest, slim limbs.
- Face: dark visor, cyan eyes; emotions by eye shape: neutral ovals, determined flat-top, happy upside-down U, hurt X.
- Idle: chest up, blaster across body, small bounce. Weapon prop SM_BoltBlaster on hand_r socket.
- Prompt: <style sentence>, small friendly blue robot hero with white trim and orange joints, dark visor face with glowing cyan eyes, bent antenna, holding a toy blaster, front 3/4 view, T-pose, plain white background, full body, centered
- Anims: idle, run, shoot (upper-body layer), hit, death (ragdoll), victory.

## SK_Sunny - yellow robot hero
- Personality: cheerful heavy gunner, protective. Quirk: dented visor corner.
- 1.36 m, head 0.46 m, wide chest/hips, thick limbs. Lime eyes, rounder (friendlier).
- Idle: wide stance, sways. Weapon SM_SunnyCannon.
- Prompt: <style sentence>, chunky round yellow-orange robot with white trim and blue joints, dented dark visor with glowing lime eyes, holding a big toy cannon, front 3/4 view, T-pose, plain white background, full body, centered

## SK_ZombieShambler - basic enemy
- Personality: slow, confused, hungry. Quirk: one big eye, one small; overall strap dropped.
- 1.40 m, head 0.42 m, arms 1.1x. Shape keys JawOpen, Snarl, BlinkL, BlinkR.
- Idle: head forward, one shoulder dropped, arms reaching.
- Prompt: <style sentence>, cute-creepy toy zombie with green skin and purple overalls, one big eye and one small eye, slack jaw, arms reaching forward, front 3/4 view, T-pose, plain white background, full body, centered

## SK_ZombieRunner - fast enemy (variant axis: BUILD)
- Twitchy sprinter. Skinny, ripped sleeve. 1.50 m, narrow chest, thin limbs, arms 1.2x.
- Prompt: <style sentence>, skinny fast toy zombie with green skin and torn purple shirt, uneven eyes, hunched sprinting pose, front 3/4 view, T-pose, plain white background, full body, centered

## SK_ZombieBrute - tank enemy (variant axis: SIZE)
- Huge and stubborn. Tiny head on massive body. 1.85 m, chest 0.8 m, gorilla arms 1.35x.
- Prompt: <style sentence>, huge bulky toy zombie brute with green skin and purple vest, tiny head with uneven eyes, giant arms, front 3/4 view, T-pose, plain white background, full body, centered
