/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_0ec2 at 174e:0ec2
 * Census entries: 0F5E:0EC2
 */


undefined2 __cdecl16far FUN_174e_0ec2(int param_1,int param_2)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  undefined2 local_6;
  undefined2 local_4;
  
  uVar6 = 0x4fe3;
  iVar1 = FUN_4eff_001e(0x4fe3);
  iVar3 = iVar1 % 5 + 4;
  local_4 = 0;
  for (iVar4 = 0; iVar4 <= iVar3; iVar4 = iVar4 + 1) {
    for (iVar5 = 0; iVar5 <= iVar3; iVar5 = iVar5 + 1) {
      if (iVar4 * iVar4 + iVar5 * iVar5 <= iVar3 * iVar3) {
        iVar2 = FUN_174e_2374(param_1 + iVar4,param_2 + iVar5);
        if (iVar2 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar4) * 400 + (param_2 + iVar5) * 8 + 6) ==
              2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 + iVar4,param_2 + iVar5,0);
        }
        iVar2 = FUN_174e_2374(param_1 - iVar4,param_2 + iVar5);
        if (iVar2 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 - iVar4) * 400 + (param_2 + iVar5) * 8 + 6) ==
              2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 - iVar4,param_2 + iVar5,0);
        }
        iVar2 = FUN_174e_2374(param_1 + iVar4,param_2 - iVar5);
        if (iVar2 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 + iVar4) * 400 + (param_2 - iVar5) * 8 + 6) ==
              2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 + iVar4,param_2 - iVar5,0);
        }
        iVar2 = FUN_174e_2374(param_1 - iVar4,param_2 - iVar5);
        if (iVar2 != 0) {
          if (*(int *)((int)DAT_5057_0108 + (param_1 - iVar4) * 400 + (param_2 - iVar5) * 8 + 6) ==
              2) {
            local_4 = 1;
          }
          FUN_1af5_0a63(param_1 - iVar4,param_2 - iVar5,0);
        }
      }
    }
  }
  if (iVar3 < 4) {
    local_6 = 1;
  }
  else {
    iVar3 = FUN_4eff_001e(uVar6);
    local_6 = iVar3 % (iVar1 % 5 + 1) + 1;
  }
  for (iVar1 = 0; iVar1 < local_6; iVar1 = iVar1 + 1) {
    for (iVar3 = 0; iVar3 < local_6; iVar3 = iVar3 + 1) {
      if (iVar1 * iVar1 + iVar3 * iVar3 <= local_6 * local_6) {
        iVar4 = FUN_174e_2374(param_1 + iVar1,param_2 + iVar3);
        if (iVar4 != 0) {
          FUN_1af5_0afe(param_1 + iVar1,param_2 + iVar3,8,0);
        }
        iVar4 = FUN_174e_2374(param_1 - iVar1,param_2 + iVar3);
        if (iVar4 != 0) {
          FUN_1af5_0afe(param_1 - iVar1,param_2 + iVar3,8,0);
        }
        iVar4 = FUN_174e_2374(param_1 + iVar1,param_2 - iVar3);
        if (iVar4 != 0) {
          FUN_1af5_0afe(param_1 + iVar1,param_2 - iVar3,8,0);
        }
        iVar4 = FUN_174e_2374(param_1 - iVar1,param_2 - iVar3);
        if (iVar4 != 0) {
          FUN_1af5_0afe(param_1 - iVar1,param_2 - iVar3,8,0);
        }
      }
    }
  }
  return local_4;
}

