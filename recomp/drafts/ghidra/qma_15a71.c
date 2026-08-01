/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_32c1 at 227b:32c1
 * Census entries: 1A8B:32C1
 */


undefined2 __cdecl16far FUN_227b_32c1(int *param_1)

{
  int iVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  
  uVar5 = (undefined2)((ulong)param_1 >> 0x10);
  piVar3 = (int *)param_1;
  if (piVar3[2] != 0 || piVar3[3] != 0) {
    iVar1 = *param_1;
    piVar2 = *(int **)(piVar3 + 2);
    ((int *)piVar2)[1] = piVar3[1];
    *piVar2 = iVar1;
  }
  if (*param_1 != 0 || piVar3[1] != 0) {
    iVar1 = piVar3[2];
    uVar6 = (undefined2)((ulong)*(undefined4 *)param_1 >> 0x10);
    iVar4 = (int)*(undefined4 *)param_1;
    *(int *)(iVar4 + 6) = piVar3[3];
    *(int *)(iVar4 + 4) = iVar1;
  }
  piVar3[3] = 0;
  piVar3[2] = 0;
  piVar3[1] = 0;
  *param_1 = 0;
  return 0;
}

