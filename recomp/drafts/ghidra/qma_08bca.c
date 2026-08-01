/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_16ea at 174e:16ea
 * Census entries: 0F5E:16EA
 */


bool __cdecl16far FUN_174e_16ea(int param_1,int param_2,int param_3,int param_4)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  bool bVar5;
  undefined2 uVar6;
  int local_12;
  int local_10;
  int local_e;
  int local_a;
  int local_8;
  int local_6;
  
  uVar6 = 0x4fe3;
  bVar5 = false;
  if (param_3 == 0) {
    param_3 = FUN_174e_0573(0x12,0x4fe3);
    param_3 = param_3 / 2;
  }
  local_a = param_1;
  local_8 = param_2;
  if (param_4 == 0) {
    local_10 = FUN_174e_0573(10,uVar6);
    local_10 = local_10 + 10;
    local_e = FUN_174e_0573(10);
    local_e = local_e + 10;
  }
  else {
    local_10 = param_4 << 1;
    local_e = param_4;
  }
  iVar1 = *(int *)(param_3 * 2);
  iVar2 = FUN_174e_2374(param_1,param_2);
  if ((iVar2 != 0) &&
     (uVar6 = (undefined2)((ulong)DAT_5057_0108 >> 0x10),
     bVar5 = *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) == 2,
     *(int *)((int)DAT_5057_0108 + param_1 * 400 + param_2 * 8 + 6) != 2)) {
    FUN_1af5_0a63(param_1,param_2,DAT_5057_0120);
  }
  local_12 = 0;
  while( true ) {
    if (local_e <= local_12) {
      return bVar5;
    }
    iVar2 = *(int *)(iVar1 * 2 + 0x24) + local_a;
    iVar4 = *(int *)(iVar1 * 2 + 0x10) + local_8;
    local_6 = local_10 + local_12 * -2;
    while (local_6 + -2 != 0 && 1 < local_6) {
      iVar3 = FUN_174e_2374(iVar2,iVar4);
      if (iVar3 != 0) {
        uVar6 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
        if (*(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar4 * 8 + 6) == 2) {
          bVar5 = true;
        }
        if (*(int *)((int)DAT_5057_0108 + iVar2 * 400 + iVar4 * 8 + 6) != 2) {
          FUN_1af5_0a63(iVar2,iVar4,DAT_5057_0120);
        }
      }
      iVar2 = *(int *)(iVar1 * 2 + 0x24) + iVar2;
      iVar4 = *(int *)(iVar1 * 2 + 0x10) + iVar4;
      local_6 = local_6 + -2;
    }
    local_a = *(int *)(param_3 * 2 + 0x24) + local_a;
    local_8 = *(int *)(param_3 * 2 + 0x10) + local_8;
    iVar2 = FUN_174e_2374(local_a,local_8);
    if (iVar2 == 0) break;
    local_12 = local_12 + 1;
  }
  return bVar5;
}

