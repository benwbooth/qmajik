/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_0229 at 31b3:0229
 * Census entries: 29C3:0229
 */


undefined2 __cdecl16far FUN_31b3_0229(undefined1 param_1,int param_2,int param_3)

{
  int iVar1;
  int local_6;
  int iStack_4;
  
  iVar1 = FUN_141d_1128(DAT_5057_0143,DAT_5057_0145,param_2,param_3,0x4fe3);
  if ((iVar1 != 0) && (iVar1 = FUN_141d_1a33(param_2,param_3), iVar1 == 1)) {
    for (local_6 = 0; local_6 < 3; local_6 = local_6 + 1) {
      FUN_1000_16bc(((param_2 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((param_3 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
      FUN_1000_11c6(((param_2 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((param_3 - DAT_5057_0116) + 1) * DAT_6194_09a3);
      DAT_5057_0060 = param_1;
      FUN_4625_0d4c(DAT_6194_0999,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
      for (iStack_4 = 1; iStack_4 < 0x3e81; iStack_4 = iStack_4 + 1) {
      }
      FUN_1000_16bc(((param_2 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((param_3 - DAT_5057_0116) + 1) * DAT_6194_09a3,DAT_5057_0110,DAT_5057_0112,0);
      FUN_1000_11c6(((param_2 - DAT_5057_0114) + 1) * DAT_6194_098b,
                    ((param_3 - DAT_5057_0116) + 1) * DAT_6194_09a3);
      DAT_5057_0060 = *(char *)((int)DAT_5057_013b + param_2 * 100 + param_3 * 2);
      if (DAT_5057_0060 != ' ') {
        FUN_4625_0d4c(0,0x60,(char *)s_broad_sword_50ae_43a2 + 5);
      }
      for (iStack_4 = 1; iStack_4 < 0x3e81; iStack_4 = iStack_4 + 1) {
      }
    }
  }
  return 0;
}

