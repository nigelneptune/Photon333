# 777 / 303 hardware mods in Photon 333

These are software versions of well-known circuit mods to the 777 / 303 family. They are
behaviour models, not copies of any circuit board or firmware. All default to off, so
patches sound stock unless you switch a mod on.

| Mod | Hardware idea | Photon control | Model |
|---|---|---|---|
| Manual glide | Push-button that forces slide | **MAN SLIDE** (hold) | Every note played while held is a slide |
| Zero glide | Glide time set to zero | **ZERO GLIDE** | Slides become legato jumps: no glide, no retrigger |
| Hard sync | VCO sync | **SYNC** (Osc B) | Already present since v0.1.0 |
| Pre-filter overdrive | Drive pot ahead of the filter ("Devilfish"-style) | **Pre Drive** | Asymmetric soft clip before the filter, gain `1 + 12·d²`, small make-up |
| Env Mod increase | Lower resistor on the env-mod pot (220k → 150k) | **ENV MOD+** | Filter envelope depth × 1.47 |
| Accent increase | Lower resistor on accent-to-VCF (100k → 47k) | **ACCENT+** | Accent filter sweep × 2.1 |
| Accent / filter decay pot | Pot replacing the fixed accent decay | **Acc Flt Decay** | 20–1000 ms, default 200 ms |
| Manual accent | Push-button that forces accent | **MAN ACCENT** (hold) | Every note played while held is accented |
| Rubberduck | Capacitor on the env-mod pot wiper | **Rubberduck** | Slew on the envelope CV, strongest at low Env Amount ("whoop / quack") |
| VCA overdrive | Driving the VCA chip | **Overdrive** (post-filter) | Existing stage, now fed by a VCA that no longer re-plucks on legato |

Not modelled: external CV inputs to the filter (a plugin has no jacks; use the LFO or MIDI
Learn instead).
