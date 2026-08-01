/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_174e_220a at 174e:220a
 * Census entries: 0F5E:220A
 */


undefined2 __cdecl16far FUN_174e_220a(void)

{
  int iVar1;
  int iVar2;
  undefined2 uVar3;
  
  for (iVar1 = 0; iVar1 < 100; iVar1 = iVar1 + 1) {
    for (iVar2 = 0; iVar2 < 0x32; iVar2 = iVar2 + 1) {
      uVar3 = (undefined2)((ulong)DAT_5057_0108 >> 0x10);
      if (*(int *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 6) == 6) {
        *(undefined2 *)((int)DAT_5057_0108 + iVar1 * 400 + iVar2 * 8 + 6) = 2;
      }
    }
  }
  return 0;
}

