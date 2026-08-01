/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_0664 at 174e:0664
 * Census entries: 0F5E:0664
 */


undefined2 __cdecl16far FUN_174e_0664(int param_1,int param_2,int param_3,int param_4,int param_5)

{
  bool bVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  bool bVar5;
  undefined2 uVar6;
  int local_14;
  int local_12;
  undefined2 local_10;
  int local_c;
  int local_a;
  int local_8;
  int local_6;
  
  uVar6 = 0x4fe3;
  iVar2 = FUN_174e_2374(param_1,param_2,0x4fe3);
  if ((iVar2 != 0) && (iVar2 = FUN_174e_2374(param_3,param_4,uVar6), iVar2 != 0)) {
    bVar1 = false;
    iVar2 = FUN_174e_0573(0x14);
    if (DAT_5057_0120 < 10) {
      local_10 = 200;
    }
    else if (DAT_5057_0120 < 0x14) {
      local_10 = 400;
    }
    else {
      local_10 = 2000;
    }
    local_a = 0;
    local_8 = 0;
    while( true ) {
      local_12 = param_4 - param_2;
      local_14 = param_3 - param_1;
      if ((local_14 == 0) && (local_12 == 0)) {
        return 0;
      }
      iVar3 = FUN_174e_094e(param_1,param_2);
      iVar4 = local_8;
      if ((((iVar3 != 0) && (bVar1)) &&
          (bVar5 = local_a == 0, local_a = param_1, iVar4 = param_2, bVar5)) &&
         (iVar4 = param_2, local_8 == 0)) {
        FUN_1d01_000d(param_1,param_2,DAT_5057_0120);
        iVar4 = param_2;
      }
      local_8 = iVar4;
      uVar6 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      if (((bVar1) && (param_5 != 0)) &&
         (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) == param_5)) break;
      if ((!bVar1) && (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) == 3)) {
        bVar1 = true;
      }
      if ((((bVar1) && (iVar4 = FUN_174e_0573(local_10), iVar4 < 2)) &&
          (*(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) == 3)) &&
         (iVar4 = FUN_174e_094e(param_1,param_2), iVar4 != 0)) {
        FUN_1d01_000d(param_1,param_2,DAT_5057_0120);
      }
      if (bVar1) {
        FUN_1af5_0a30(param_1,param_2,DAT_5057_0120);
      }
      if ((iVar2 < 2) && (bVar1)) {
        for (local_6 = 0; local_6 < 2; local_6 = local_6 + 1) {
          do {
            local_c = FUN_174e_0573(9);
          } while (local_c == 5);
          while (iVar4 = FUN_174e_2374(*(int *)(local_c * 2 + 0x24) + param_1,
                                       *(int *)(local_c * 2 + 0x10) + param_2), iVar4 == 0) {
            do {
              local_c = FUN_174e_0573(9);
            } while (local_c == 5);
          }
          FUN_1af5_0a63(*(int *)(local_c * 2 + 0x24) + param_1,
                        *(int *)(local_c * 2 + 0x10) + param_2,DAT_5057_0120);
        }
      }
      if ((local_12 == 0) || ((local_14 * 2) / local_12 != 0)) {
        iVar4 = local_14;
        if (local_14 < 0) {
          iVar4 = -local_14;
        }
        param_1 = param_1 + local_14 / iVar4;
      }
      if ((local_14 == 0) || ((local_12 * 2) / local_14 != 0)) {
        iVar4 = local_12;
        if (local_12 < 0) {
          iVar4 = -local_12;
        }
        param_2 = param_2 + local_12 / iVar4;
      }
    }
    FUN_1d01_000d(local_a,local_8,DAT_5057_0120);
  }
  return 0;
}

