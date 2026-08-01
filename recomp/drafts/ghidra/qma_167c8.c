/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_4018 at 227b:4018
 * Census entries: 1A8B:4018
 */


int __cdecl16far FUN_227b_4018(undefined4 param_1)

{
  byte bVar1;
  int *piVar2;
  undefined4 *puVar3;
  long lVar4;
  int iVar5;
  int iVar6;
  int in_DX;
  undefined2 uVar7;
  undefined4 *local_10;
  int iStack_e;
  undefined4 *local_c;
  int local_4;
  
  iVar5 = FUN_3bd6_2296((int)param_1,param_1._2_2_,0x407,0,0x4fe3);
  if (*(int *)((int)param_1 + 0x1c) != 0 || *(int *)((int)param_1 + 0x1e) != 0) {
    local_c = (undefined4 *)*(undefined4 *)((int)param_1 + 0x1c);
    for (local_4 = 0; local_4 < 0x10; local_4 = local_4 + 1) {
      puVar3 = (undefined4 *)*local_c;
      while( true ) {
        local_10 = (undefined4 *)puVar3;
        iStack_e = (int)((ulong)puVar3 >> 0x10);
        if (local_10 == (undefined4 *)0x0 && iStack_e == 0) break;
        if ((local_10 != (undefined4 *)0x0 || iStack_e != 0) && (local_4 == 1)) {
          piVar2 = (int *)*(undefined4 *)((int)param_1 + 0x1c);
          in_DX = ((int *)piVar2)[1];
          if ((in_DX == iStack_e) && ((undefined4 *)*piVar2 == local_10)) break;
        }
        if ((local_10 != (undefined4 *)0x0 || iStack_e != 0) && (local_4 == 2)) {
          uVar7 = (undefined2)((ulong)*(undefined4 *)((int)param_1 + 0x1c) >> 0x10);
          iVar6 = (int)*(undefined4 *)((int)param_1 + 0x1c);
          in_DX = *(int *)(iVar6 + 6);
          if ((in_DX == iStack_e) && ((undefined4 *)*(int *)(iVar6 + 4) == local_10)) break;
        }
        bVar1 = *(byte *)(local_10 + 3);
        iVar6 = FUN_141d_2648(*(undefined2 *)(local_10 + 5),*(undefined2 *)((int)local_10 + 0x16),10
                             );
        lVar4 = CONCAT22(in_DX,(uint)bVar1);
        if (iVar6 != 0 || in_DX != 0) {
          lVar4 = (ulong)*(uint *)(iVar6 + 0x12) * (ulong)(uint)bVar1;
        }
        in_DX = (int)((ulong)lVar4 >> 0x10);
        iVar5 = iVar5 + (int)lVar4;
        puVar3 = (undefined4 *)*puVar3;
      }
      local_c = (undefined4 *)CONCAT22(local_c._2_2_,(undefined4 *)local_c + 1);
    }
  }
  puVar3 = (undefined4 *)*(undefined4 *)((int)param_1 + 0x18);
  while( true ) {
    local_10 = (undefined4 *)puVar3;
    iStack_e = (int)((ulong)puVar3 >> 0x10);
    if (local_10 == (undefined4 *)0x0 && iStack_e == 0) break;
    bVar1 = *(byte *)(local_10 + 3);
    iVar6 = FUN_141d_2648(*(undefined2 *)(local_10 + 5),*(undefined2 *)((int)local_10 + 0x16),10);
    lVar4 = CONCAT22(in_DX,(uint)bVar1);
    if (iVar6 != 0 || in_DX != 0) {
      lVar4 = (ulong)*(uint *)(iVar6 + 0x12) * (ulong)(uint)bVar1;
    }
    in_DX = (int)((ulong)lVar4 >> 0x10);
    iVar5 = iVar5 + (int)lVar4;
    puVar3 = (undefined4 *)*puVar3;
  }
  return iVar5;
}

