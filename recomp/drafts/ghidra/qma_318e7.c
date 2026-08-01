/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_23d7 at 3f51:23d7
 * Census entries: 3761:23D7
 */


undefined2 __cdecl16far FUN_3f51_23d7(undefined4 *param_1,undefined2 param_2)

{
  undefined2 *puVar1;
  undefined4 *puVar2;
  undefined2 in_DX;
  undefined2 extraout_DX;
  int iVar3;
  undefined2 uVar4;
  undefined4 local_e;
  undefined4 local_6;
  
  uVar4 = 0x4fe3;
  while( true ) {
    if ((undefined4 *)param_1 == (undefined4 *)0x0 && param_1._2_2_ == 0) break;
    puVar2 = (undefined4 *)
             FUN_141d_2693(*(undefined2 *)((undefined4 *)param_1 + 5),
                           *(undefined2 *)((int)(undefined4 *)param_1 + 0x16),param_2,uVar4);
    local_e = (undefined4 *)CONCAT22(in_DX,puVar2);
    while( true ) {
      if ((undefined4 *)local_e == (undefined4 *)0x0 && local_e._2_2_ == 0) break;
      local_6 = (undefined4 *)*local_e;
      iVar3 = (int)((ulong)local_6 >> 0x10);
      puVar2 = (undefined4 *)local_6;
      while( true ) {
        if (((undefined4 *)local_6 == (undefined4 *)0x0 && local_6._2_2_ == 0) ||
           ((*(uint *)((undefined4 *)local_6 + 3) & 1) == 0)) break;
        local_6 = (undefined4 *)*local_6;
      }
      if ((undefined4 *)local_6 != (undefined4 *)0x0 || local_6._2_2_ != 0) {
        local_6 = (undefined4 *)*local_6;
      }
      if (*(int *)((int)(undefined4 *)local_e + 10) != 0) {
        *(uint *)((undefined4 *)local_e + 3) = *(uint *)((undefined4 *)local_e + 3) | 8;
        puVar1 = (undefined2 *)(*(int *)((int)(undefined4 *)local_e + 10) * 4 + 0x16d1);
        (*(code *)*puVar1)(0x141d,(undefined4 *)param_1,param_1._2_2_,(undefined4 *)local_e,
                           local_e._2_2_);
        *(uint *)((undefined4 *)local_e + 3) = *(uint *)((undefined4 *)local_e + 3) & 0xfff7;
        in_DX = extraout_DX;
      }
      if ((puVar2 == (undefined4 *)0x0 && iVar3 == 0) ||
         (local_e._0_2_ = puVar2, *(int *)(puVar2 + 3) == 0x80)) {
        iVar3 = (int)((ulong)local_6 >> 0x10);
        local_e._0_2_ = (undefined4 *)local_6;
      }
      puVar2 = (undefined4 *)FUN_141d_2693((undefined4 *)local_e,iVar3,param_2,uVar4);
      local_e = (undefined4 *)CONCAT22(in_DX,puVar2);
    }
    if ((*(uint *)((undefined4 *)param_1 + 4) & 1) == 0) {
      param_1 = (undefined4 *)0x0;
    }
    else {
      param_1 = (undefined4 *)*param_1;
    }
  }
  return 0;
}

