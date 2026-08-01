/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_11bb at 174e:11bb
 * Census entries: 0F5E:11BB
 */


undefined2 __cdecl16far FUN_174e_11bb(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  undefined2 local_4;
  
  iVar1 = FUN_4eff_001e(0x4fe3);
  iVar6 = iVar1 % 6 + param_1 + 2;
  iVar1 = FUN_4eff_001e();
  iVar2 = FUN_4eff_001e();
  iVar7 = iVar2 % 6 + param_2 + 2;
  iVar2 = FUN_4eff_001e();
  iVar3 = (param_2 + -2) - iVar2 % 6;
  local_4 = 0;
  iVar2 = (param_1 + -2) - iVar1 % 6;
  for (iVar1 = iVar2; iVar5 = iVar3, iVar1 <= iVar6; iVar1 = iVar1 + 1) {
    for (; iVar5 <= iVar7; iVar5 = iVar5 + 1) {
      iVar4 = FUN_174e_2374(iVar1,iVar5);
      if (iVar4 != 0) {
        if (*(int *)((int)DAT_5057_0108 + iVar1 * 400 + iVar5 * 8 + 6) == 2) {
          local_4 = 1;
        }
        FUN_1af5_0a63(iVar1,iVar5,0);
      }
    }
  }
  iVar1 = FUN_174e_0573(iVar6 - param_1);
  iVar2 = FUN_174e_0573(param_1 - iVar2);
  param_1 = param_1 - iVar2;
  iVar2 = FUN_174e_0573(iVar7 - param_2);
  iVar3 = FUN_174e_0573(param_2 - iVar3);
  while (param_1 = param_1 + 1, iVar7 = param_2 - iVar3, param_1 <= (iVar6 - iVar1) + -1) {
    while (iVar7 = iVar7 + 1, iVar7 <= iVar2 + param_2 + -1) {
      iVar5 = FUN_174e_2374(param_1,iVar7);
      if (iVar5 != 0) {
        FUN_1af5_0afe(param_1,iVar7,8,0);
      }
    }
  }
  return local_4;
}

