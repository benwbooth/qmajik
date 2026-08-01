/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_2504 at 174e:2504
 * Census entries: 0F5E:2504
 */


undefined2 __cdecl16far FUN_174e_2504(int param_1,int param_2,int param_3)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = 0x4fe3;
  for (iVar2 = param_1 + -5; iVar2 <= param_1 + 5; iVar2 = iVar2 + 1) {
    for (iVar3 = param_2 + -5; iVar3 <= param_2 + 5; iVar3 = iVar3 + 1) {
      iVar1 = FUN_174e_2374(iVar2,iVar3,uVar4);
      if ((iVar1 != 0) && (*(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar3 * 8 + 6) != 8)) {
        FUN_1af5_0afe(iVar2,iVar3,3,0);
      }
    }
  }
  for (iVar2 = param_1 + -4; iVar2 <= param_1 + 4; iVar2 = iVar2 + 1) {
    for (iVar3 = param_2 + -4; iVar3 <= param_2 + 4; iVar3 = iVar3 + 1) {
      iVar1 = FUN_174e_2374(iVar2,iVar3,uVar4);
      if ((iVar1 != 0) && (*(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar3 * 8 + 6) != 8)) {
        FUN_1af5_0a63(iVar2,iVar3,0);
      }
    }
  }
  if (DAT_5057_0120 == 1) {
    if (param_3 == 0) {
      FUN_1d01_000d(param_1,param_2 + 5,1);
    }
    else {
      FUN_1d01_000d(param_1,param_2 + -5,1);
    }
  }
  return 0;
}

