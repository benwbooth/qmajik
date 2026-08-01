/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_437f_0d64 at 437f:0d64
 * Census entries: 3B8F:0D64
 */


undefined2 __cdecl16far FUN_437f_0d64(int *param_1,int *param_2)

{
  int iVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  
  iVar5 = (int)((ulong)param_2 >> 0x10);
  piVar3 = (int *)param_2;
  if (piVar3[2] != 0 || piVar3[3] != 0) {
    iVar1 = *param_2;
    piVar2 = *(int **)(piVar3 + 2);
    ((int *)piVar2)[1] = piVar3[1];
    *piVar2 = iVar1;
  }
  if (*param_2 != 0 || piVar3[1] != 0) {
    iVar1 = piVar3[2];
    uVar6 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
    iVar4 = (int)*(undefined4 *)param_2;
    *(int *)(iVar4 + 6) = piVar3[3];
    *(int *)(iVar4 + 4) = iVar1;
  }
  uVar6 = (undefined2)((ulong)param_1 >> 0x10);
  if ((((int *)param_1)[1] == iVar5) && ((int *)*param_1 == piVar3)) {
    iVar1 = *param_2;
    ((int *)param_1)[1] = piVar3[1];
    *param_1 = iVar1;
  }
  piVar3[1] = 0;
  *param_2 = 0;
  piVar3[3] = 0;
  piVar3[2] = 0;
  return 0;
}

