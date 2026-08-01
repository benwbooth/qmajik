/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_2277 at 174e:2277
 * Census entries: 0F5E:2277
 */


undefined2 __cdecl16far FUN_174e_2277(void)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  for (iVar1 = 1; iVar1 < 99; iVar1 = iVar1 + 1) {
    for (iVar2 = 1; iVar2 < 0x31; iVar2 = iVar2 + 1) {
      uVar3 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      if (*(int *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 6) == 8) {
        *(undefined2 *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 6) = 3;
      }
    }
  }
  return 0;
}

