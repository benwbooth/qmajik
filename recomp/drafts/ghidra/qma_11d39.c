/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_28b9 at 1f48:28b9
 * Census entries: 1758:28B9
 */


int __cdecl16far FUN_1f48_28b9(undefined4 param_1,uint param_2)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *local_6;
  int iStack_4;
  
  puVar1 = (undefined4 *)*(undefined4 *)((int)param_1 + 8);
  iVar2 = 0;
  while ((local_6 = (undefined4 *)puVar1, iStack_4 = (int)((ulong)puVar1 >> 0x10),
         local_6 != (undefined4 *)0x0 || iStack_4 != 0 && (iVar2 < 0x14))) {
    if (((*(uint *)(local_6 + 2) & 0x8000) != 0) && ((*(uint *)(local_6 + 4) & param_2) == param_2))
    {
      *(int *)(iVar2 * 6 + 0x35c6) = iStack_4;
      *(undefined2 *)(iVar2 * 6 + 0x35c4) = local_6;
      *(undefined2 *)(iVar2 * 6 + 0x35c8) = 0;
      iVar2 = iVar2 + 1;
    }
    puVar1 = (undefined4 *)*puVar1;
  }
  *(undefined2 *)(iVar2 * 6 + 0x35c6) = 0;
  *(undefined2 *)(iVar2 * 6 + 0x35c4) = 0;
  *(undefined2 *)(iVar2 * 6 + 0x35c8) = 0;
  return iVar2;
}

