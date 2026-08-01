/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3bd6_14fc at 3bd6:14fc
 * Census entries: 33E6:14FC
 */


int __cdecl16far FUN_3bd6_14fc(undefined4 param_1,undefined2 param_2)

{
  undefined4 *puVar1;
  undefined4 *puVar2;
  undefined2 in_DX;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  undefined4 *local_10;
  int iStack_e;
  undefined4 *local_c;
  undefined4 local_8;
  int local_4;
  
  uVar6 = 0x4fe3;
  iVar4 = 0;
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  iVar3 = (int)param_1;
  puVar2 = (undefined4 *)
           FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),param_2,0x4fe3);
  local_8 = (undefined4 *)CONCAT22(in_DX,puVar2);
  while( true ) {
    if ((undefined4 *)local_8 == (undefined4 *)0x0 && local_8._2_2_ == 0) break;
    iVar4 = iVar4 + *(int *)((int)(undefined4 *)local_8 + 0x12);
    puVar2 = (undefined4 *)FUN_141d_2648((int)*local_8,(int)((ulong)*local_8 >> 0x10),param_2,uVar6)
    ;
    local_8 = (undefined4 *)CONCAT22(in_DX,puVar2);
  }
  if (*(int *)(iVar3 + 0x1c) != 0 || *(int *)(iVar3 + 0x1e) != 0) {
    local_c = (undefined4 *)*(undefined4 *)(iVar3 + 0x1c);
    for (local_4 = 0; local_4 < 0x10; local_4 = local_4 + 1) {
      puVar1 = (undefined4 *)*local_c;
      while( true ) {
        local_10 = (undefined4 *)puVar1;
        iStack_e = (int)((ulong)puVar1 >> 0x10);
        if (local_10 == (undefined4 *)0x0 && iStack_e == 0) break;
        puVar2 = (undefined4 *)
                 FUN_141d_2648(*(undefined2 *)(local_10 + 5),*(undefined2 *)((int)local_10 + 0x16),
                               param_2,uVar6);
        local_8 = (undefined4 *)CONCAT22(in_DX,puVar2);
        while( true ) {
          if ((undefined4 *)local_8 == (undefined4 *)0x0 && local_8._2_2_ == 0) break;
          iVar4 = iVar4 + *(int *)((int)(undefined4 *)local_8 + 0x12);
          puVar2 = (undefined4 *)FUN_141d_2648((int)*local_8,(int)((ulong)*local_8 >> 0x10),param_2)
          ;
          local_8 = (undefined4 *)CONCAT22(in_DX,puVar2);
        }
        puVar1 = (undefined4 *)*puVar1;
      }
      local_c = (undefined4 *)CONCAT22(local_c._2_2_,(undefined4 *)local_c + 1);
    }
  }
  if (100 < iVar4) {
    iVar4 = 100;
  }
  return iVar4;
}

