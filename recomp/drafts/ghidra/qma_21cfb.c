/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_31b3_01cb at 31b3:01cb
 * Census entries: 29C3:01CB
 */


undefined2 __cdecl16far FUN_31b3_01cb(int *param_1,int *param_2)

{
  int *piVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  iVar3 = (int)((ulong)param_2 >> 0x10);
  piVar1 = (int *)param_2;
  piVar1[3] = param_1._2_2_;
  piVar1[2] = (int)(int *)param_1;
  iVar2 = *param_1;
  piVar1[1] = ((int *)param_1)[1];
  *param_2 = iVar2;
  if (*param_2 != 0 || piVar1[1] != 0) {
    uVar4 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
    iVar2 = (int)*(undefined4 *)param_2;
    *(int *)(iVar2 + 6) = iVar3;
    *(undefined2 *)(iVar2 + 4) = piVar1;
  }
  ((int *)param_1)[1] = iVar3;
  *param_1 = (int)piVar1;
  return 0;
}

