# FR-777 SysEx: clean-room decode notes

Future Retro does not publish the 777's SysEx byte layout; the 2026 Operation Manual
documents only that dumps exist, that the third header byte is the Device ID, and
that legacy (original 777) banks can be imported. Everything below was worked out from
two real dump files (a pattern bank and a song dump) by framing analysis, bit statistics
and musical plausibility. No firmware or code was examined.

## Framing (certain)

| Message | Bytes | Layout |
|---|---|---|
| Header | 11 | `F0 07 <dev> 77 <kind> 10 00 00 <blocks> 00 F7` (`kind` 00 = patterns, 01 = songs; `blocks` = 4 KB units) |
| Data   | 593 | `F0 07 <dev> 77 <idx> <586 packed> <chk> F7` |

The packing is **7-in-8**: 7 data bytes, then one byte that carries their top bits
(bit *k* goes to data byte *k*). 586 packed bytes therefore give 512 decoded bytes. The
checksum algorithm is unknown, so it is not validated.

* Pattern bank: 16 data messages = 8192 bytes = **256 patterns × 16 steps × 2 bytes**.
* Song dump: 224 messages = 114 688 bytes = 16 songs × 7168 bytes. It is detected, but
  not imported in v0.1.1.

## Step bytes (best-effort)

| Field | Bits | Confidence |
|---|---|---|
| Pitch | byte 0, bits 0–4 = semitone above C; bit 7 = +1 octave | high (gives coherent bass lines) |
| Gate  | byte 1, bit 3 | high (rests line up with musical phrasing) |
| Accent| byte 1, bit 7 | medium–high (≈ 25 % density, typical) |
| Slide | byte 1, bit 0 | medium (sparse, before pitch changes) |
| Other | bytes 0/1, remaining bits | unmapped: they look like pattern-level data (length/time-base) |

Photon maps 777 pitch 0 to its C2 (MIDI 36). Octaves above +2 fold down to stay inside
the panel's ±2 octave range.

## In the plugin

* `Source/seq/Bank777Data.cpp` holds the 8192 decoded bytes of the supplied pattern
  bank. It appears in the library as **777 Patterns** (all 256 are non-empty, and 251
  are unique).
* **IMPORT .SYX** runs on the message thread, so it never touches the audio thread. It
  accepts any pattern-bank dump and puts it in the **Imported** category, saved with
  the session. Malformed or song files are reported with a message, never a crash.
* `PhotonDspTest` checks the built-in bank: all 256 patterns decode, pattern 1 step 1
  has the expected pitch, gate and accent, and a malformed file is rejected.
