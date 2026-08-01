/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_2296 at 3bd6:2296
 * Census entries: 33E6:2296
 */


int __cdecl16far FUN_3bd6_2296(undefined4 param_1,int param_2,int param_3)

{
  undefined2 *puVar1;
  undefined4 *puVar2;
  int *piVar3;
  undefined4 *puVar4;
  bool bVar5;
  int iVar6;
  int iVar7;
  undefined2 uVar8;
  undefined2 uVar9;
  int local_12;
  undefined4 *local_e;
  int iStack_c;
  undefined4 *local_a;
  undefined4 *local_6;
  int iStack_4;
  
  uVar9 = 0x4fe3;
  uVar8 = (undefined2)((ulong)param_1 >> 0x10);
  iVar6 = (int)param_1;
  puVar2 = (undefined4 *)*(undefined4 *)(iVar6 + 8);
  while( true ) {
    local_6 = (undefined4 *)puVar2;
    iStack_4 = (int)((ulong)puVar2 >> 0x10);
    if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) break;
    if (*(int *)((int)local_6 + 0xe) == param_2) {
      if (*(int *)((int)local_6 + 10) == 0) {
        param_3 = param_3 + *(int *)((int)local_6 + 0x12);
      }
      else {
        puVar1 = (undefined2 *)(*(int *)((int)local_6 + 10) * 4 + 0x16d1);
        param_3 = (*(code *)*puVar1)(0x3bd6,iVar6,uVar8,local_6,iStack_4,param_3,uVar9);
      }
    }
    puVar2 = (undefined4 *)*puVar2;
  }
  if ((*(int *)(iVar6 + 0x1c) != 0 || *(int *)(iVar6 + 0x1e) != 0) &&
     (piVar3 = (int *)*(undefined4 *)(iVar6 + 0x1c), *piVar3 != 0 || ((int *)piVar3)[1] != 0)) {
    piVar3 = (int *)*(undefined4 *)(iVar6 + 0x1c);
    uVar9 = (undefined2)((ulong)*(undefined4 *)(iVar6 + 0x1c) >> 0x10);
    iVar7 = (int)*(undefined4 *)(iVar6 + 0x1c);
    if (((((int *)piVar3)[1] == *(int *)(iVar7 + 6)) && (*piVar3 == *(int *)(iVar7 + 4))) &&
       ((param_2 == 0x409 || (param_2 == 0x408)))) {
      bVar5 = true;
      goto LAB_3bd6_235f;
    }
  }
  bVar5 = false;
LAB_3bd6_235f:
  if (*(int *)(iVar6 + 0x1c) != 0 || *(int *)(iVar6 + 0x1e) != 0) {
    local_a = (undefined4 *)*(undefined4 *)(iVar6 + 0x1c);
    for (local_12 = 0; local_12 < 0x10; local_12 = local_12 + 1) {
      if (((param_2 != 0x40a) || (1 < local_12)) && ((!bVar5 || (local_12 != 1)))) {
        puVar2 = (undefined4 *)*local_a;
        while( true ) {
          local_e = (undefined4 *)puVar2;
          iStack_c = (int)((ulong)puVar2 >> 0x10);
          if (local_e == (undefined4 *)0x0 && iStack_c == 0) break;
          puVar4 = (undefined4 *)local_e[5];
          while( true ) {
            local_6 = (undefined4 *)puVar4;
            iStack_4 = (int)((ulong)puVar4 >> 0x10);
            if (local_6 == (undefined4 *)0x0 && iStack_4 == 0) break;
            if (*(int *)((int)local_6 + 0xe) == param_2) {
              if (*(int *)((int)local_6 + 10) == 0) {
                param_3 = param_3 + *(int *)((int)local_6 + 0x12);
              }
              else {
                puVar1 = (undefined2 *)(*(int *)((int)local_6 + 10) * 4 + 0x16d1);
                param_3 = (*(code *)*puVar1)(0x3bd6,iVar6,uVar8,local_6,iStack_4,param_3);
              }
            }
            puVar4 = (undefined4 *)*puVar4;
          }
          puVar2 = (undefined4 *)*puVar2;
        }
      }
      local_a = (undefined4 *)CONCAT22(local_a._2_2_,(undefined4 *)local_a + 1);
    }
  }
  if (((param_3 < 3) && (param_2 != 0x418)) && (param_2 != 0x409)) {
    param_3 = 3;
  }
  return param_3;
}

