/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_000b at 227b:000b
 * Census entries: 1A8B:000B
 */


undefined2 __cdecl16far FUN_227b_000b(int *param_1)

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
  FUN_437f_0767(piVar3[10],piVar3[0xb],0x4fe3);
  FUN_437f_06be(piVar3,uVar5);
  return 0;
}

