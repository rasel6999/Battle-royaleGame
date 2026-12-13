# Battle-royaleGame

Nijer original 3D battle royale game, Unreal Engine 5 + Epic-er Lyra Starter Game base, prothome Android-er jonno.

Ei repo-te ekhon ache **BRCore** plugin (C++): match flow, shrinking safe zone, loot spawn ar drop/glide. Lyra-r file ekhane nai, oigulo apni Epic theke download kore ei folder-e boshaben (nicher step).

> **Note:** Code cloud-e lekha, ekhono compile kora hoyni. Prothom build-e error asle error-er text ta din, fix kore debo.

---

## Ki ki ache

| File | Kaj |
|---|---|
| `BRMatchManager` | Lobby wait → countdown → drop → zone start → shesh jon bachle win. Loot spawn-o eta kore. |
| `BRSafeZone` | Stage-wise shrink hoya circle. Baire thakle damage (Lyra GAS damage effect ba normal damage). |
| `BRLootPoint` | Map-e loot-er jayga mark kore. |
| `BRGlideComponent` | Drop-er somoy dhire dhire pora ar steer kora. Mati chhuile nije bondho hoy. |

Sob class Blueprint theke config kora jay (Details panel-e `BR|...` category).

---

## 1. PC setup (ekbar)

Puro step [Battle royale game plan](https://claude.ai/artifact/4VhXfZibWYaiB68a7D7HD3) doc-e ache. Choto kore:

1. Epic Games Launcher → latest UE5 install, **Android** target platform tick.
2. Visual Studio 2026 Community, "Game development with C++" workload.
3. Android Studio Koala 2024.1.2 Patch 1 → SDK Manager → Android SDK Command-line Tools.
4. `Engine/Extras/Android/SetupAndroid.bat` chalan, PC restart.
5. Git ar Git LFS install, tarpor ekbar: `git lfs install`

---

## 2. Repo + Lyra ek folder-e ana

```bat
git clone https://github.com/rasel6999/Battle-royaleGame.git C:\Dev\BattleRoyaleGame
```

1. Fab-e **Lyra Starter Game** "Add to My Library".
2. Launcher → Library → Lyra diye project create, **alada folder-e** (jemon `C:\Dev\LyraTemp`).
3. `C:\Dev\LyraTemp`-er sob file `C:\Dev\BattleRoyaleGame`-e copy korun. `Binaries`, `Intermediate`, `Saved`, `DerivedDataCache` copy korben na. `Plugins` folder merge hobe (Lyra-r plugin + BRCore).
4. `.uproject` file-e right click → **Generate Visual Studio project files**.
5. `.uproject` double click → "rebuild modules?" → **Yes**. Prothom build-e onek shomoy lagbe.
6. Editor-e Edit → Plugins → "BR Core" enabled kina dekhun.
7. Commit ar push:

```bat
git add .
git commit -m "Add Lyra base project"
git push
```

Repo **private** rakhben, karon Lyra-r content Epic-er.

---

## 3. Editor-e lagano

1. **Experience:** Lyra-r Elimination (team deathmatch) experience duplicate korun. Auto respawn-er ability ta bad din, jate mara gele ar fire na ase. (Naam UE version bhede ektu alada hote pare.)
2. **Map:** Notun choto map banan. World Settings → Default Gameplay Experience = upore banano experience.
3. **Safe zone:** `BRSafeZone` theke Blueprint child banan. `ZoneMesh`-e engine-er Cylinder mesh ar ekta translucent material din. Map-er center-e rakhun.
   - `Damage Effect` = Lyra-r damage GameplayEffect
   - `Damage Set By Caller Tag` = `SetByCaller.Damage`
   - Damage na lagle Blueprint-e `Apply Zone Damage` override kore Lyra-r moto damage din.
4. **Match manager:** `BRMatchManager` map-e rakhun. `Safe Zone` = upore rakha zone. `Loot Table`-e weapon/heal pickup Blueprint gula din.
5. **Loot point:** `BRLootPoint` map-er building/rasta-y onek gula rakhun.
6. **Player character:** Lyra hero Blueprint-er child banan (experience-er pawn data-te seta din):
   - `BRGlideComponent` add korun.
   - Lyra Health component-er **On Death Started** event → `Switch Has Authority` (Authority) → `Get Actor Of Class (BRMatchManager)` → `Report Eliminated (Get Controller)`.
7. **HUD:** Widget-e `BRMatchManager` → `Get Phase`, `Get Alive Count`, `Get Countdown Remaining`; `BRSafeZone` → `Get Phase Time Remaining`.

---

## 4. Test

- PC-te: Play → Number of Players 2-3, Net Mode **Play As Listen Server**.
- Taratari test-er jonno `Min Players To Start` = 1, ba Blueprint theke `Force Start Match`.
- Phone-e: Platforms menu → apnar phone → Launch. Graphics low, Lumen/Nanite off.

---

## Ekhono ja nai (porer kaj)

- Touch control (joystick, fire, pickup)
- Inventory UI (Lyra-r quickbar/inventory use hobe)
- Nijer map, character, UI art
- Dedicated server build (source engine lagbe)

---

## Original rakhar niyom

Game-er naam, map, character, UI, sound sob nijer. Onno kono game-er naam, map, art ba UI copy kora hobe na.
