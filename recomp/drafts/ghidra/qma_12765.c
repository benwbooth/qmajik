/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_1f48_32e5 at 1f48:32e5
 * Census entries: 1758:32E5
 */


undefined2 __cdecl16far FUN_1f48_32e5(undefined4 param_1)

{
  uint uVar1;
  uint in_DX;
  uint uVar2;
  int iVar3;
  int iVar4;
  undefined2 uVar5;
  undefined2 uVar6;
  
  uVar6 = 0x4fe3;
  for (iVar4 = 0; iVar4 < 0xb; iVar4 = iVar4 + 1) {
    uVar5 = (undefined2)((ulong)param_1 >> 0x10);
    iVar3 = (int)param_1;
    uVar1 = FUN_141d_2648(*(undefined2 *)(iVar3 + 8),*(undefined2 *)(iVar3 + 10),
                          *(undefined2 *)(iVar4 * 2 + 0x35ae),uVar6);
    uVar2 = in_DX | uVar1;
    if (uVar2 != 0) {
      FUN_141d_2a22(iVar3,uVar5,uVar1,in_DX);
    }
    in_DX = uVar2;
  }
  return 0;
}

