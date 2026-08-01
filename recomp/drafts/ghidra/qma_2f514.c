/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_3f51_0004 at 3f51:0004
 * Census entries: 3761:0004
 */


void FUN_3f51_0004(undefined2 param_1,undefined4 param_2,int *param_3,undefined2 param_4,
                  undefined2 param_5)

{
  int *piVar1;
  undefined4 uVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  
  uVar5 = (undefined2)((ulong)param_2 >> 0x10);
  iVar3 = (int)param_2;
  if ((*(int *)(iVar3 + 0x1a) == param_3._2_2_) &&
     ((int *)*(undefined2 *)(iVar3 + 0x18) == (int *)param_3)) {
    iVar4 = *param_3;
    *(int *)(iVar3 + 0x1a) = ((int *)param_3)[1];
    *(int *)(iVar3 + 0x18) = iVar4;
  }
  if (((int *)param_3)[2] != 0 || ((int *)param_3)[3] != 0) {
    iVar3 = *param_3;
    piVar1 = *(int **)((int *)param_3 + 2);
    ((int *)piVar1)[1] = ((int *)param_3)[1];
    *piVar1 = iVar3;
  }
  if (*param_3 != 0 || ((int *)param_3)[1] != 0) {
    iVar3 = ((int *)param_3)[2];
    uVar5 = (undefined2)((ulong)*(undefined4 *)param_3 >> 0x10);
    iVar4 = (int)*(undefined4 *)param_3;
    *(int *)(iVar4 + 6) = ((int *)param_3)[3];
    *(int *)(iVar4 + 4) = iVar3;
  }
  ((int *)param_3)[3] = 0;
  ((int *)param_3)[2] = 0;
  ((int *)param_3)[1] = 0;
  *param_3 = 0;
  uVar2 = *(undefined4 *)((uint)*(byte *)((int)(int *)param_3 + 0x13) * 4 + 0x4187);
  uVar5 = (undefined2)((ulong)uVar2 >> 0x10);
  iVar3 = (int)uVar2 + (uint)*(byte *)((int *)param_3 + 9) * 0xb;
  FUN_4f4a_0043(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14,0xb8,0x60d9,
                *(undefined2 *)(iVar3 + 1),*(undefined2 *)(iVar3 + 3),param_4,param_5,0x4fe3);
                    /* WARNING: Subroutine does not return */
  FUN_174e_030b(6,(char *)s_the__s_flinches_away_from_the_50ae_524b + 0x14);
}

