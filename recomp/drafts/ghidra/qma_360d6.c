/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_1146 at 44f9:1146
 * Census entries: 3D09:1146
 */


undefined2 __cdecl16far FUN_44f9_1146(int *param_1,int *param_2)

{
  int *piVar1;
  int *piVar2;
  int iVar3;
  undefined2 uVar4;
  int iVar5;
  undefined2 uVar6;
  
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  piVar1 = (int *)param_1;
  iVar3 = *param_1;
  iVar5 = (int)((ulong)param_2 >> 0x10);
  piVar2 = (int *)param_2;
  piVar2[1] = piVar1[1];
  *param_2 = iVar3;
  piVar2[3] = 0;
  piVar2[2] = 0;
  if (*param_1 != 0 || piVar1[1] != 0) {
    uVar6 = (undefined2)((ulong)*(undefined4 *)param_2 >> 0x10);
    iVar3 = (int)*(undefined4 *)param_2;
    *(int *)(iVar3 + 6) = iVar5;
    *(undefined2 *)(iVar3 + 4) = piVar2;
  }
  piVar1[1] = iVar5;
  *param_1 = (int)piVar2;
  return 0;
}

