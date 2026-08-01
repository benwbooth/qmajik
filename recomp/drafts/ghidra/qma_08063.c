/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_0b83 at 174e:0b83
 * Census entries: 0F5E:0B83
 */


undefined2 __cdecl16far FUN_174e_0b83(int param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  int iVar3;
  int unaff_DI;
  undefined2 uVar4;
  int local_8;
  undefined2 local_4;
  
  uVar4 = 0x4fe3;
  iVar2 = FUN_4eff_001e(0x4fe3);
  if (iVar2 % 0x14 < 0x13) {
    iVar2 = FUN_4eff_001e(uVar4);
    local_8 = iVar2 % 6 + 4;
  }
  else {
    iVar2 = FUN_4eff_001e(uVar4);
    local_8 = iVar2 % 10 + 10;
  }
  local_4 = 0;
  iVar2 = FUN_4eff_001e(uVar4);
  bVar1 = iVar2 % 0x1e < DAT_5057_0120;
  for (iVar2 = 0; iVar2 <= local_8; iVar2 = iVar2 + 1) {
    for (unaff_DI = 0; unaff_DI <= local_8; unaff_DI = unaff_DI + 1) {
      if (iVar2 * iVar2 + unaff_DI * unaff_DI <= local_8 * local_8) {
        iVar3 = FUN_174e_2374(param_1 + iVar2,param_2 + unaff_DI);
        if (iVar3 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar2) * 400 + (param_2 + unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 + iVar2,param_2 + unaff_DI,0);
        }
        iVar3 = FUN_174e_2374(param_1 - iVar2,param_2 + unaff_DI);
        if (iVar3 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 - iVar2) * 400 + (param_2 + unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 - iVar2,param_2 + unaff_DI,0);
        }
        iVar3 = FUN_174e_2374(param_1 + iVar2,param_2 - unaff_DI);
        if (iVar3 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar2) * 400 + (param_2 - unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 + iVar2,param_2 - unaff_DI,0);
        }
        iVar3 = FUN_174e_2374(param_1 - iVar2,param_2 - unaff_DI);
        if (iVar3 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 - iVar2) * 400 + (param_2 - unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 - iVar2,param_2 - unaff_DI,0);
        }
      }
    }
  }
  if (((bVar1) && (iVar2 < local_8)) && (unaff_DI < local_8)) {
    iVar3 = FUN_174e_2374(param_1 + iVar2,param_2 + unaff_DI);
    if ((iVar3 != 0) && (iVar3 = FUN_4eff_001e(), iVar3 % 10 < 1)) {
      FUN_1af5_0afe(param_1 + iVar2,param_2 + unaff_DI,8,0);
    }
    iVar3 = FUN_174e_2374(param_1 - iVar2,param_2 + unaff_DI);
    if ((iVar3 != 0) && (iVar3 = FUN_4eff_001e(), iVar3 % 10 < 1)) {
      FUN_1af5_0afe(param_1 - iVar2,param_2 + unaff_DI,8,0);
    }
    iVar3 = FUN_174e_2374(param_1 + iVar2,param_2 - unaff_DI);
    if ((iVar3 != 0) && (iVar3 = FUN_4eff_001e(), iVar3 % 10 < 1)) {
      FUN_1af5_0afe(param_1 + iVar2,param_2 - unaff_DI,8,0);
    }
    iVar3 = FUN_174e_2374(param_1 - iVar2,param_2 - unaff_DI);
    if ((iVar3 != 0) && (iVar3 = FUN_4eff_001e(), iVar3 % 10 < 1)) {
      FUN_1af5_0afe(param_1 - iVar2,param_2 - unaff_DI,8,0);
    }
  }
  return local_4;
}

