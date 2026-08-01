/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_3151 at 141d:3151
 * Census entries: 0C2D:3151
 */


undefined2 __cdecl16far
FUN_141d_3151(undefined4 *param_1,int param_2,undefined2 param_3,undefined2 param_4)

{
  undefined2 *puVar1;
  undefined4 *puVar2;
  bool bVar3;
  bool bVar4;
  int iVar5;
  int iVar6;
  undefined2 uVar7;
  undefined4 local_6;
  
  uVar7 = 0x4fe3;
  bVar3 = (undefined4 *)param_1 != (undefined4 *)0x0;
  bVar4 = param_1._2_2_ != 0;
  if (bVar3 || bVar4) {
    while( true ) {
      if ((undefined4 *)param_1 == (undefined4 *)0x0 && param_1._2_2_ == 0) break;
      puVar2 = (undefined4 *)*param_1;
      iVar6 = (int)((ulong)puVar2 >> 0x10);
      local_6 = puVar2;
      while( true ) {
        if (((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) ||
           ((*(uint *)((undefined4 *)local_6 + 3) & 1) == 0)) break;
        local_6 = (undefined4 *)*local_6;
      }
      if ((undefined4 *)local_6 != (undefined4 *)0x0 || local_6._2_2_ != 0) {
        local_6 = (undefined4 *)*local_6;
      }
      if (((*(int *)((int)(undefined4 *)param_1 + 0xe) == param_2) &&
          (*(int *)((int)(undefined4 *)param_1 + 10) != 0)) &&
         (puVar1 = (undefined2 *)(*(int *)((int)(undefined4 *)param_1 + 10) * 4 + 0x16d1),
         iVar5 = (*(code *)*puVar1)(0x141d,param_3,param_4,(undefined4 *)param_1,param_1._2_2_,uVar7
                                   ), iVar5 != 0)) {
        return 1;
      }
      if (((int)puVar2 == 0 && iVar6 == 0) ||
         (param_1 = puVar2, *(int *)((int)puVar2 + 0xc) == 0x80)) {
        param_1 = local_6;
      }
    }
  }
  return 0;
}

