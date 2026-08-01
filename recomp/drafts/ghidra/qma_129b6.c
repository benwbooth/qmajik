/*
 * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.
 * Ghidra function: FUN_227b_0206 at 227b:0206
 * Census entries: 1A8B:0206
 */


undefined2 __cdecl16far FUN_227b_0206(int param_1)

{
  int iVar1;
  int iVar2;
  
  if (DAT_6194_0971 != 2) {
    for (iVar1 = 0; iVar1 < param_1; iVar1 = iVar1 + 1) {
      for (iVar2 = 0; iVar2 < 0x18; iVar2 = iVar2 + 1) {
        if ((DAT_5057_0114 + iVar2 < 100) && (DAT_5057_0116 + iVar1 < 0x32)) {
          *(uint *)(iVar2 * 0x28 + iVar1 * 2 + 0xec6) =
               (uint)*(byte *)((int)DAT_5057_013b + (DAT_5057_0114 + iVar2) * 100 +
                              (DAT_5057_0116 + iVar1) * 2);
        }
        else {
          *(undefined2 *)(iVar2 * 0x28 + iVar1 * 2 + 0xec6) = 0x20;
        }
      }
    }
  }
  return 0;
}

