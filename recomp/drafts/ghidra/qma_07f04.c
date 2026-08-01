/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_0a24 at 174e:0a24
 * Census entries: 0F5E:0A24
 */


undefined2 __cdecl16far FUN_174e_0a24(int param_1,int param_2)

{
  bool bVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  undefined2 uVar9;
  undefined2 local_6;
  
  uVar9 = 0x4fe3;
  iVar2 = FUN_4eff_001e(0x4fe3);
  bVar1 = iVar2 % 0x1e < DAT_5057_0120;
  iVar2 = FUN_4eff_001e(uVar9);
  iVar2 = iVar2 % 7 + param_1 + 2;
  if (0x61 < iVar2) {
    iVar2 = 0x62;
  }
  iVar3 = FUN_4eff_001e(uVar9);
  iVar3 = (param_1 + -2) - iVar3 % 7;
  if (iVar3 < 1) {
    iVar3 = 1;
  }
  iVar4 = FUN_4eff_001e(uVar9);
  iVar4 = iVar4 % 7 + param_2 + 2;
  if (0x2f < iVar4) {
    iVar4 = 0x30;
  }
  iVar5 = FUN_4eff_001e(uVar9);
  iVar5 = (param_2 + -2) - iVar5 % 7;
  if (iVar5 < 1) {
    iVar5 = 1;
  }
  local_6 = 0;
  for (iVar7 = iVar3; iVar8 = iVar5, iVar7 <= iVar2; iVar7 = iVar7 + 1) {
    for (; iVar8 <= iVar4; iVar8 = iVar8 + 1) {
      if (*(int *)((int)DAT_5057_0108 + iVar7 * 400 + iVar8 * 8 + 6) == 2) {
        local_6 = 1;
      }
      FUN_1af5_0a63(iVar7,iVar8,0);
      if ((((bVar1) && (iVar3 < iVar7)) && (iVar7 < iVar2)) &&
         (((iVar5 < iVar8 && (iVar8 < iVar4)) && (iVar6 = FUN_4eff_001e(), iVar6 % 10 < 1)))) {
        FUN_1af5_0afe(iVar7,iVar8,8,0);
      }
    }
  }
  return local_6;
}

