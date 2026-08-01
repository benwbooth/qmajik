/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_117a at 1d01:117a
 * Census entries: 1511:117A
 */


void __cdecl16far
FUN_1d01_117a(undefined4 param_1,int param_2,int param_3,int param_4,int param_5,int param_6)

{
  int *piVar1;
  undefined2 in_DX;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  undefined2 uVar5;
  undefined4 local_6;
  
  piVar1 = (int *)FUN_437f_000b(0x4fe3);
  local_6 = (int *)CONCAT22(in_DX,piVar1);
  piVar1[4] = param_2;
  piVar1[9] = param_4;
  piVar1[7] = param_5;
  piVar1[5] = param_6;
  piVar1[8] = param_3;
  piVar1[6] = 0;
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  iVar3 = *(int *)(iVar2 + 0x14);
  piVar1[1] = *(int *)(iVar2 + 0x16);
  *local_6 = iVar3;
  piVar1[3] = 0;
  piVar1[2] = 0;
  if (*local_6 != 0 || piVar1[1] != 0) {
    uVar5 = (undefined2)((ulong)*(undefined4 *)local_6 >> 0x10);
    iVar3 = (int)*(undefined4 *)local_6;
    *(undefined2 *)(iVar3 + 6) = in_DX;
    *(undefined2 *)(iVar3 + 4) = piVar1;
  }
  *(undefined2 *)(iVar2 + 0x16) = in_DX;
  *(undefined2 *)(iVar2 + 0x14) = piVar1;
  return;
}

