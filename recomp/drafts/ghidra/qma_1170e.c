/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_228e at 1f48:228e
 * Census entries: 1758:228E
 */


int __cdecl16far FUN_1f48_228e(undefined4 param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  undefined2 uVar4;
  
  uVar4 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  iVar1 = *(int *)((int)*(undefined4 *)(iVar2 + 0x14) + 0xe) / 5;
  iVar3 = 0;
  while( true ) {
    if (4 < iVar3) {
      return 0;
    }
    if ((*(int *)((int)*(undefined4 *)(iVar2 + 0x14) + 0x10) <=
         *(int *)((int)*(undefined4 *)(iVar2 + 0x14) + 0xe) - iVar1 * iVar3) &&
       (*(int *)((int)*(undefined4 *)(iVar2 + 0x14) + 0xe) - (iVar3 + 1) * iVar1 <=
        *(int *)((int)*(undefined4 *)(iVar2 + 0x14) + 0x10))) break;
    iVar3 = iVar3 + 1;
  }
  return iVar3;
}

