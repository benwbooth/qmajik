/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_3807 at 227b:3807
 * Census entries: 1A8B:3807
 */


undefined2 __cdecl16far FUN_227b_3807(undefined4 param_1,undefined4 param_2)

{
  int in_DX;
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined4 local_a;
  
  uVar5 = 0x4fe3;
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar1 = (int)param_1;
  uVar4 = (undefined2)((ulong)param_2 >> 0x10);
  iVar2 = (int)param_2;
  if ((((*(char *)(iVar1 + 0xb) == *(char *)(iVar2 + 0xb)) &&
       (*(char *)(iVar1 + 0x13) == *(char *)(iVar2 + 0x13))) &&
      (*(char *)(iVar1 + 0xf) == *(char *)(iVar2 + 0xf))) &&
     ((*(int *)(iVar1 + 0x10) == *(int *)(iVar2 + 0x10) &&
      (*(char *)(iVar1 + 0x12) == *(char *)(iVar2 + 0x12))))) {
    local_a = (undefined4 *)*(undefined4 *)(iVar1 + 0x14);
    while( true ) {
      if ((undefined4 *)local_a == (undefined4 *)0x0 && local_a._2_2_ == 0) break;
      if ((*(int *)((undefined4 *)local_a + 2) != 10) &&
         ((((iVar1 = FUN_141d_2648(*(undefined2 *)(iVar2 + 0x14),*(undefined2 *)(iVar2 + 0x16),
                                   *(undefined2 *)((undefined4 *)local_a + 2),uVar5),
            iVar1 == 0 && in_DX == 0 ||
            (*(int *)((int)(undefined4 *)local_a + 10) != *(int *)(iVar1 + 10))) ||
           ((*(int *)((undefined4 *)local_a + 3) != *(int *)(iVar1 + 0xc) ||
            ((*(int *)((int)(undefined4 *)local_a + 0xe) != *(int *)(iVar1 + 0xe) ||
             (*(int *)((undefined4 *)local_a + 4) != *(int *)(iVar1 + 0x10))))))) ||
          ((*(int *)((undefined4 *)local_a + 2) == 4 &&
           (*(int *)((int)(undefined4 *)local_a + 0x12) != *(int *)(iVar1 + 0x12)))))))
      goto LAB_227b_392d;
      if ((undefined4 *)local_a != (undefined4 *)0x0 || local_a._2_2_ != 0) {
        local_a = (undefined4 *)*local_a;
      }
    }
    uVar3 = 0;
  }
  else {
LAB_227b_392d:
    uVar3 = 1;
  }
  return uVar3;
}

