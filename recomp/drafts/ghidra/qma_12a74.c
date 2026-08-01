/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_02c4 at 227b:02c4
 * Census entries: 1A8B:02C4
 */


undefined2 __cdecl16far FUN_227b_02c4(int param_1)

{
  int iVar1;
  int iVar2;
  
  if (DAT_6194_0971 == 2) {
    FUN_1000_0f28(0,0x4fe3);
    FUN_1000_17ab(0,2);
    FUN_1000_19b0(1,1,1,1);
    FUN_1000_17ec(0,0,0);
    FUN_1000_19b0(DAT_6194_0128,DAT_6194_012c,DAT_6194_012a,DAT_6194_012e);
    FUN_1000_17ec(0,0,0);
    FUN_4874_0059();
    FUN_4874_000a(DAT_5057_0143,DAT_5057_0145);
    FUN_141d_1816(DAT_5057_0114,DAT_5057_0116,1);
  }
  else {
    for (iVar1 = 0; iVar1 < param_1; iVar1 = iVar1 + 1) {
      for (iVar2 = 0; iVar2 < 0x18; iVar2 = iVar2 + 1) {
        FUN_1000_16bc((iVar2 + 1) * DAT_6194_098b,(iVar1 + 1) * DAT_6194_09a3,DAT_5057_0110,
                      DAT_5057_0112,0);
        DAT_5057_0060 = *(char *)(iVar2 * 0x28 + iVar1 * 2 + 0xec6);
        if (DAT_5057_0060 != ' ') {
          FUN_1000_11c6((iVar2 + 1) * DAT_6194_098b,(iVar1 + 1) * DAT_6194_09a3);
          FUN_4625_0d4c(*(int *)(iVar2 * 0x28 + iVar1 * 2 + 0xec6) >> 8,0x60,
                        (char *)s_broad_sword_50ae_43a2 + 5);
        }
      }
    }
  }
  return 0;
}

