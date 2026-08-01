/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_1309 at 174e:1309
 * Census entries: 0F5E:1309
 */


undefined2 __cdecl16far FUN_174e_1309(int param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int unaff_DI;
  undefined2 local_4;
  
  iVar2 = FUN_4eff_001e(0x4fe3);
  iVar2 = iVar2 % 4 + 3;
  local_4 = 0;
  iVar3 = FUN_4eff_001e();
  bVar1 = iVar3 % 0x1e < DAT_5057_0120;
  iVar3 = FUN_174e_0573(3);
  for (iVar5 = 0; iVar5 <= iVar2; iVar5 = iVar5 + 1) {
    for (unaff_DI = 0; unaff_DI <= (iVar3 + 2) * iVar2; unaff_DI = unaff_DI + 1) {
      if (iVar5 * iVar5 + unaff_DI * unaff_DI <= iVar2 * iVar2) {
        iVar4 = FUN_174e_2374(param_1 + iVar5,param_2 + unaff_DI);
        if (iVar4 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar5) * 400 + (param_2 + unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 + iVar5,param_2 + unaff_DI,0);
        }
        iVar4 = FUN_174e_2374(param_1 - iVar5,param_2 + unaff_DI);
        if (iVar4 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 - iVar5) * 400 + (param_2 + unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 - iVar5,param_2 + unaff_DI,0);
        }
        iVar4 = FUN_174e_2374(param_1 + iVar5,param_2 - unaff_DI);
        if (iVar4 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar5) * 400 + (param_2 - unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 + iVar5,param_2 - unaff_DI,0);
        }
        iVar4 = FUN_174e_2374(param_1 - iVar5,param_2 - unaff_DI);
        if (iVar4 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 - iVar5) * 400 + (param_2 - unaff_DI) * 8 + 6)
              == 2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 - iVar5,param_2 - unaff_DI,0);
        }
      }
    }
  }
  if (((bVar1) && (iVar5 < iVar2)) &&
     (iVar2 = (iVar3 + 2) * iVar2, iVar2 - unaff_DI != 0 && unaff_DI <= iVar2)) {
    iVar2 = FUN_174e_2374(param_1 + iVar5,param_2 + unaff_DI);
    if ((iVar2 != 0) && (iVar2 = FUN_4eff_001e(), iVar2 % 10 < 1)) {
      FUN_1af5_0afe(param_1 + iVar5,param_2 + unaff_DI,8,0);
    }
    iVar2 = FUN_174e_2374(param_1 - iVar5,param_2 + unaff_DI);
    if ((iVar2 != 0) && (iVar2 = FUN_4eff_001e(), iVar2 % 10 < 1)) {
      FUN_1af5_0afe(param_1 - iVar5,param_2 + unaff_DI,8,0);
    }
    iVar2 = FUN_174e_2374(param_1 + iVar5,param_2 - unaff_DI);
    if ((iVar2 != 0) && (iVar2 = FUN_4eff_001e(), iVar2 % 10 < 1)) {
      FUN_1af5_0afe(param_1 + iVar5,param_2 - unaff_DI,8,0);
    }
    iVar2 = FUN_174e_2374(param_1 - iVar5,param_2 - unaff_DI);
    if ((iVar2 != 0) && (iVar2 = FUN_4eff_001e(), iVar2 % 10 < 1)) {
      FUN_1af5_0afe(param_1 - iVar5,param_2 - unaff_DI,8,0);
    }
  }
  return local_4;
}

