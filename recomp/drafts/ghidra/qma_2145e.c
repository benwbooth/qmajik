/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_2de8_35de at 2de8:35de
 * Census entries: 25F8:35DE
 */


undefined2 __cdecl16far FUN_2de8_35de(undefined4 param_1,undefined4 param_2)

{
  int iVar1;
  undefined2 uVar2;
  undefined2 uVar3;
  
  uVar2 = (undefined2)((ulong)param_1 >> 0x10);
  uVar3 = (undefined2)((ulong)param_2 >> 0x10);
  iVar1 = (int)param_2;
  FUN_2de8_2e6e(iVar1,uVar3,
                *(int *)(iVar1 + 0x12) /
                (int)(uint)*(byte *)((*(uint *)(iVar1 + 8) & 0x7fff) * 0x21 + 3) + 1,
                *(undefined1 *)((int)param_1 + 0xd),*(undefined1 *)((int)param_1 + 0xe),0x4fe3);
  return 0;
}

