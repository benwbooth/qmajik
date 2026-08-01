/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_0059 at 4874:0059
 * Census entries: 4084:0059
 */


undefined2 __cdecl16far FUN_4874_0059(void)

{
  FUN_174e_026e(DAT_5057_000e + DAT_6194_000e,1,0x4fe3);
  FUN_1000_11c6((DAT_5057_000e + DAT_6194_000e) * DAT_6194_098b,DAT_6194_09a9 / 2 + 5);
  if (DAT_5057_0120 == 1) {
    FUN_4625_0d4c(DAT_6194_099d,0x16c,0x626a);
  }
  else if (DAT_5057_0120 == 2) {
    FUN_4625_0d4c(DAT_6194_099d,0x177,0x626a);
  }
  else {
    FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x183,0x626a,
                  DAT_5057_0120);
    FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  }
  return 0;
}

