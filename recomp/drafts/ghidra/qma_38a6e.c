/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_4874_032e at 4874:032e
 * Census entries: 4084:032E
 */


undefined2 __cdecl16far FUN_4874_032e(undefined4 param_1)

{
  undefined4 uVar1;
  undefined2 uVar2;
  
  FUN_174e_026e(DAT_5057_000e + DAT_6194_000e,5,0x4fe3);
  FUN_1000_11c6((DAT_5057_000e + DAT_6194_000e) * DAT_6194_098b,(DAT_6194_09a9 / 2 + 5) * 5);
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  uVar1 = *(undefined4 *)((int)param_1 + 0x14);
  uVar2 = FUN_3bd6_2296((int)param_1,uVar2,0x40a,*(undefined1 *)((int)uVar1 + 0x1b));
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0x1a3,0x626a,uVar2);
  FUN_4625_0d4c(DAT_6194_099d,6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
  return 0;
}

