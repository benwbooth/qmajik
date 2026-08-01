/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1d01_1e0b at 1d01:1e0b
 * Census entries: 1511:1E0B
 */


undefined2 __cdecl16far FUN_1d01_1e0b(int *param_1,undefined4 param_2,uint param_3)

{
  int *piVar1;
  int iVar2;
  int *piVar3;
  int iVar4;
  undefined2 uVar5;
  
  piVar1 = *(int **)param_1;
  iVar4 = (int)((ulong)param_2 >> 0x10);
  iVar2 = (int)param_2;
  *(uint *)(iVar2 + 0xc) = *(uint *)(iVar2 + 0xc) | param_3;
  if ((int *)piVar1 == (int *)0x0 && (int)((ulong)piVar1 >> 0x10) == 0) {
    ((int *)param_1)[1] = iVar4;
    *param_1 = iVar2;
  }
  else {
    while( true ) {
      uVar5 = (undefined2)((ulong)piVar1 >> 0x10);
      piVar3 = (int *)piVar1;
      if (*piVar1 == 0 && piVar3[1] == 0) break;
      piVar1 = *(int **)piVar1;
    }
    *(undefined2 *)(iVar2 + 6) = uVar5;
    *(undefined2 *)(iVar2 + 4) = piVar3;
    piVar3[1] = iVar4;
    *piVar1 = iVar2;
  }
  return 0;
}

