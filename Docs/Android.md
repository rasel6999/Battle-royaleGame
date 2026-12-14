# Android setup (Project Settings)

Lyra project repo-te ana-r por, editor-e ei settings din. UE version bhede label ektu alada hote pare.

> Ei file ekhono kono phone-e test kora hoyni.

---

## 1. Platforms → Android

**Edit → Project Settings → Platforms → Android**

| Setting | Value |
|---|---|
| Android Package Name | `com.rasel.battleroyale` (nijer moto din, pore bodlano kothin) |
| Application Display Name | Apnar game-er naam |
| Minimum SDK Version | `26` (Android 8+) |
| Target SDK Version | `35` (Google Play-r jonno lagbe) |
| Support arm64 | ✅ |
| Support x86_64 | ❌ (phone-e lage na, build choto hoy) |
| Support Vulkan | ✅ (Android 10+ phone) |
| Support OpenGL ES 3.2 | ✅ (puran phone-er jonno) |
| Orientation | Sensor Landscape |
| Fullscreen Immersive | ✅ |
| Generate bundle (AAB) | ✅ Play Store-e upload korte |
| Package game data inside .apk | ❌ (OBB/App Bundle use hobe) |

Prothom bar "Configure Now" ba "Accept SDK License" button thakle click korun.

**Platforms → Android SDK**: SDK, NDK ar Java path auto set na hole `SetupAndroid.bat` abar chalan, tarpor editor restart.

## 2. Texture format

**Platforms → Android → Build** ba Cook settings-e shudhu **ASTC** rakhun. Sob format rakhle build onek boro hoy.

## 3. Graphics (mobile-er jonno)

**Project Settings → Engine → Rendering**

- Mobile Shading: **Forward** (shosta ar druto)
- Mobile HDR: Lyra-r default-ei rakhun (off korle post-process effect chole jay)
- Mobile MSAA: 2x ba off
- Nanite ar Lumen mobile-e chole na, map banate egulo use korben na.

Lyra-r nijer Device Profile ar scalability ache. Shuru-te phone-e **Low/Medium** graphics test korun, target 30 fps.

## 4. Touch control

Lyra-te mobile-er jonno on-screen joystick ar touch button widget ready ache. Content Browser-e `Joystick` ba `Touch` likhe search korle paben. Notun kore banate hobe na, shudhu:

1. Phone-e (ba editor-e **Mobile Preview** diye) game chalan, joystick dekha jacche kina check korun.
2. Na dekhle: Project Settings → Engine → Input → **Always Show Touch Interface** ✅ diye editor-e test korun.
3. Fire, jump, crouch button Lyra-r touch widget-e ache. Notun button lagle oi widget duplicate kore jog korun.
4. **Pickup button lagbe na**: `BRPickup` default-e chhuilei tule ney (`Auto Pickup` ✅).

## 5. Phone-e chalano

1. Phone-e Developer Options → **USB debugging** on, USB diye PC-te lagan.
2. Editor-er **Platforms** menu → Android → apnar phone → **Launch**.
3. Prothom launch-e shader compile-e onek shomoy lagbe.
4. Crash hole: Platforms → Android → Package Project kore `.apk` banan, tarpor `adb logcat` output pathan.

## 6. Play Store-er limit (mone rakhun)

- Base module max 500 MB, prottek asset pack 1.5 GB.
- Shuru-te map choto rakhle base-ei hoye jabe.
