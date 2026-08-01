/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_0006 at 1f48:0006
 * Census entries: 1758:0006
 */


undefined2 __cdecl16far FUN_1f48_0006(undefined4 param_1)

{
  int iVar1;
  int in_DX;
  int iVar2;
  undefined2 uVar3;
  
  uVar3 = (undefined2)((ulong)param_1 >> 0x10);
  iVar2 = (int)param_1;
  iVar1 = FUN_141d_2648(*(undefined2 *)(iVar2 + 8),*(undefined2 *)(iVar2 + 10),0x43d,0x4fe3);
  if (in_DX == 0 && iVar1 == 0) {
    uVar3 = *(undefined2 *)((uint)*(byte *)(iVar2 + 0x2f) * 4 + 0x3516);
  }
  else {
    iVar1 = FUN_174e_0573(9);
    uVar3 = *(undefined2 *)((iVar1 + -1) * 4 + 0x3516);
  }
  return uVar3;
}

