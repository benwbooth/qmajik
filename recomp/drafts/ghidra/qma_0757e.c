/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_009e at 174e:009e
 * Census entries: 0F5E:009E
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined2 __cdecl16far FUN_174e_009e(void)

{
  int iVar1;
  int iVar2;
  
  if (DAT_6194_0016 == 0) {
    DAT_5057_0139 = DAT_5057_0139 + -1;
    FUN_1000_220c(0,DAT_6194_09a9 / 2 + (DAT_5057_000c + 1) * DAT_6194_09a3 + 5,
                  DAT_6194_098b * DAT_6194_098d,
                  (DAT_5057_000c + 1) * DAT_6194_09a3 + (DAT_6194_09a9 / 2 + 5) * 5 + -2,
                  DAT_5057_0104,_DAT_5057_0106,0x4fe3);
    FUN_1000_16bc(0,(DAT_5057_000c + 1) * DAT_6194_09a3,DAT_5057_0104,_DAT_5057_0106,0);
    iVar1 = DAT_509f_0014;
    if (DAT_6194_0971 == 2) {
      iVar1 = DAT_509f_0014 << 1;
    }
    for (iVar2 = 0; iVar2 < iVar1 + 3; iVar2 = iVar2 + 1) {
      FUN_1000_16bc(DAT_6194_0993 * iVar2 + DAT_6194_0993,
                    (DAT_5057_000c + 1) * DAT_6194_09a3 + (DAT_6194_09a9 / 2 + 5) * 4,DAT_5057_0100,
                    _DAT_5057_0102,0);
    }
  }
  else {
    do {
      FUN_1000_11c6(DAT_6194_0993,(DAT_5057_000c + 1) * DAT_6194_09a3 + (DAT_6194_09a9 / 2 + 5) * 4)
      ;
      FUN_4625_0d4c(DAT_6194_099d,0x97,(char *)s_stiletto_50ae_43ed + 2);
      iVar1 = FUN_141d_3114();
    } while (iVar1 != 0x20);
    FUN_174e_0007();
  }
  return 0;
}

