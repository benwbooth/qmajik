/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_11a4 at 44f9:11a4
 * Census entries: 3D09:11A4
 */


undefined2 __cdecl16far FUN_44f9_11a4(int *param_1,int *param_2)

{
  int iVar1;
  int *piVar2;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  if ((((int *)param_1)[1] == param_2._2_2_) && ((int *)*param_1 == (int *)param_2)) {
    iVar1 = *param_2;
    ((int *)param_1)[1] = ((int *)param_2)[1];
    *param_1 = iVar1;
  }
  if (*param_2 != 0 || ((int *)param_2)[1] != 0) {
    iVar1 = ((int *)param_2)[2];
    uVar4 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
    iVar3 = (int)*(undefined4 *)param_2;
    *(int *)(iVar3 + 6) = ((int *)param_2)[3];
    *(int *)(iVar3 + 4) = iVar1;
  }
  if (((int *)param_2)[2] != 0 || ((int *)param_2)[3] != 0) {
    iVar1 = *param_2;
    piVar2 = *(int **)((int *)param_2 + 2);
    ((int *)piVar2)[1] = ((int *)param_2)[1];
    *piVar2 = iVar1;
  }
  ((int *)param_2)[3] = 0;
  ((int *)param_2)[2] = 0;
  ((int *)param_2)[1] = 0;
  *param_2 = 0;
  return 0;
}

