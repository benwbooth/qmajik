/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_318a at 227b:318a
 * Census entries: 1A8B:318A
 */


undefined2 __cdecl16far FUN_227b_318a(int *param_1)

{
  int iVar1;
  int *piVar2;
  int *piVar3;
  int iVar4;
  int iVar5;
  undefined2 uVar6;
  
  iVar5 = (int)((ulong)param_1 >> 0x10);
  piVar3 = (int *)param_1;
  if (piVar3[2] != 0 || piVar3[3] != 0) {
    iVar1 = *param_1;
    piVar2 = *(int **)(piVar3 + 2);
    ((int *)piVar2)[1] = piVar3[1];
    *piVar2 = iVar1;
  }
  if ((DAT_5057_013f._2_2_ == iVar5) && ((int *)DAT_5057_013f == piVar3)) {
    DAT_5057_013f._2_2_ = piVar3[1];
    DAT_5057_013f._0_2_ = (int *)*param_1;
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

