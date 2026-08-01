/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_44f9_0b66 at 44f9:0b66
 * Census entries: 3D09:0B66
 */


/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

int __cdecl16far FUN_44f9_0b66(undefined4 param_1)

{
  undefined4 *puVar1;
  int iVar2;
  undefined4 *local_6;
  int iStack_4;
  
  _DAT_616d_01aa = param_1._2_2_;
  DAT_616d_01a8 = (int)param_1;
  iVar2 = 1;
  *(undefined2 *)((int)param_1 + 0x12) = 0;
  *(undefined2 *)((int)param_1 + 0x10) = 0;
  for (puVar1 = DAT_5057_013f; local_6 = (undefined4 *)puVar1,
      iStack_4 = (int)((ulong)puVar1 >> 0x10), local_6 != (undefined4 *)0x0 || iStack_4 != 0;
      puVar1 = (undefined4 *)*puVar1) {
    if ((*(int *)((int)local_6 + 0xe) == param_1._2_2_) && (*(int *)(local_6 + 3) == (int)param_1))
    {
      *(int *)(iVar2 * 4 + 0x1aa) = iStack_4;
      *(undefined2 *)(iVar2 * 4 + 0x1a8) = local_6;
      iVar2 = iVar2 + 1;
      *(undefined2 *)((int)local_6 + 0x12) = 0;
      *(undefined2 *)(local_6 + 4) = 0;
    }
    if (iVar2 == 0x18) break;
  }
  *(undefined2 *)(iVar2 * 4 + 0x1aa) = 0;
  *(undefined2 *)(iVar2 * 4 + 0x1a8) = 0;
  return iVar2;
}

