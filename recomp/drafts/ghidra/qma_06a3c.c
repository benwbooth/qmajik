/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_141d_286c at 141d:286c
 * Census entries: 0C2D:286C
 */


undefined2 __cdecl16far FUN_141d_286c(int *param_1,int *param_2)

{
  int iVar1;
  int *piVar2;
  int iVar3;
  undefined2 uVar4;
  
  if ((int *)param_2 != (int *)0x0 || param_2._2_2_ != 0) {
    if (((int *)param_2)[2] != 0 || ((int *)param_2)[3] != 0) {
      iVar1 = *param_2;
      piVar2 = *(int **)((int *)param_2 + 2);
      ((int *)piVar2)[1] = ((int *)param_2)[1];
      *piVar2 = iVar1;
    }
    if (*param_2 != 0 || ((int *)param_2)[1] != 0) {
      iVar1 = ((int *)param_2)[2];
      uVar4 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
      iVar3 = (int)*(undefined4 *)param_2;
      *(int *)(iVar3 + 6) = ((int *)param_2)[3];
      *(int *)(iVar3 + 4) = iVar1;
    }
    uVar4 = (undefined2)((ulong)param_1 >> 0x10);
    if ((((int *)param_1)[1] == param_2._2_2_) && ((int *)*param_1 == (int *)param_2)) {
      iVar1 = *param_2;
      ((int *)param_1)[1] = ((int *)param_2)[1];
      *param_1 = iVar1;
    }
    ((int *)param_2)[1] = 0;
    *param_2 = 0;
    ((int *)param_2)[3] = 0;
    ((int *)param_2)[2] = 0;
    FUN_141d_2910((int *)param_2,param_2._2_2_,0x4fe3);
  }
  return 0;
}

